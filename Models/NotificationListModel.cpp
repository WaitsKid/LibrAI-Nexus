#include "NotificationListModel.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>

NotificationListModel::NotificationListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int NotificationListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_notifications.size();
}

QVariant NotificationListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_notifications.size()) {
        return {};
    }

    const NotificationItem &item = m_notifications.at(index.row());
    switch (role) {
    case NotificationIdRole: return item.notificationId;
    case TypeRole: return item.type;
    case CategoryRole: return item.category;
    case CategoryTextRole: return item.categoryText;
    case TitleRole: return item.title;
    case ContentRole: return item.content;
    case RelatedIdRole: return item.relatedId;
    case RelatedTypeRole: return item.relatedType;
    case RelatedSubIdRole: return item.relatedSubId;
    case ActorUserIdRole: return item.actorUserId;
    case ActorNameRole: return item.actorName;
    case IsReadRole: return item.isRead;
    case CreatedAtRole: return item.createdAt;
    case CreatedTextRole: return item.createdText;
    case IconSourceRole: return item.iconSource;
    case ToneRole: return item.tone;
    default: return {};
    }
}

QHash<int, QByteArray> NotificationListModel::roleNames() const
{
    return {
        {NotificationIdRole, "notificationId"},
        {TypeRole, "type"},
        {CategoryRole, "category"},
        {CategoryTextRole, "categoryText"},
        {TitleRole, "title"},
        {ContentRole, "content"},
        {RelatedIdRole, "relatedId"},
        {RelatedTypeRole, "relatedType"},
        {RelatedSubIdRole, "relatedSubId"},
        {ActorUserIdRole, "actorUserId"},
        {ActorNameRole, "actorName"},
        {IsReadRole, "isRead"},
        {CreatedAtRole, "createdAt"},
        {CreatedTextRole, "createdText"},
        {IconSourceRole, "iconSource"},
        {ToneRole, "tone"}
    };
}

bool NotificationListModel::busy() const
{
    return m_busy;
}

QString NotificationListModel::lastError() const
{
    return m_lastError;
}

int NotificationListModel::count() const
{
    return m_notifications.size();
}

int NotificationListModel::unreadCount() const
{
    return m_unreadCount;
}

void NotificationListModel::refresh()
{
    if (m_busy) {
        return;
    }

    setBusy(true);
    setLastError(QString());
    if (!loadUnreadCount() || !loadNotifications()) {
        setBusy(false);
        emit refreshFailed(m_lastError);
        return;
    }

    setBusy(false);
    emit refreshed();
}

void NotificationListModel::applyFilters(const QString &category, const QString &readMode)
{
    const QString normalizedCategory = category.trimmed().toLower();
    m_category = normalizedCategory == QStringLiteral("borrow")
                         || normalizedCategory == QStringLiteral("community")
                         || normalizedCategory == QStringLiteral("system")
                     ? normalizedCategory
                     : QStringLiteral("all");

    const QString normalizedReadMode = readMode.trimmed().toLower();
    m_readMode = normalizedReadMode == QStringLiteral("unread")
                         || normalizedReadMode == QStringLiteral("read")
                     ? normalizedReadMode
                     : QStringLiteral("all");
    refresh();
}

bool NotificationListModel::loadUnreadCount()
{
    DatabaseManager *manager = DatabaseManager::instance();
    SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn()) {
        setLastError(QStringLiteral("登录状态已失效，请重新登录。"));
        return false;
    }
    if (!manager || !manager->connectToDatabase()) {
        setLastError(manager ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                             : QStringLiteral("数据库服务尚未初始化。"));
        return false;
    }

    QSqlQuery query(manager->database());
    query.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM notifications WHERE user_id = :user_id AND is_read = 0"));
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!query.exec() || !query.next()) {
        setLastError(QStringLiteral("未读消息数量读取失败：%1").arg(query.lastError().text()));
        return false;
    }

    const int unread = query.value(0).toInt();
    if (m_unreadCount != unread) {
        m_unreadCount = unread;
        emit unreadCountChanged();
    }
    return true;
}

bool NotificationListModel::loadNotifications()
{
    DatabaseManager *manager = DatabaseManager::instance();
    SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn()) {
        setLastError(QStringLiteral("登录状态已失效，请重新登录。"));
        return false;
    }
    if (!manager || !manager->connectToDatabase()) {
        setLastError(manager ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                             : QStringLiteral("数据库服务尚未初始化。"));
        return false;
    }

    QString sql = QStringLiteral(
        "SELECT n.id, n.type, n.title, n.content, n.related_id, n.related_type, "
        "n.related_sub_id, n.actor_user_id, a.name AS actor_name, n.is_read, n.created_at "
        "FROM notifications n "
        "LEFT JOIN users a ON a.id = n.actor_user_id "
        "WHERE n.user_id = :user_id ");

    if (m_category == QStringLiteral("community")) {
        sql += QStringLiteral("AND n.type LIKE 'community_%' ");
    } else if (m_category == QStringLiteral("borrow")) {
        sql += QStringLiteral(
            "AND (n.type LIKE 'borrow_%' OR n.type LIKE 'return_%' OR n.type LIKE 'renew_%') ");
    } else if (m_category == QStringLiteral("system")) {
        sql += QStringLiteral(
            "AND n.type NOT LIKE 'community_%' AND n.type NOT LIKE 'borrow_%' "
            "AND n.type NOT LIKE 'return_%' AND n.type NOT LIKE 'renew_%' ");
    }

    if (m_readMode == QStringLiteral("unread")) {
        sql += QStringLiteral("AND n.is_read = 0 ");
    } else if (m_readMode == QStringLiteral("read")) {
        sql += QStringLiteral("AND n.is_read = 1 ");
    }
    sql += QStringLiteral("ORDER BY n.created_at DESC, n.id DESC");

    QSqlQuery query(manager->database());
    query.prepare(sql);
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!query.exec()) {
        setLastError(QStringLiteral("消息列表读取失败：%1。请检查社区与通知数据库迁移。")
                         .arg(query.lastError().text()));
        return false;
    }

    QVector<NotificationItem> items;
    while (query.next()) {
        NotificationItem item;
        item.notificationId = query.value(QStringLiteral("id")).toInt();
        item.type = query.value(QStringLiteral("type")).toString();
        item.category = categoryForType(item.type);
        item.categoryText = categoryText(item.category);
        item.title = query.value(QStringLiteral("title")).toString();
        item.content = query.value(QStringLiteral("content")).toString();
        item.relatedId = query.value(QStringLiteral("related_id")).toInt();
        item.relatedType = query.value(QStringLiteral("related_type")).toString();
        item.relatedSubId = query.value(QStringLiteral("related_sub_id")).toInt();
        item.actorUserId = query.value(QStringLiteral("actor_user_id")).toInt();
        item.actorName = query.value(QStringLiteral("actor_name")).toString();
        item.isRead = query.value(QStringLiteral("is_read")).toBool();
        const QDateTime createdAt = query.value(QStringLiteral("created_at")).toDateTime();
        item.createdAt = createdAt.toString(Qt::ISODate);
        item.createdText = createdAt.toString(QStringLiteral("yyyy-MM-dd HH:mm"));
        item.iconSource = iconForCategory(item.category);
        item.tone = toneForCategory(item.category);
        items.append(item);
    }

    beginResetModel();
    m_notifications = items;
    endResetModel();
    emit countChanged();
    return true;
}

void NotificationListModel::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void NotificationListModel::setLastError(const QString &message)
{
    if (m_lastError == message) {
        return;
    }
    m_lastError = message;
    emit lastErrorChanged();
}

QString NotificationListModel::categoryForType(const QString &type)
{
    if (type.startsWith(QStringLiteral("community_"))) {
        return QStringLiteral("community");
    }
    if (type.startsWith(QStringLiteral("borrow_"))
        || type.startsWith(QStringLiteral("return_"))
        || type.startsWith(QStringLiteral("renew_"))) {
        return QStringLiteral("borrow");
    }
    return QStringLiteral("system");
}

QString NotificationListModel::categoryText(const QString &category)
{
    if (category == QStringLiteral("community")) {
        return QStringLiteral("社区互动");
    }
    if (category == QStringLiteral("borrow")) {
        return QStringLiteral("借阅业务");
    }
    return QStringLiteral("系统通知");
}

QString NotificationListModel::iconForCategory(const QString &category)
{
    if (category == QStringLiteral("community")) {
        return QStringLiteral("qrc:/Resource/Icons/icon_community.svg");
    }
    if (category == QStringLiteral("borrow")) {
        return QStringLiteral("qrc:/Resource/Icons/icon_my_borrows.svg");
    }
    return QStringLiteral("qrc:/Resource/Icons/icon_notifications.svg");
}

QString NotificationListModel::toneForCategory(const QString &category)
{
    if (category == QStringLiteral("community")) {
        return QStringLiteral("#B87935");
    }
    if (category == QStringLiteral("borrow")) {
        return QStringLiteral("#4E8A62");
    }
    return QStringLiteral("#6689A6");
}
