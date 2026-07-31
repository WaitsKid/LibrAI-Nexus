#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <qqmlintegration.h>

class AdminUserService : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(AdminUserService)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
    explicit AdminUserService(QObject *parent = nullptr);

    bool busy() const;
    QString lastError() const;

    Q_INVOKABLE void updateReaderProfile(int userId,
                                         const QString &name,
                                         const QString &className,
                                         const QString &email,
                                         const QString &phone);
    Q_INVOKABLE void setReaderStatus(int userId, const QString &status, const QString &reason);
    Q_INVOKABLE void setCreditScore(int userId, int score, const QString &reason);
    Q_INVOKABLE void setMemberLevel(int userId, const QString &memberLevel, const QString &reason);

signals:
    void busyChanged();
    void lastErrorChanged();
    void operationFailed(const QString &message);
    void readerUpdated(int userId, const QString &message);
    void readerStatusUpdated(int userId, const QString &status, const QString &message);
    void creditScoreUpdated(int userId, int score, const QString &message);
    void memberLevelUpdated(int userId, const QString &memberLevel, const QString &message);

private:
    bool prepareAdminDatabase(QSqlDatabase &database);
    bool lockReader(QSqlDatabase &database, int userId, QString &account, QString &name);
    bool writeNotification(QSqlDatabase &database, int userId, const QString &type,
                           const QString &title, const QString &content);
    void setBusy(bool busy);
    void setLastError(const QString &message);
    void fail(const QString &message);

    bool m_busy = false;
    QString m_lastError;
};
