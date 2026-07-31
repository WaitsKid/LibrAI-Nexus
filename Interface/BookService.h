#pragma once

#include <QObject>
#include <qqmlintegration.h>

class BookService : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(BookService)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
    explicit BookService(QObject *parent = nullptr);

    bool busy() const;
    QString lastError() const;

    Q_INVOKABLE void requestBorrow(int bookId);

signals:
    void busyChanged();
    void lastErrorChanged();
    void borrowRequestSucceeded(int bookId, const QString &bookTitle);
    void borrowRequestFailed(const QString &message);

private:
    void setBusy(bool busy);
    void setLastError(const QString &message);
    void fail(const QString &message);

    bool m_busy = false;
    QString m_lastError;
};
