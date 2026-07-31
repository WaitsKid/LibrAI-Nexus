#include "NotificationService.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QSqlError>
#include <QSqlQuery>

NotificationService::NotificationService(QObject *parent)
    : QObject(parent)
{
}

bool NotificationService::busy() const
{
    return m_busy;
}

QString NotificationService::lastError() const
{
    return m_lastError;
}

void NotificationService::markRead(int notificationId)
{
    if (m_busy || notificationId <= 0) {
        return;
    }

    SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn()) {
        fail(QStringLiteral("请先登录后再处理消息。"));
        return;
    }

    setBusy(true);
    setLastError(QString());
    DatabaseManager *manager = DatabaseManager::instance();
    if (!manager || !manager->connectToDatabase()) {
        fail(manager ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                     : QStringLiteral("数据库服务尚未初始化。"));
        return;
    }

    QSqlQuery query(manager->database());
    query.prepare(QStringLiteral(
        "UPDATE notifications SET is_read = 1 "
        "WHERE id = :notification_id AND user_id = :user_id"));
    query.bindValue(QStringLiteral(":notification_id"), notificationId);
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!query.exec()) {
        fail(QStringLiteral("消息状态更新失败：%1").arg(query.lastError().text()));
        return;
    }

    setBusy(false);
    emit notificationsChanged();
    succeed(QStringLiteral("消息已标记为已读。"));
}

void NotificationService::markAllRead()
{
    if (m_busy) {
        return;
    }

    SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn()) {
        fail(QStringLiteral("请先登录后再处理消息。"));
        return;
    }

    setBusy(true);
    setLastError(QString());
    DatabaseManager *manager = DatabaseManager::instance();
    if (!manager || !manager->connectToDatabase()) {
        fail(manager ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                     : QStringLiteral("数据库服务尚未初始化。"));
        return;
    }

    QSqlQuery query(manager->database());
    query.prepare(QStringLiteral(
        "UPDATE notifications SET is_read = 1 WHERE user_id = :user_id AND is_read = 0"));
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!query.exec()) {
        fail(QStringLiteral("全部已读操作失败：%1").arg(query.lastError().text()));
        return;
    }

    setBusy(false);
    emit notificationsChanged();
    succeed(QStringLiteral("全部消息已标记为已读。"));
}

void NotificationService::deleteNotification(int notificationId)
{
    if (m_busy || notificationId <= 0) {
        return;
    }

    SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn()) {
        fail(QStringLiteral("请先登录后再删除消息。"));
        return;
    }

    setBusy(true);
    setLastError(QString());
    DatabaseManager *manager = DatabaseManager::instance();
    if (!manager || !manager->connectToDatabase()) {
        fail(manager ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                     : QStringLiteral("数据库服务尚未初始化。"));
        return;
    }

    QSqlQuery query(manager->database());
    query.prepare(QStringLiteral(
        "DELETE FROM notifications WHERE id = :notification_id AND user_id = :user_id"));
    query.bindValue(QStringLiteral(":notification_id"), notificationId);
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!query.exec()) {
        fail(QStringLiteral("消息删除失败：%1").arg(query.lastError().text()));
        return;
    }
    if (query.numRowsAffected() <= 0) {
        fail(QStringLiteral("消息不存在，或不属于当前用户。"));
        return;
    }

    setBusy(false);
    emit notificationsChanged();
    succeed(QStringLiteral("消息已删除。"));
}

void NotificationService::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void NotificationService::setLastError(const QString &message)
{
    if (m_lastError == message) {
        return;
    }
    m_lastError = message;
    emit lastErrorChanged();
}

void NotificationService::fail(const QString &message)
{
    setLastError(message);
    setBusy(false);
    emit actionFailed(message);
}

void NotificationService::succeed(const QString &message)
{
    setLastError(QString());
    setBusy(false);
    emit actionSucceeded(message);
}
