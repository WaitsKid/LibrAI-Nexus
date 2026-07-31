#pragma once

#include <QObject>
#include <qqmlintegration.h>

class NotificationService : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(NotificationService)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
    explicit NotificationService(QObject *parent = nullptr);

    bool busy() const;
    QString lastError() const;

    Q_INVOKABLE void markRead(int notificationId);
    Q_INVOKABLE void markAllRead();
    Q_INVOKABLE void deleteNotification(int notificationId);

signals:
    void busyChanged();
    void lastErrorChanged();
    void actionSucceeded(const QString &message);
    void actionFailed(const QString &message);
    void notificationsChanged();

private:
    void setBusy(bool busy);
    void setLastError(const QString &message);
    void fail(const QString &message);
    void succeed(const QString &message);

    bool m_busy = false;
    QString m_lastError;
};
