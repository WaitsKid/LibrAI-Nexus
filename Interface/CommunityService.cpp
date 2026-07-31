#include "CommunityService.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QSet>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

CommunityService::CommunityService(QObject *parent)
    : QObject(parent)
{
}

bool CommunityService::busy() const
{
    return m_busy;
}

QString CommunityService::lastError() const
{
    return m_lastError;
}

void CommunityService::publishPost(int bookId,
                                   const QString &postType,
                                   const QString &title,
                                   const QString &content,
                                   int rating)
{
    if (m_busy) {
        return;
    }
    if (!ensureReader()) {
        fail(QStringLiteral("只有普通读者可以发布社区动态。"));
        return;
    }

    const QString normalizedTitle = title.trimmed();
    const QString normalizedContent = content.trimmed();
    const QString normalizedType = postType.trimmed().toLower();
    const QSet<QString> allowedTypes = {
        QStringLiteral("review"),
        QStringLiteral("note"),
        QStringLiteral("experience")
    };

    if (bookId <= 0) {
        fail(QStringLiteral("发布前必须选择一本具体图书。"));
        return;
    }
    if (!allowedTypes.contains(normalizedType)) {
        fail(QStringLiteral("动态类型无效，请重新选择。"));
        return;
    }
    if (normalizedTitle.size() < 2 || normalizedTitle.size() > 120) {
        fail(QStringLiteral("标题长度应为 2～120 个字符。"));
        return;
    }
    if (normalizedContent.size() < 5 || normalizedContent.size() > 5000) {
        fail(QStringLiteral("正文长度应为 5～5000 个字符。"));
        return;
    }
    if (rating < 1 || rating > 5) {
        fail(QStringLiteral("评分必须位于 1～5 分之间。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启发布事务：%1").arg(database.lastError().text()));
        return;
    }

    QSqlQuery bookQuery(database);
    bookQuery.prepare(QStringLiteral(
        "SELECT title FROM books WHERE id = :book_id AND is_deleted = 0 LIMIT 1 FOR UPDATE"));
    bookQuery.bindValue(QStringLiteral(":book_id"), bookId);
    if (!bookQuery.exec() || !bookQuery.next()) {
        const QString message = bookQuery.lastError().isValid()
                                    ? QStringLiteral("读取关联图书失败：%1").arg(bookQuery.lastError().text())
                                    : QStringLiteral("选择的图书已经不存在。 ");
        database.rollback();
        fail(message);
        return;
    }

    QSqlQuery insertQuery(database);
    insertQuery.prepare(QStringLiteral(
        "INSERT INTO community_posts "
        "(user_id, book_id, post_type, title, content, rating, status) "
        "VALUES (:user_id, :book_id, :post_type, :title, :content, :rating, 'published')"));
    insertQuery.bindValue(QStringLiteral(":user_id"), SessionManager::instance()->userId());
    insertQuery.bindValue(QStringLiteral(":book_id"), bookId);
    insertQuery.bindValue(QStringLiteral(":post_type"), normalizedType);
    insertQuery.bindValue(QStringLiteral(":title"), normalizedTitle);
    insertQuery.bindValue(QStringLiteral(":content"), normalizedContent);
    insertQuery.bindValue(QStringLiteral(":rating"), rating);

    if (!insertQuery.exec()) {
        const QString message = QStringLiteral("社区动态发布失败：%1").arg(insertQuery.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("社区动态保存失败：%1").arg(database.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    setBusy(false);
    emit postPublished();
    emit contentChanged();
    succeed(QStringLiteral("动态发布成功。"));
}

void CommunityService::togglePostLike(int postId)
{
    if (m_busy) {
        return;
    }
    if (!ensureLoggedIn()) {
        fail(QStringLiteral("请先登录后再点赞。"));
        return;
    }
    if (postId <= 0) {
        fail(QStringLiteral("社区动态无效，请刷新后重试。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启点赞事务：%1").arg(database.lastError().text()));
        return;
    }

    QSqlQuery postQuery(database);
    postQuery.prepare(QStringLiteral(
        "SELECT p.user_id, p.title, u.name AS owner_name "
        "FROM community_posts p INNER JOIN users u ON u.id = p.user_id "
        "WHERE p.id = :post_id AND p.status = 'published' FOR UPDATE"));
    postQuery.bindValue(QStringLiteral(":post_id"), postId);
    if (!postQuery.exec() || !postQuery.next()) {
        const QString message = postQuery.lastError().isValid()
                                    ? QStringLiteral("读取动态失败：%1").arg(postQuery.lastError().text())
                                    : QStringLiteral("该动态已被删除或隐藏。 ");
        database.rollback();
        fail(message);
        return;
    }

    const int ownerId = postQuery.value(QStringLiteral("user_id")).toInt();
    const QString postTitle = postQuery.value(QStringLiteral("title")).toString();
    const int currentUserId = SessionManager::instance()->userId();

    QSqlQuery existsQuery(database);
    existsQuery.prepare(QStringLiteral(
        "SELECT 1 FROM post_likes WHERE post_id = :post_id AND user_id = :user_id LIMIT 1"));
    existsQuery.bindValue(QStringLiteral(":post_id"), postId);
    existsQuery.bindValue(QStringLiteral(":user_id"), currentUserId);
    if (!existsQuery.exec()) {
        const QString message = QStringLiteral("点赞状态检查失败：%1").arg(existsQuery.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    const bool alreadyLiked = existsQuery.next();
    QSqlQuery likeQuery(database);
    QSqlQuery countQuery(database);

    if (alreadyLiked) {
        likeQuery.prepare(QStringLiteral(
            "DELETE FROM post_likes WHERE post_id = :post_id AND user_id = :user_id"));
        countQuery.prepare(QStringLiteral(
            "UPDATE community_posts SET like_count = IF(like_count > 0, like_count - 1, 0) WHERE id = :post_id"));
    } else {
        likeQuery.prepare(QStringLiteral(
            "INSERT INTO post_likes (post_id, user_id) VALUES (:post_id, :user_id)"));
        countQuery.prepare(QStringLiteral(
            "UPDATE community_posts SET like_count = like_count + 1 WHERE id = :post_id"));
    }

    likeQuery.bindValue(QStringLiteral(":post_id"), postId);
    likeQuery.bindValue(QStringLiteral(":user_id"), currentUserId);
    countQuery.bindValue(QStringLiteral(":post_id"), postId);

    if (!likeQuery.exec() || !countQuery.exec()) {
        const QString message = likeQuery.lastError().isValid()
                                    ? QStringLiteral("点赞操作失败：%1").arg(likeQuery.lastError().text())
                                    : QStringLiteral("点赞数量更新失败：%1").arg(countQuery.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    if (!alreadyLiked && ownerId != currentUserId) {
        const QString actorName = SessionManager::instance()->name();
        if (!writeNotification(database,
                               ownerId,
                               currentUserId,
                               QStringLiteral("community_like"),
                               QStringLiteral("你的动态收到点赞"),
                               QStringLiteral("%1 点赞了《%2》。").arg(actorName, postTitle),
                               postId,
                               QStringLiteral("post"))) {
            database.rollback();
            return;
        }
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("点赞状态保存失败：%1").arg(database.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    setBusy(false);
    emit postLikeChanged(postId);
    emit contentChanged();
    succeed(alreadyLiked ? QStringLiteral("已取消点赞。") : QStringLiteral("点赞成功。"));
}

void CommunityService::addComment(int postId,
                                  int parentCommentId,
                                  int replyToUserId,
                                  const QString &content)
{
    if (m_busy) {
        return;
    }
    if (!ensureLoggedIn()) {
        fail(QStringLiteral("请先登录后再发表评论。"));
        return;
    }

    const QString normalizedContent = content.trimmed();
    if (postId <= 0) {
        fail(QStringLiteral("社区动态无效，请刷新后重试。"));
        return;
    }
    if (normalizedContent.isEmpty() || normalizedContent.size() > 1000) {
        fail(QStringLiteral("评论内容应为 1～1000 个字符。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启评论事务：%1").arg(database.lastError().text()));
        return;
    }

    QSqlQuery postQuery(database);
    postQuery.prepare(QStringLiteral(
        "SELECT user_id, title FROM community_posts "
        "WHERE id = :post_id AND status = 'published' FOR UPDATE"));
    postQuery.bindValue(QStringLiteral(":post_id"), postId);
    if (!postQuery.exec() || !postQuery.next()) {
        const QString message = postQuery.lastError().isValid()
                                    ? QStringLiteral("读取动态失败：%1").arg(postQuery.lastError().text())
                                    : QStringLiteral("该动态已被删除或隐藏，不能继续评论。 ");
        database.rollback();
        fail(message);
        return;
    }

    const int postOwnerId = postQuery.value(QStringLiteral("user_id")).toInt();
    const QString postTitle = postQuery.value(QStringLiteral("title")).toString();
    int normalizedParentId = 0;
    int normalizedReplyUserId = 0;

    if (parentCommentId > 0) {
        QSqlQuery parentQuery(database);
        parentQuery.prepare(QStringLiteral(
            "SELECT id, user_id, parent_id FROM community_comments "
            "WHERE id = :comment_id AND post_id = :post_id AND status = 'published' FOR UPDATE"));
        parentQuery.bindValue(QStringLiteral(":comment_id"), parentCommentId);
        parentQuery.bindValue(QStringLiteral(":post_id"), postId);
        if (!parentQuery.exec() || !parentQuery.next()) {
            const QString message = parentQuery.lastError().isValid()
                                        ? QStringLiteral("读取被回复评论失败：%1").arg(parentQuery.lastError().text())
                                        : QStringLiteral("被回复的评论已经不存在。 ");
            database.rollback();
            fail(message);
            return;
        }

        normalizedParentId = parentQuery.value(QStringLiteral("parent_id")).isNull()
                                 ? parentQuery.value(QStringLiteral("id")).toInt()
                                 : parentQuery.value(QStringLiteral("parent_id")).toInt();
        normalizedReplyUserId = replyToUserId > 0
                                  ? replyToUserId
                                  : parentQuery.value(QStringLiteral("user_id")).toInt();
    }

    QSqlQuery insertQuery(database);
    insertQuery.prepare(QStringLiteral(
        "INSERT INTO community_comments "
        "(post_id, user_id, parent_id, reply_to_user_id, content, status) "
        "VALUES (:post_id, :user_id, :parent_id, :reply_to_user_id, :content, 'published')"));
    insertQuery.bindValue(QStringLiteral(":post_id"), postId);
    insertQuery.bindValue(QStringLiteral(":user_id"), SessionManager::instance()->userId());
    if (normalizedParentId > 0) {
        insertQuery.bindValue(QStringLiteral(":parent_id"), normalizedParentId);
    } else {
        insertQuery.bindValue(QStringLiteral(":parent_id"), QVariant());
    }
    if (normalizedReplyUserId > 0) {
        insertQuery.bindValue(QStringLiteral(":reply_to_user_id"), normalizedReplyUserId);
    } else {
        insertQuery.bindValue(QStringLiteral(":reply_to_user_id"), QVariant());
    }
    insertQuery.bindValue(QStringLiteral(":content"), normalizedContent);

    if (!insertQuery.exec()) {
        const QString message = QStringLiteral("评论发布失败：%1").arg(insertQuery.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    const int commentId = insertQuery.lastInsertId().toInt();
    QSqlQuery countQuery(database);
    countQuery.prepare(QStringLiteral(
        "UPDATE community_posts SET comment_count = comment_count + 1 WHERE id = :post_id"));
    countQuery.bindValue(QStringLiteral(":post_id"), postId);
    if (!countQuery.exec()) {
        const QString message = QStringLiteral("评论数量更新失败：%1").arg(countQuery.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    const int currentUserId = SessionManager::instance()->userId();
    const int targetUserId = normalizedParentId > 0 ? normalizedReplyUserId : postOwnerId;
    if (targetUserId > 0 && targetUserId != currentUserId) {
        const bool isReply = normalizedParentId > 0;
        if (!writeNotification(database,
                               targetUserId,
                               currentUserId,
                               isReply ? QStringLiteral("community_reply")
                                       : QStringLiteral("community_comment"),
                               isReply ? QStringLiteral("你收到一条新回复")
                                       : QStringLiteral("你的动态收到评论"),
                               QStringLiteral("%1 %2了《%3》：%4")
                                   .arg(SessionManager::instance()->name(),
                                        isReply ? QStringLiteral("回复") : QStringLiteral("评论"),
                                        postTitle,
                                        normalizedContent.left(120)),
                               postId,
                               QStringLiteral("post"),
                               commentId)) {
            database.rollback();
            return;
        }
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("评论保存失败：%1").arg(database.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    setBusy(false);
    emit commentAdded(postId);
    emit contentChanged();
    succeed(normalizedParentId > 0 ? QStringLiteral("回复成功。") : QStringLiteral("评论成功。"));
}

void CommunityService::deleteOwnPost(int postId)
{
    if (m_busy) {
        return;
    }
    if (!ensureLoggedIn()) {
        fail(QStringLiteral("请先登录后再执行删除。"));
        return;
    }

    setBusy(true);
    setLastError(QString());
    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }

    QSqlQuery query(database);
    query.prepare(QStringLiteral(
        "UPDATE community_posts SET status = 'deleted', deleted_at = NOW(), "
        "deleted_by = :user_id, delete_reason = '用户主动删除' "
        "WHERE id = :post_id AND user_id = :user_id AND status = 'published'"));
    query.bindValue(QStringLiteral(":post_id"), postId);
    query.bindValue(QStringLiteral(":user_id"), SessionManager::instance()->userId());
    if (!query.exec() || query.numRowsAffected() != 1) {
        fail(query.lastError().isValid()
                 ? QStringLiteral("动态删除失败：%1").arg(query.lastError().text())
                 : QStringLiteral("你只能删除自己发布且仍然有效的动态。"));
        return;
    }

    setBusy(false);
    emit contentChanged();
    succeed(QStringLiteral("动态已删除。"));
}

void CommunityService::deleteOwnComment(int commentId)
{
    if (m_busy) {
        return;
    }
    if (!ensureLoggedIn()) {
        fail(QStringLiteral("请先登录后再执行删除。"));
        return;
    }
    if (commentId <= 0) {
        fail(QStringLiteral("评论无效，请刷新后重试。"));
        return;
    }

    setBusy(true);
    setLastError(QString());
    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启评论删除事务：%1").arg(database.lastError().text()));
        return;
    }

    const int currentUserId = SessionManager::instance()->userId();
    QSqlQuery commentQuery(database);
    commentQuery.prepare(QStringLiteral(
        "SELECT post_id, parent_id FROM community_comments "
        "WHERE id = :comment_id AND user_id = :user_id "
        "AND status = 'published' FOR UPDATE"));
    commentQuery.bindValue(QStringLiteral(":comment_id"), commentId);
    commentQuery.bindValue(QStringLiteral(":user_id"), currentUserId);
    if (!commentQuery.exec() || !commentQuery.next()) {
        const QString message = commentQuery.lastError().isValid()
                                    ? QStringLiteral("评论读取失败：%1").arg(commentQuery.lastError().text())
                                    : QStringLiteral("你只能删除自己发布且仍然有效的评论。");
        database.rollback();
        fail(message);
        return;
    }

    const int postId = commentQuery.value(QStringLiteral("post_id")).toInt();
    const int parentId = commentQuery.value(QStringLiteral("parent_id")).toInt();
    int removedVisibleCount = 1;

    if (parentId <= 0) {
        QSqlQuery replyQuery(database);
        replyQuery.prepare(QStringLiteral(
            "SELECT id FROM community_comments "
            "WHERE parent_id = :comment_id AND status = 'published' FOR UPDATE"));
        replyQuery.bindValue(QStringLiteral(":comment_id"), commentId);
        if (!replyQuery.exec()) {
            const QString message = QStringLiteral("评论回复读取失败：%1").arg(replyQuery.lastError().text());
            database.rollback();
            fail(message);
            return;
        }
        while (replyQuery.next()) {
            ++removedVisibleCount;
        }
    }

    QSqlQuery deleteQuery(database);
    deleteQuery.prepare(QStringLiteral(
        "UPDATE community_comments SET status = 'deleted', deleted_at = NOW(), "
        "deleted_by = :user_id, delete_reason = '用户主动删除' "
        "WHERE id = :comment_id AND user_id = :user_id AND status = 'published'"));
    deleteQuery.bindValue(QStringLiteral(":comment_id"), commentId);
    deleteQuery.bindValue(QStringLiteral(":user_id"), currentUserId);
    if (!deleteQuery.exec() || deleteQuery.numRowsAffected() != 1) {
        const QString message = deleteQuery.lastError().isValid()
                                    ? QStringLiteral("评论删除失败：%1").arg(deleteQuery.lastError().text())
                                    : QStringLiteral("评论状态已经发生变化，请刷新后重试。");
        database.rollback();
        fail(message);
        return;
    }

    QSqlQuery countQuery(database);
    countQuery.prepare(QStringLiteral(
        "UPDATE community_posts "
        "SET comment_count = GREATEST(comment_count - :removed_count, 0) "
        "WHERE id = :post_id"));
    countQuery.bindValue(QStringLiteral(":removed_count"), removedVisibleCount);
    countQuery.bindValue(QStringLiteral(":post_id"), postId);
    if (!countQuery.exec()) {
        const QString message = QStringLiteral("动态评论数量更新失败：%1").arg(countQuery.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("评论删除提交失败：%1").arg(database.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    emit contentChanged();
    succeed(QStringLiteral("评论已删除。"));
}

void CommunityService::moderatePost(int postId, const QString &reason)
{
    if (m_busy) {
        return;
    }
    if (!ensureAdmin()) {
        fail(QStringLiteral("当前账号没有社区管理权限。"));
        return;
    }

    const QString normalizedReason = reason.trimmed();
    if (normalizedReason.isEmpty()) {
        fail(QStringLiteral("请填写违规处理原因。"));
        return;
    }

    setBusy(true);
    setLastError(QString());
    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }

    QSqlQuery query(database);
    query.prepare(QStringLiteral(
        "UPDATE community_posts SET status = 'hidden', deleted_at = NOW(), "
        "deleted_by = :admin_id, delete_reason = :reason "
        "WHERE id = :post_id AND status <> 'hidden'"));
    query.bindValue(QStringLiteral(":admin_id"), SessionManager::instance()->userId());
    query.bindValue(QStringLiteral(":reason"), normalizedReason.left(255));
    query.bindValue(QStringLiteral(":post_id"), postId);
    if (!query.exec() || query.numRowsAffected() != 1) {
        fail(query.lastError().isValid()
                 ? QStringLiteral("违规动态处理失败：%1").arg(query.lastError().text())
                 : QStringLiteral("该动态已经处理。"));
        return;
    }

    setBusy(false);
    emit contentChanged();
    succeed(QStringLiteral("违规动态已隐藏。"));
}

void CommunityService::moderateComment(int commentId, const QString &reason)
{
    if (m_busy) {
        return;
    }
    if (!ensureAdmin()) {
        fail(QStringLiteral("当前账号没有社区管理权限。"));
        return;
    }
    if (commentId <= 0) {
        fail(QStringLiteral("评论无效，请刷新后重试。"));
        return;
    }

    const QString normalizedReason = reason.trimmed();
    if (normalizedReason.isEmpty()) {
        fail(QStringLiteral("请填写违规处理原因。"));
        return;
    }

    setBusy(true);
    setLastError(QString());
    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启违规评论处理事务：%1").arg(database.lastError().text()));
        return;
    }

    QSqlQuery commentQuery(database);
    commentQuery.prepare(QStringLiteral(
        "SELECT post_id, parent_id FROM community_comments "
        "WHERE id = :comment_id AND status = 'published' FOR UPDATE"));
    commentQuery.bindValue(QStringLiteral(":comment_id"), commentId);
    if (!commentQuery.exec() || !commentQuery.next()) {
        const QString message = commentQuery.lastError().isValid()
                                    ? QStringLiteral("违规评论读取失败：%1").arg(commentQuery.lastError().text())
                                    : QStringLiteral("该评论已经被删除或处理。");
        database.rollback();
        fail(message);
        return;
    }

    const int postId = commentQuery.value(QStringLiteral("post_id")).toInt();
    const int parentId = commentQuery.value(QStringLiteral("parent_id")).toInt();
    int removedVisibleCount = 1;

    if (parentId <= 0) {
        QSqlQuery replyQuery(database);
        replyQuery.prepare(QStringLiteral(
            "SELECT id FROM community_comments "
            "WHERE parent_id = :comment_id AND status = 'published' FOR UPDATE"));
        replyQuery.bindValue(QStringLiteral(":comment_id"), commentId);
        if (!replyQuery.exec()) {
            const QString message = QStringLiteral("评论回复读取失败：%1").arg(replyQuery.lastError().text());
            database.rollback();
            fail(message);
            return;
        }
        while (replyQuery.next()) {
            ++removedVisibleCount;
        }
    }

    QSqlQuery updateQuery(database);
    updateQuery.prepare(QStringLiteral(
        "UPDATE community_comments SET status = 'hidden', deleted_at = NOW(), "
        "deleted_by = :admin_id, delete_reason = :reason "
        "WHERE id = :comment_id AND status = 'published'"));
    updateQuery.bindValue(QStringLiteral(":admin_id"), SessionManager::instance()->userId());
    updateQuery.bindValue(QStringLiteral(":reason"), normalizedReason.left(255));
    updateQuery.bindValue(QStringLiteral(":comment_id"), commentId);
    if (!updateQuery.exec() || updateQuery.numRowsAffected() != 1) {
        const QString message = updateQuery.lastError().isValid()
                                    ? QStringLiteral("违规评论处理失败：%1").arg(updateQuery.lastError().text())
                                    : QStringLiteral("该评论已经处理。");
        database.rollback();
        fail(message);
        return;
    }

    QSqlQuery countQuery(database);
    countQuery.prepare(QStringLiteral(
        "UPDATE community_posts "
        "SET comment_count = GREATEST(comment_count - :removed_count, 0) "
        "WHERE id = :post_id"));
    countQuery.bindValue(QStringLiteral(":removed_count"), removedVisibleCount);
    countQuery.bindValue(QStringLiteral(":post_id"), postId);
    if (!countQuery.exec()) {
        const QString message = QStringLiteral("动态评论数量更新失败：%1").arg(countQuery.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("违规评论处理提交失败：%1").arg(database.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    emit contentChanged();
    succeed(QStringLiteral("违规评论已隐藏。"));
}

bool CommunityService::prepareDatabase(QSqlDatabase &database)
{
    DatabaseManager *manager = DatabaseManager::instance();
    if (!manager || !manager->connectToDatabase()) {
        fail(manager ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                     : QStringLiteral("数据库服务尚未初始化。"));
        return false;
    }
    database = manager->database();
    if (!database.isValid() || !database.isOpen()) {
        fail(QStringLiteral("数据库连接不可用，请重新连接后再试。"));
        return false;
    }
    return true;
}

bool CommunityService::ensureLoggedIn() const
{
    const SessionManager *session = SessionManager::instance();
    return session && session->loggedIn() && session->userId() > 0;
}

bool CommunityService::ensureReader() const
{
    const SessionManager *session = SessionManager::instance();
    return ensureLoggedIn() && !session->admin();
}

bool CommunityService::ensureAdmin() const
{
    const SessionManager *session = SessionManager::instance();
    return ensureLoggedIn() && session->admin();
}

bool CommunityService::writeNotification(QSqlDatabase &database,
                                         int userId,
                                         int actorUserId,
                                         const QString &type,
                                         const QString &title,
                                         const QString &content,
                                         int relatedId,
                                         const QString &relatedType,
                                         int relatedSubId)
{
    QSqlQuery query(database);
    query.prepare(QStringLiteral(
        "INSERT INTO notifications "
        "(user_id, actor_user_id, type, title, content, related_id, related_type, related_sub_id) "
        "VALUES (:user_id, :actor_user_id, :type, :title, :content, :related_id, :related_type, :related_sub_id)"));
    query.bindValue(QStringLiteral(":user_id"), userId);
    query.bindValue(QStringLiteral(":actor_user_id"), actorUserId);
    query.bindValue(QStringLiteral(":type"), type);
    query.bindValue(QStringLiteral(":title"), title);
    query.bindValue(QStringLiteral(":content"), content.left(500));
    query.bindValue(QStringLiteral(":related_id"), relatedId);
    query.bindValue(QStringLiteral(":related_type"), relatedType);
    if (relatedSubId > 0) {
        query.bindValue(QStringLiteral(":related_sub_id"), relatedSubId);
    } else {
        query.bindValue(QStringLiteral(":related_sub_id"), QVariant());
    }

    if (!query.exec()) {
        fail(QStringLiteral("社区通知写入失败：%1").arg(query.lastError().text()));
        return false;
    }
    return true;
}

void CommunityService::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void CommunityService::setLastError(const QString &message)
{
    if (m_lastError == message) {
        return;
    }
    m_lastError = message;
    emit lastErrorChanged();
}

void CommunityService::fail(const QString &message)
{
    setLastError(message);
    setBusy(false);
    emit actionFailed(message);
}

void CommunityService::succeed(const QString &message)
{
    setLastError(QString());
    setBusy(false);
    emit actionSucceeded(message);
}
