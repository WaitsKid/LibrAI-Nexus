#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <qqmlintegration.h>

class QSqlQuery;

class LibraryService : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(LibraryService)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(QVariantList favoriteBooks READ favoriteBooks NOTIFY libraryChanged)
    Q_PROPERTY(QVariantList recentBooks READ recentBooks NOTIFY libraryChanged)
    Q_PROPERTY(int favoriteCount READ favoriteCount NOTIFY libraryChanged)
    Q_PROPERTY(int recentCount READ recentCount NOTIFY libraryChanged)

public:
    explicit LibraryService(QObject *parent = nullptr);

    bool busy() const;
    QString lastError() const;
    QVariantList favoriteBooks() const;
    QVariantList recentBooks() const;
    int favoriteCount() const;
    int recentCount() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void toggleFavorite(int bookId);
    Q_INVOKABLE void recordView(int bookId);
    Q_INVOKABLE void removeRecent(int bookId);
    Q_INVOKABLE void clearRecent();

signals:
    void busyChanged();
    void lastErrorChanged();
    void libraryChanged();
    void favoriteStateChanged(int bookId, bool isFavorite);
    void actionSucceeded(const QString &message);
    void actionFailed(const QString &message);

private:
    bool ensureReaderSession();
    bool loadLibrary();
    QVariantMap bookMapFromQuery(const QSqlQuery &query) const;
    void setBusy(bool busy);
    void setLastError(const QString &message);
    void fail(const QString &message);

    bool m_busy = false;
    QString m_lastError;
    QVariantList m_favoriteBooks;
    QVariantList m_recentBooks;
};
