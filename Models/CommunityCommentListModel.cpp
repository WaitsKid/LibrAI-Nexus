#include "CommunityCommentListModel.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QDateTime>
#include <QHash>
#include <QSqlError>
#include <QSqlQuery>

CommunityCommentListModel::CommunityCommentListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int CommunityCommentListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_comments.size();
}

QVariant CommunityCommentListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_comments.size()) {
        return {};
    }

    const CommentItem &item = m_comments.at(index.row());
    switch (role) {
    case CommentIdRole: return item.commentId;
    case PostIdRole: return item.postId;
    case UserIdRole: return item.userId;
    case UserNameRole: return item.userName;
    case UserAvatarRole: return item.userAvatar;
    case ParentIdRole: return item.parentId;
    case RootCommentIdRole: return item.rootCommentId;
    case ReplyToUserIdRole: return item.replyToUserId;
    case ReplyToUserNameRole: return item.replyToUserName;
    case ContentRole: return item.content;
    case CreatedAtRole: return item.createdAt;
    case CreatedTextRole: return item.createdText;
    case LevelRole: return item.level;
    case ReplyCountRole: return item.replyCount;
    case IsMineRole: return item.isMine;
    case CanDeleteRole: return item.canDelete;
    case StatusRole: return item.status;
    case StatusTextRole: return item.statusText;
    case DeleteReasonRole: return item.deleteReason;
    default: return {};
    }
}

QHash<int, QByteArray> CommunityCommentListModel::roleNames() const
{
    return {
        {CommentIdRole, "commentId"},
        {PostIdRole, "postId"},
        {UserIdRole, "userId"},
        {UserNameRole, "userName"},
        {UserAvatarRole, "userAvatar"},
        {ParentIdRole, "parentId"},
        {RootCommentIdRole, "rootCommentId"},
        {ReplyToUserIdRole, "replyToUserId"},
        {ReplyToUserNameRole, "replyToUserName"},
        {ContentRole, "content"},
        {CreatedAtRole, "createdAt"},
        {CreatedTextRole, "createdText"},
        {LevelRole, "level"},
        {ReplyCountRole, "replyCount"},
        {IsMineRole, "isMine"},
        {CanDeleteRole, "canDelete"},
        {StatusRole, "status"},
        {StatusTextRole, "statusText"},
        {DeleteReasonRole, "deleteReason"}
    };
}

bool CommunityCommentListModel::busy() const
{
    return m_busy;
}

QString CommunityCommentListModel::lastError() const
{
    return m_lastError;
}

int CommunityCommentListModel::count() const
{
    return m_comments.size();
}

int CommunityCommentListModel::postId() const
{
    return m_postId;
}

void CommunityCommentListModel::refreshForPost(int postId, bool includeHidden)
{
    if (m_postId != postId) {
        m_postId = postId;
        emit postIdChanged();
    }
    m_includeHidden = includeHidden;
    refresh();
}

void CommunityCommentListModel::refresh()
{
    if (m_busy || m_postId <= 0) {
        return;
    }

    setBusy(true);
    setLastError(QString());
    if (!loadComments()) {
        setBusy(false);
        emit refreshFailed(m_lastError);
        return;
    }

    setBusy(false);
    emit refreshed();
}

bool CommunityCommentListModel::loadComments()
{
    DatabaseManager *manager = DatabaseManager::instance();
    if (!manager || !manager->connectToDatabase()) {
        setLastError(manager ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                             : QStringLiteral("数据库服务尚未初始化。"));
        return false;
    }

    SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn()) {
        setLastError(QStringLiteral("登录状态已失效，请重新登录。"));
        return false;
    }

    QString sql = QStringLiteral(
        "SELECT c.id, c.post_id, c.user_id, u.name AS user_name, u.avatar AS user_avatar, "
        "c.parent_id, c.reply_to_user_id, ru.name AS reply_to_user_name, "
        "c.content, c.status, c.delete_reason, c.created_at "
        "FROM community_comments c "
        "INNER JOIN users u ON u.id = c.user_id "
        "LEFT JOIN users ru ON ru.id = c.reply_to_user_id "
        "WHERE c.post_id = :post_id ");
    if (!m_includeHidden) {
        sql += QStringLiteral(
            "AND c.status = 'published' "
            "AND (c.parent_id IS NULL OR EXISTS ("
            "SELECT 1 FROM community_comments parent_comment "
            "WHERE parent_comment.id = c.parent_id "
            "AND parent_comment.status = 'published')) ");
    }
    sql += QStringLiteral(
        "ORDER BY COALESCE(c.parent_id, c.id) ASC, "
        "CASE WHEN c.parent_id IS NULL THEN 0 ELSE 1 END ASC, c.created_at ASC, c.id ASC");

    QSqlQuery query(manager->database());
    query.prepare(sql);
    query.bindValue(QStringLiteral(":post_id"), m_postId);
    if (!query.exec()) {
        setLastError(QStringLiteral("评论列表读取失败：%1。请检查社区与通知数据库迁移。")
                         .arg(query.lastError().text()));
        return false;
    }

    QVector<CommentItem> items;
    QHash<int, int> replyCounts;
    while (query.next()) {
        CommentItem item;
        item.commentId = query.value(QStringLiteral("id")).toInt();
        item.postId = query.value(QStringLiteral("post_id")).toInt();
        item.userId = query.value(QStringLiteral("user_id")).toInt();
        item.userName = query.value(QStringLiteral("user_name")).toString();
        item.userAvatar = query.value(QStringLiteral("user_avatar")).toString();
        item.parentId = query.value(QStringLiteral("parent_id")).toInt();
        item.level = item.parentId > 0 ? 1 : 0;
        item.rootCommentId = item.level == 0 ? item.commentId : item.parentId;
        item.replyToUserId = query.value(QStringLiteral("reply_to_user_id")).toInt();
        item.replyToUserName = query.value(QStringLiteral("reply_to_user_name")).toString();
        item.status = query.value(QStringLiteral("status")).toString();
        item.statusText = statusText(item.status);
        item.deleteReason = query.value(QStringLiteral("delete_reason")).toString();
        item.content = displayContent(query.value(QStringLiteral("content")).toString(), item.status);
        const QDateTime createdAt = query.value(QStringLiteral("created_at")).toDateTime();
        item.createdAt = createdAt.toString(Qt::ISODate);
        item.createdText = createdAt.toString(QStringLiteral("yyyy-MM-dd HH:mm"));
        item.isMine = item.userId == session->userId();
        item.canDelete = item.status == QStringLiteral("published")
                         && (item.isMine || session->admin());
        if (item.level == 1) {
            replyCounts[item.rootCommentId] = replyCounts.value(item.rootCommentId) + 1;
        }
        items.append(item);
    }

    for (CommentItem &item : items) {
        if (item.level == 0) {
            item.replyCount = replyCounts.value(item.commentId);
        }
    }

    beginResetModel();
    m_comments = items;
    endResetModel();
    emit countChanged();
    return true;
}

void CommunityCommentListModel::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void CommunityCommentListModel::setLastError(const QString &message)
{
    if (m_lastError == message) {
        return;
    }
    m_lastError = message;
    emit lastErrorChanged();
}

QString CommunityCommentListModel::displayContent(const QString &content, const QString &status)
{
    if (status == QStringLiteral("hidden")) {
        return QStringLiteral("该评论因违规已被管理员隐藏");
    }
    if (status == QStringLiteral("deleted")) {
        return QStringLiteral("该评论已被发布者删除");
    }
    return content;
}

QString CommunityCommentListModel::statusText(const QString &status)
{
    if (status == QStringLiteral("hidden")) {
        return QStringLiteral("违规隐藏");
    }
    if (status == QStringLiteral("deleted")) {
        return QStringLiteral("用户删除");
    }
    return QStringLiteral("正常");
}
