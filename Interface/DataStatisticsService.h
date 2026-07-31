#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QVariantList>
#include <QVariantMap>
#include <qqmlintegration.h>

class DataStatisticsService : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(DataStatisticsService)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(QString lastUpdatedText READ lastUpdatedText NOTIFY statisticsChanged)
    Q_PROPERTY(int selectedDays READ selectedDays NOTIFY statisticsChanged)
    Q_PROPERTY(QVariantMap summary READ summary NOTIFY statisticsChanged)
    Q_PROPERTY(QVariantList categoryInventory READ categoryInventory NOTIFY statisticsChanged)
    Q_PROPERTY(QVariantList bookRanking READ bookRanking NOTIFY statisticsChanged)
    Q_PROPERTY(QVariantList userRanking READ userRanking NOTIFY statisticsChanged)
    Q_PROPERTY(QVariantList borrowStatusDistribution READ borrowStatusDistribution NOTIFY statisticsChanged)
    Q_PROPERTY(QVariantList borrowTrend READ borrowTrend NOTIFY statisticsChanged)
    Q_PROPERTY(QVariantList communityTrend READ communityTrend NOTIFY statisticsChanged)

public:
    explicit DataStatisticsService(QObject *parent = nullptr);

    bool busy() const;
    QString lastError() const;
    QString lastUpdatedText() const;
    int selectedDays() const;
    QVariantMap summary() const;
    QVariantList categoryInventory() const;
    QVariantList bookRanking() const;
    QVariantList userRanking() const;
    QVariantList borrowStatusDistribution() const;
    QVariantList borrowTrend() const;
    QVariantList communityTrend() const;

    Q_INVOKABLE void refresh(int days);

signals:
    void busyChanged();
    void lastErrorChanged();
    void statisticsChanged();
    void loadFailed(const QString &message);

private:
    bool prepareDatabase(QSqlDatabase &database);
    void setBusy(bool busy);
    void setLastError(const QString &message);
    void fail(const QString &message);

    bool m_busy = false;
    QString m_lastError;
    QString m_lastUpdatedText;
    int m_selectedDays = 7;
    QVariantMap m_summary;
    QVariantList m_categoryInventory;
    QVariantList m_bookRanking;
    QVariantList m_userRanking;
    QVariantList m_borrowStatusDistribution;
    QVariantList m_borrowTrend;
    QVariantList m_communityTrend;
};
