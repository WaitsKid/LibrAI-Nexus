#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QVariantMap>
#include <qqmlintegration.h>

class BorrowService : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(BorrowService)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
    explicit BorrowService(QObject *parent = nullptr);

    bool busy() const;
    QString lastError() const;

    Q_INVOKABLE void requestReturn(int recordId);
    Q_INVOKABLE void requestRenew(int recordId);
    Q_INVOKABLE void approveAudit(int recordId);
    Q_INVOKABLE void rejectAudit(int recordId, const QString &reason);
    Q_INVOKABLE void adminConfirmReturn(int recordId);

signals:
    void busyChanged();
    void lastErrorChanged();
    void actionSucceeded(const QString &message);
    void actionFailed(const QString &message);

private:
    bool prepareDatabase(QSqlDatabase &database);
    bool ensureReader() const;
    bool ensureAdmin() const;
    bool loadLockedRecord(QSqlDatabase &database, int recordId, QVariantMap &record);
    bool writeNotification(QSqlDatabase &database,
                           int userId,
                           const QString &type,
                           const QString &title,
                           const QString &content,
                           int relatedId);

    bool approveBorrow(QSqlDatabase &database, const QVariantMap &record);
    bool approveReturn(QSqlDatabase &database, const QVariantMap &record);
    bool approveRenew(QSqlDatabase &database, const QVariantMap &record);

    void setBusy(bool busy);
    void setLastError(const QString &message);
    void fail(const QString &message);
    void succeed(const QString &message);

    bool m_busy = false;
    QString m_lastError;
};
