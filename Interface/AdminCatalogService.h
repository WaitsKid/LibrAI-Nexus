#pragma once

#include <QObject>
#include <QHash>
#include <QList>
#include <QStringList>
#include <QSqlDatabase>
#include <QSqlError>
#include <QVariantList>
#include <QVariantMap>
#include <qqmlintegration.h>

class AdminCatalogService : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(AdminCatalogService)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
    explicit AdminCatalogService(QObject *parent = nullptr);

    bool busy() const;
    QString lastError() const;

    Q_INVOKABLE void createBook(const QVariantMap &bookData);
    Q_INVOKABLE void updateBook(int bookId, const QVariantMap &bookData);
    Q_INVOKABLE void updateBookStock(int bookId, int totalCount);
    Q_INVOKABLE void setBookStatus(int bookId, const QString &status);
    Q_INVOKABLE void deleteBook(int bookId);
    Q_INVOKABLE void setBooksStatus(const QVariantList &bookIds, const QString &status);
    Q_INVOKABLE void importBooksCsv(const QString &fileUrl);
    Q_INVOKABLE void exportBooksCsv(const QString &fileUrl, const QVariantList &books);
    Q_INVOKABLE void exportBookImportTemplate(const QString &fileUrl);

    Q_INVOKABLE void createCategory(const QString &name, const QString &description);
    Q_INVOKABLE void updateCategory(int categoryId,
                                    const QString &name,
                                    const QString &description);
    Q_INVOKABLE void deleteCategory(int categoryId);

signals:
    void busyChanged();
    void lastErrorChanged();
    void operationFailed(const QString &message);

    void bookCreated(int bookId, const QString &message);
    void bookUpdated(int bookId, const QString &message);
    void bookStockUpdated(int bookId,
                          int totalCount,
                          int availableCount,
                          const QString &message);
    void bookStatusUpdated(int bookId, const QString &status, const QString &message);
    void bookDeleted(int bookId, const QString &message);
    void booksStatusUpdated(int affectedCount, const QString &status, const QString &message);
    void booksImported(int createdCount, int updatedCount, int skippedCount, const QString &message);
    void booksExported(int count, const QString &filePath, const QString &message);
    void bookImportTemplateExported(const QString &filePath, const QString &message);

    void categoryCreated(int categoryId, const QString &message);
    void categoryUpdated(int categoryId, const QString &message);
    void categoryDeleted(int categoryId, const QString &message);

private:
    bool prepareAdminDatabase(QSqlDatabase &database);
    bool validateBookData(const QVariantMap &input, QVariantMap &normalized);
    bool prepareCoverPath(const QString &source,
                          QString &storedPath,
                          QString &copiedFilePath);
    int checkedOutCount(QSqlDatabase &database, int bookId, bool *ok);
    int unresolvedBorrowCount(QSqlDatabase &database, int bookId, bool *ok);
    int ensureCategory(QSqlDatabase &database,
                       const QString &categoryName,
                       QHash<QString, int> &categoryCache,
                       QString &errorMessage);
    static QList<QStringList> parseCsv(const QByteArray &content, QString &errorMessage);
    static QString csvEscape(const QString &value);
    static QString normalizedLocalFilePath(const QString &fileUrl);
    static QString normalizedHeader(const QString &header);
    static QVariant nullableInteger(int value);
    static QVariant nullableDate(const QString &isoDate);
    static QString friendlyDatabaseError(const QString &prefix, const QSqlError &error);
    static QString normalizeResourcePath(const QString &path);

    void setBusy(bool busy);
    void setLastError(const QString &message);
    void fail(const QString &message);

    bool m_busy = false;
    QString m_lastError;
};
