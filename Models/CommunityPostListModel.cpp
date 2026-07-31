#include "CommunityPostListModel.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>

CommunityPostListModel::CommunityPostListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int CommunityPostListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_posts.size();
}

QVariant CommunityPostListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_posts.size()) {
        return {};
    }

    const PostItem &item = m_posts.at(index.row());
    switch (role) {
    case PostIdRole: return item.postId;
    case UserIdRole: return item.userId;
    case UserNameRole: return item.userName;
    case UserAvatarRole: return item.userAvatar;
    case BookIdRole: return item.bookId;
    case BookTitleRole: return item.bookTitle;
    case BookAuthorRole: return item.bookAuthor;
    case BookCoverPathRole: return item.bookCoverPath;
    case PostTypeRole: return item.postType;
    case PostTypeTextRole: return item.postTypeText;
    case TitleRole: return item.title;
    case ContentRole: return item.content;
    case RatingRole: return item.rating;
    case LikeCountRole: return item.likeCount;
    case CommentCountRole: return item.commentCount;
    case LikedByMeRole: return item.likedByMe;
    case CreatedAtRole: return item.createdAt;
    case CreatedTextRole: return item.createdText;
    case IsMineRole: return item.isMine;
    case CanDeleteRole: return item.canDelete;
    case StatusRole: return item.status;
    case StatusTextRole: return item.statusText;
    case DeleteReasonRole: return item.deleteReason;
    default: return {};
    }
}

QHash<int, QByteArray> CommunityPostListModel::roleNames() const
{
    return {
        {PostIdRole, "postId"},
        {UserIdRole, "userId"},
        {UserNameRole, "userName"},
        {UserAvatarRole, "userAvatar"},
        {BookIdRole, "bookId"},
        {BookTitleRole, "bookTitle"},
        {BookAuthorRole, "bookAuthor"},
        {BookCoverPathRole, "bookCoverPath"},
        {PostTypeRole, "postType"},
        {PostTypeTextRole, "postTypeText"},
        {TitleRole, "title"},
        {ContentRole, "content"},
        {RatingRole, "rating"},
        {LikeCountRole, "likeCount"},
        {CommentCountRole, "commentCount"},
        {LikedByMeRole, "likedByMe"},
        {CreatedAtRole, "createdAt"},
        {CreatedTextRole, "createdText"},
        {IsMineRole, "isMine"},
        {CanDeleteRole, "canDelete"},
        {StatusRole, "status"},
        {StatusTextRole, "statusText"},
        {DeleteReasonRole, "deleteReason"}
    };
}

bool CommunityPostListModel::busy() const
{
    return m_busy;
}

QString CommunityPostListModel::lastError() const
{
    return m_lastError;
}

int CommunityPostListModel::count() const
{
    return m_posts.size();
}

QVariantList CommunityPostListModel::bookOptions() const
{
    return m_bookOptions;
}

void CommunityPostListModel::refresh()
{
    if (m_busy) {
        return;
    }

    setBusy(true);
    setLastError(QString());
    if (!loadBooks() || !loadPosts()) {
        setBusy(false);
        emit refreshFailed(m_lastError);
        return;
    }

    setBusy(false);
    emit refreshed();
}

void CommunityPostListModel::applyFilters(const QString &searchText,
                                          const QString &sortMode,
                                          const QString &postType,
                                          bool includeInactive)
{
    m_searchText = searchText.trimmed();
    m_sortMode = sortMode == QStringLiteral("hot") ? QStringLiteral("hot")
                                                    : QStringLiteral("latest");
    const QString normalizedType = postType.trimmed().toLower();
    m_postType = normalizedType == QStringLiteral("review")
                         || normalizedType == QStringLiteral("note")
                         || normalizedType == QStringLiteral("experience")
                     ? normalizedType
                     : QStringLiteral("all");
    m_includeInactive = includeInactive;
    refresh();
}

QVariantMap CommunityPostListModel::get(int row) const
{
    if (row < 0 || row >= m_posts.size()) {
        return {};
    }
    return toMap(m_posts.at(row));
}

bool CommunityPostListModel::loadBooks()
{
    DatabaseManager *manager = DatabaseManager::instance();
    if (!manager || !manager->connectToDatabase()) {
        setLastError(manager ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                             : QStringLiteral("数据库服务尚未初始化。"));
        return false;
    }

    QSqlQuery query(manager->database());
    query.prepare(QStringLiteral(
        "SELECT id, title, author FROM books WHERE is_deleted = 0 "
        "ORDER BY title ASC, id ASC"));
    if (!query.exec()) {
        setLastError(QStringLiteral("图书选项读取失败：%1").arg(query.lastError().text()));
        return false;
    }

    QVariantList options;
    while (query.next()) {
        QVariantMap option;
        option.insert(QStringLiteral("id"), query.value(QStringLiteral("id")));
        option.insert(QStringLiteral("title"), query.value(QStringLiteral("title")));
        option.insert(QStringLiteral("author"), query.value(QStringLiteral("author")));
        option.insert(QStringLiteral("displayText"),
                      QStringLiteral("《%1》 · %2")
                          .arg(query.value(QStringLiteral("title")).toString(),
                               query.value(QStringLiteral("author")).toString()));
        options.append(option);
    }

    if (m_bookOptions != options) {
        m_bookOptions = options;
        emit bookOptionsChanged();
    }
    return true;
}

bool CommunityPostListModel::loadPosts()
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
        "SELECT p.id, p.user_id, u.name AS user_name, u.avatar AS user_avatar, "
        "p.book_id, b.title AS book_title, b.author AS book_author, b.cover_path AS book_cover_path, "
        "p.post_type, p.title, p.content, p.rating, p.like_count, p.comment_count, "
        "p.status, p.delete_reason, p.created_at, "
        "CASE WHEN pl.user_id IS NULL THEN 0 ELSE 1 END AS liked_by_me "
        "FROM community_posts p "
        "INNER JOIN users u ON u.id = p.user_id "
        "INNER JOIN books b ON b.id = p.book_id "
        "LEFT JOIN post_likes pl ON pl.post_id = p.id AND pl.user_id = :viewer_id "
        "WHERE 1 = 1 ");

    if (!m_includeInactive) {
        sql += QStringLiteral("AND p.status = 'published' ");
    }
    if (m_postType != QStringLiteral("all")) {
        sql += QStringLiteral("AND p.post_type = :post_type ");
    }
    if (!m_searchText.isEmpty()) {
        sql += QStringLiteral(
            "AND (p.title LIKE :search OR p.content LIKE :search OR b.title LIKE :search "
            "OR b.author LIKE :search OR u.name LIKE :search) ");
    }
    sql += m_sortMode == QStringLiteral("hot")
               ? QStringLiteral("ORDER BY (p.like_count * 2 + p.comment_count) DESC, p.created_at DESC, p.id DESC")
               : QStringLiteral("ORDER BY p.created_at DESC, p.id DESC");

    QSqlQuery query(manager->database());
    query.prepare(sql);
    query.bindValue(QStringLiteral(":viewer_id"), session->userId());
    if (m_postType != QStringLiteral("all")) {
        query.bindValue(QStringLiteral(":post_type"), m_postType);
    }
    if (!m_searchText.isEmpty()) {
        query.bindValue(QStringLiteral(":search"), QStringLiteral("%") + m_searchText + QStringLiteral("%"));
    }

    if (!query.exec()) {
        setLastError(QStringLiteral("社区列表读取失败：%1。请检查社区与通知数据库迁移。")
                         .arg(query.lastError().text()));
        return false;
    }

    QVector<PostItem> items;
    while (query.next()) {
        PostItem item;
        item.postId = query.value(QStringLiteral("id")).toInt();
        item.userId = query.value(QStringLiteral("user_id")).toInt();
        item.userName = query.value(QStringLiteral("user_name")).toString();
        item.userAvatar = query.value(QStringLiteral("user_avatar")).toString();
        item.bookId = query.value(QStringLiteral("book_id")).toInt();
        item.bookTitle = query.value(QStringLiteral("book_title")).toString();
        item.bookAuthor = query.value(QStringLiteral("book_author")).toString();
        item.bookCoverPath = normalizeCoverPath(query.value(QStringLiteral("book_cover_path")).toString());
        item.postType = query.value(QStringLiteral("post_type")).toString();
        item.postTypeText = postTypeText(item.postType);
        item.title = query.value(QStringLiteral("title")).toString();
        item.content = query.value(QStringLiteral("content")).toString();
        item.rating = query.value(QStringLiteral("rating")).toInt();
        item.likeCount = query.value(QStringLiteral("like_count")).toInt();
        item.commentCount = query.value(QStringLiteral("comment_count")).toInt();
        item.likedByMe = query.value(QStringLiteral("liked_by_me")).toBool();
        const QDateTime createdAt = query.value(QStringLiteral("created_at")).toDateTime();
        item.createdAt = createdAt.toString(Qt::ISODate);
        item.createdText = createdAt.toString(QStringLiteral("yyyy-MM-dd HH:mm"));
        item.isMine = item.userId == session->userId();
        item.status = query.value(QStringLiteral("status")).toString();
        item.statusText = statusText(item.status);
        item.deleteReason = query.value(QStringLiteral("delete_reason")).toString();
        item.canDelete = item.status == QStringLiteral("published")
                         && (item.isMine || session->admin());
        items.append(item);
    }

    beginResetModel();
    m_posts = items;
    endResetModel();
    emit countChanged();
    return true;
}

void CommunityPostListModel::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void CommunityPostListModel::setLastError(const QString &message)
{
    if (m_lastError == message) {
        return;
    }
    m_lastError = message;
    emit lastErrorChanged();
}

QString CommunityPostListModel::normalizeCoverPath(const QString &path)
{
    if (path.isEmpty()) {
        return QStringLiteral("qrc:/Resource/Images/default_book_cover.png");
    }
    QString normalized = path;
    normalized.replace(QStringLiteral("qrc:/Resources/"), QStringLiteral("qrc:/Resource/"));
    return normalized;
}

QString CommunityPostListModel::postTypeText(const QString &type)
{
    if (type == QStringLiteral("note")) {
        return QStringLiteral("读书笔记");
    }
    if (type == QStringLiteral("experience")) {
        return QStringLiteral("借阅心得");
    }
    return QStringLiteral("书评");
}

QString CommunityPostListModel::statusText(const QString &status)
{
    if (status == QStringLiteral("hidden")) {
        return QStringLiteral("违规隐藏");
    }
    if (status == QStringLiteral("deleted")) {
        return QStringLiteral("用户删除");
    }
    return QStringLiteral("正常发布");
}

QVariantMap CommunityPostListModel::toMap(const PostItem &item)
{
    return {
        {QStringLiteral("postId"), item.postId},
        {QStringLiteral("userId"), item.userId},
        {QStringLiteral("userName"), item.userName},
        {QStringLiteral("userAvatar"), item.userAvatar},
        {QStringLiteral("bookId"), item.bookId},
        {QStringLiteral("bookTitle"), item.bookTitle},
        {QStringLiteral("bookAuthor"), item.bookAuthor},
        {QStringLiteral("bookCoverPath"), item.bookCoverPath},
        {QStringLiteral("postType"), item.postType},
        {QStringLiteral("postTypeText"), item.postTypeText},
        {QStringLiteral("title"), item.title},
        {QStringLiteral("content"), item.content},
        {QStringLiteral("rating"), item.rating},
        {QStringLiteral("likeCount"), item.likeCount},
        {QStringLiteral("commentCount"), item.commentCount},
        {QStringLiteral("likedByMe"), item.likedByMe},
        {QStringLiteral("createdAt"), item.createdAt},
        {QStringLiteral("createdText"), item.createdText},
        {QStringLiteral("isMine"), item.isMine},
        {QStringLiteral("canDelete"), item.canDelete},
        {QStringLiteral("status"), item.status},
        {QStringLiteral("statusText"), item.statusText},
        {QStringLiteral("deleteReason"), item.deleteReason}
    };
}
