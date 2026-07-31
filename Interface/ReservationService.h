#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <qqmlintegration.h>

class QSqlDatabase;
class QSqlQuery;

class ReservationService : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(ReservationService)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(QVariantList mineReservations READ mineReservations NOTIFY reservationsChanged)
    Q_PROPERTY(QVariantList adminReservations READ adminReservations NOTIFY reservationsChanged)
    Q_PROPERTY(QVariantMap rules READ rules NOTIFY rulesChanged)
    Q_PROPERTY(int mineActiveCount READ mineActiveCount NOTIFY reservationsChanged)
    Q_PROPERTY(int adminWaitingCount READ adminWaitingCount NOTIFY reservationsChanged)
    Q_PROPERTY(int adminReadyCount READ adminReadyCount NOTIFY reservationsChanged)

public:
    explicit ReservationService(QObject *parent = nullptr);

    bool busy() const;
    QString lastError() const;
    QVariantList mineReservations() const;
    QVariantList adminReservations() const;
    QVariantMap rules() const;
    int mineActiveCount() const;
    int adminWaitingCount() const;
    int adminReadyCount() const;

    Q_INVOKABLE void refreshMine();
    Q_INVOKABLE void refreshAdmin(const QString &statusFilter = QStringLiteral("active"),
                                  const QString &searchText = QString());
    Q_INVOKABLE void requestReservation(int bookId);
    Q_INVOKABLE void cancelReservation(int reservationId);
    Q_INVOKABLE void convertToBorrow(int reservationId);
    Q_INVOKABLE void adminMarkReady(int reservationId);
    Q_INVOKABLE void adminCancel(int reservationId, const QString &reason);
    Q_INVOKABLE void saveRules(int maxActiveBorrows,
                               int borrowDays,
                               int renewDays,
                               int maxRenewals,
                               int pickupDays,
                               int minCreditScore);

signals:
    void busyChanged();
    void lastErrorChanged();
    void reservationsChanged();
    void rulesChanged();
    void actionSucceeded(const QString &message);
    void actionFailed(const QString &message);

private:
    bool prepareDatabase(QSqlDatabase &database);
    bool ensureReader();
    bool ensureAdmin();
    bool expireOverdueReservations(QSqlDatabase &database);
    bool loadRules(QSqlDatabase &database);
    bool loadMineData(QSqlDatabase &database);
    bool loadAdminData(QSqlDatabase &database);
    bool writeNotification(QSqlDatabase &database,
                           int userId,
                           const QString &type,
                           const QString &title,
                           const QString &content,
                           int relatedId);
    QVariantMap reservationMapFromQuery(const QSqlQuery &query, bool adminMode) const;
    static QString normalizeCoverPath(const QString &path);
    static QString statusText(const QString &status);
    static QString statusTone(const QString &status);

    void setBusy(bool busy);
    void setLastError(const QString &message);
    void fail(const QString &message);
    void succeed(const QString &message);

    bool m_busy = false;
    QString m_lastError;
    QVariantList m_mineReservations;
    QVariantList m_adminReservations;
    QVariantMap m_rules;
    int m_mineActiveCount = 0;
    int m_adminWaitingCount = 0;
    int m_adminReadyCount = 0;
    QString m_adminStatusFilter = QStringLiteral("active");
    QString m_adminSearchText;
};
