#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QVariantList>
#include <QVariantMap>
#include <qqmlintegration.h>

class DashboardService : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(DashboardService)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(QString lastUpdatedText READ lastUpdatedText NOTIFY lastUpdatedChanged)

    Q_PROPERTY(QVariantMap readerSummary READ readerSummary NOTIFY readerDashboardChanged)
    Q_PROPERTY(QVariantList popularBooks READ popularBooks NOTIFY readerDashboardChanged)
    Q_PROPERTY(QVariantList readerReminders READ readerReminders NOTIFY readerDashboardChanged)

    Q_PROPERTY(QVariantMap adminSummary READ adminSummary NOTIFY adminDashboardChanged)
    Q_PROPERTY(QVariantList categoryStats READ categoryStats NOTIFY adminDashboardChanged)
    Q_PROPERTY(QVariantList pendingAudits READ pendingAudits NOTIFY adminDashboardChanged)

public:
    explicit DashboardService(QObject *parent = nullptr);

    bool busy() const;
    QString lastError() const;
    QString lastUpdatedText() const;

    QVariantMap readerSummary() const;
    QVariantList popularBooks() const;
    QVariantList readerReminders() const;

    QVariantMap adminSummary() const;
    QVariantList categoryStats() const;
    QVariantList pendingAudits() const;

    Q_INVOKABLE void refreshReaderDashboard();
    Q_INVOKABLE void refreshAdminDashboard();

signals:
    void busyChanged();
    void lastErrorChanged();
    void lastUpdatedChanged();
    void readerDashboardChanged();
    void adminDashboardChanged();
    void loadFailed(const QString &message);

private:
    bool prepareDatabase(QSqlDatabase &database, bool requireAdmin);
    void setBusy(bool busy);
    void setLastError(const QString &message);
    void setLastUpdatedNow();
    void fail(const QString &message);

    static QString formatDateTime(const QVariant &value);
    static QString requestTypeText(const QString &status);

    bool m_busy = false;
    QString m_lastError;
    QString m_lastUpdatedText;

    QVariantMap m_readerSummary;
    QVariantList m_popularBooks;
    QVariantList m_readerReminders;

    QVariantMap m_adminSummary;
    QVariantList m_categoryStats;
    QVariantList m_pendingAudits;
};
