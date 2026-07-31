#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <qqmlintegration.h>

class AdminReaderDetailService : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(AdminReaderDetailService)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(QVariantMap reader READ reader NOTIFY detailChanged)
    Q_PROPERTY(QVariantList borrowHistory READ borrowHistory NOTIFY detailChanged)
    Q_PROPERTY(QVariantList communityPosts READ communityPosts NOTIFY detailChanged)

public:
    explicit AdminReaderDetailService(QObject *parent = nullptr);

    bool busy() const;
    QString lastError() const;
    QVariantMap reader() const;
    QVariantList borrowHistory() const;
    QVariantList communityPosts() const;

    Q_INVOKABLE void loadReader(int userId);
    Q_INVOKABLE void clear();

signals:
    void busyChanged();
    void lastErrorChanged();
    void detailChanged();
    void detailLoaded(int userId);
    void loadFailed(const QString &message);

private:
    bool prepareDatabase();
    bool loadReaderProfile(int userId, QVariantMap &readerData);
    bool loadBorrowHistory(int userId, QVariantList &rows);
    bool loadCommunityPosts(int userId, QVariantList &rows);
    void setBusy(bool busy);
    void setLastError(const QString &message);
    void fail(const QString &message);
    static QString dateTimeText(const QVariant &value);
    static QString dateText(const QVariant &value);
    static QString normalizeResourcePath(const QString &path);

    bool m_busy = false;
    QString m_lastError;
    QVariantMap m_reader;
    QVariantList m_borrowHistory;
    QVariantList m_communityPosts;
};
