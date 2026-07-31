#include "AdminCatalogService.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMetaType>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QUrl>
#include <QUuid>

#include <utility>

AdminCatalogService::AdminCatalogService(QObject *parent)
    : QObject(parent)
{
}

bool AdminCatalogService::busy() const
{
    return m_busy;
}

QString AdminCatalogService::lastError() const
{
    return m_lastError;
}

void AdminCatalogService::createBook(const QVariantMap &bookData)
{
    if (m_busy) {
        return;
    }

    QVariantMap normalized;
    if (!validateBookData(bookData, normalized)) {
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareAdminDatabase(database)) {
        return;
    }

    QString storedCoverPath;
    QString copiedFilePath;
    if (!prepareCoverPath(normalized.value(QStringLiteral("coverPath")).toString(),
                          storedCoverPath,
                          copiedFilePath)) {
        return;
    }

    if (!database.transaction()) {
        if (!copiedFilePath.isEmpty()) {
            QFile::remove(copiedFilePath);
        }
        fail(QStringLiteral("无法开启新增图书事务：%1").arg(database.lastError().text()));
        return;
    }

    const QString isbn = normalized.value(QStringLiteral("isbn")).toString();
    int bookId = 0;
    bool restoredDeletedBook = false;

    QSqlQuery existingQuery(database);
    existingQuery.prepare(QStringLiteral(
        "SELECT id, is_deleted FROM books WHERE isbn = :isbn FOR UPDATE"));
    existingQuery.bindValue(QStringLiteral(":isbn"), isbn);
    if (!existingQuery.exec()) {
        const QString message = QStringLiteral("ISBN 检查失败：%1")
                                    .arg(existingQuery.lastError().text());
        database.rollback();
        if (!copiedFilePath.isEmpty()) {
            QFile::remove(copiedFilePath);
        }
        fail(message);
        return;
    }

    if (existingQuery.next()) {
        bookId = existingQuery.value(QStringLiteral("id")).toInt();
        const bool isDeleted = existingQuery.value(QStringLiteral("is_deleted")).toBool();
        if (!isDeleted) {
            database.rollback();
            if (!copiedFilePath.isEmpty()) {
                QFile::remove(copiedFilePath);
            }
            fail(QStringLiteral("ISBN %1 已存在，请检查后再提交。").arg(isbn));
            return;
        }

        QSqlQuery restoreQuery(database);
        restoreQuery.prepare(QStringLiteral(
            "UPDATE books SET title = :title, author = :author, publisher = :publisher, "
            "publish_date = :publish_date, category_id = :category_id, description = :description, "
            "cover_path = :cover_path, location = :location, total_count = :total_count, "
            "available_count = :total_count, status = :status, is_deleted = 0 "
            "WHERE id = :book_id AND is_deleted = 1"));
        restoreQuery.bindValue(QStringLiteral(":title"), normalized.value(QStringLiteral("title")));
        restoreQuery.bindValue(QStringLiteral(":author"), normalized.value(QStringLiteral("author")));
        restoreQuery.bindValue(QStringLiteral(":publisher"), normalized.value(QStringLiteral("publisher")));
        restoreQuery.bindValue(QStringLiteral(":publish_date"),
                               nullableDate(normalized.value(QStringLiteral("publishDate")).toString()));
        restoreQuery.bindValue(QStringLiteral(":category_id"),
                               nullableInteger(normalized.value(QStringLiteral("categoryId")).toInt()));
        restoreQuery.bindValue(QStringLiteral(":description"),
                               normalized.value(QStringLiteral("description")));
        restoreQuery.bindValue(QStringLiteral(":cover_path"), storedCoverPath);
        restoreQuery.bindValue(QStringLiteral(":location"),
                               normalized.value(QStringLiteral("location")));
        restoreQuery.bindValue(QStringLiteral(":total_count"),
                               normalized.value(QStringLiteral("totalCount")));
        restoreQuery.bindValue(QStringLiteral(":status"), normalized.value(QStringLiteral("status")));
        restoreQuery.bindValue(QStringLiteral(":book_id"), bookId);
        if (!restoreQuery.exec()) {
            const QString message = friendlyDatabaseError(QStringLiteral("恢复已删除图书失败"),
                                                          restoreQuery.lastError());
            database.rollback();
            if (!copiedFilePath.isEmpty()) {
                QFile::remove(copiedFilePath);
            }
            fail(message);
            return;
        }
        restoredDeletedBook = true;
    } else {
        QSqlQuery insertQuery(database);
        insertQuery.prepare(QStringLiteral(
            "INSERT INTO books (isbn, title, author, publisher, publish_date, category_id, "
            "description, cover_path, location, total_count, available_count, borrow_count, "
            "status, is_deleted) "
            "VALUES (:isbn, :title, :author, :publisher, :publish_date, :category_id, "
            ":description, :cover_path, :location, :total_count, :total_count, 0, :status, 0)"));
        insertQuery.bindValue(QStringLiteral(":isbn"), isbn);
        insertQuery.bindValue(QStringLiteral(":title"), normalized.value(QStringLiteral("title")));
        insertQuery.bindValue(QStringLiteral(":author"), normalized.value(QStringLiteral("author")));
        insertQuery.bindValue(QStringLiteral(":publisher"), normalized.value(QStringLiteral("publisher")));
        insertQuery.bindValue(QStringLiteral(":publish_date"),
                              nullableDate(normalized.value(QStringLiteral("publishDate")).toString()));
        insertQuery.bindValue(QStringLiteral(":category_id"),
                              nullableInteger(normalized.value(QStringLiteral("categoryId")).toInt()));
        insertQuery.bindValue(QStringLiteral(":description"),
                              normalized.value(QStringLiteral("description")));
        insertQuery.bindValue(QStringLiteral(":cover_path"), storedCoverPath);
        insertQuery.bindValue(QStringLiteral(":location"),
                              normalized.value(QStringLiteral("location")));
        insertQuery.bindValue(QStringLiteral(":total_count"),
                              normalized.value(QStringLiteral("totalCount")));
        insertQuery.bindValue(QStringLiteral(":status"), normalized.value(QStringLiteral("status")));

        if (!insertQuery.exec()) {
            const QString message = friendlyDatabaseError(QStringLiteral("新增图书失败"),
                                                          insertQuery.lastError());
            database.rollback();
            if (!copiedFilePath.isEmpty()) {
                QFile::remove(copiedFilePath);
            }
            fail(message);
            return;
        }
        bookId = insertQuery.lastInsertId().toInt();
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("新增图书保存失败：%1").arg(database.lastError().text());
        database.rollback();
        if (!copiedFilePath.isEmpty()) {
            QFile::remove(copiedFilePath);
        }
        fail(message);
        return;
    }

    setBusy(false);
    emit bookCreated(bookId,
                     restoredDeletedBook
                         ? QStringLiteral("《%1》已恢复到当前馆藏，原历史借阅数据仍保留。")
                               .arg(normalized.value(QStringLiteral("title")).toString())
                         : QStringLiteral("《%1》已成功加入馆藏。")
                               .arg(normalized.value(QStringLiteral("title")).toString()));
}

void AdminCatalogService::updateBook(int bookId, const QVariantMap &bookData)
{
    if (m_busy) {
        return;
    }
    if (bookId <= 0) {
        fail(QStringLiteral("图书编号无效，请刷新后重试。"));
        return;
    }

    QVariantMap normalized;
    if (!validateBookData(bookData, normalized)) {
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareAdminDatabase(database)) {
        return;
    }

    QString storedCoverPath;
    QString copiedFilePath;
    if (!prepareCoverPath(normalized.value(QStringLiteral("coverPath")).toString(),
                          storedCoverPath,
                          copiedFilePath)) {
        return;
    }

    if (!database.transaction()) {
        if (!copiedFilePath.isEmpty()) {
            QFile::remove(copiedFilePath);
        }
        fail(QStringLiteral("无法开启编辑图书事务：%1").arg(database.lastError().text()));
        return;
    }

    QSqlQuery lockQuery(database);
    lockQuery.prepare(QStringLiteral(
        "SELECT title FROM books WHERE id = :book_id AND is_deleted = 0 FOR UPDATE"));
    lockQuery.bindValue(QStringLiteral(":book_id"), bookId);
    if (!lockQuery.exec() || !lockQuery.next()) {
        const QString message = lockQuery.lastError().isValid()
                                    ? QStringLiteral("读取图书信息失败：%1").arg(lockQuery.lastError().text())
                                    : QStringLiteral("该图书不存在或已经删除。");
        database.rollback();
        if (!copiedFilePath.isEmpty()) {
            QFile::remove(copiedFilePath);
        }
        fail(message);
        return;
    }

    bool countOk = false;
    const int borrowedCopies = checkedOutCount(database, bookId, &countOk);
    if (!countOk) {
        database.rollback();
        if (!copiedFilePath.isEmpty()) {
            QFile::remove(copiedFilePath);
        }
        return;
    }

    const int totalCount = normalized.value(QStringLiteral("totalCount")).toInt();
    if (totalCount < borrowedCopies) {
        database.rollback();
        if (!copiedFilePath.isEmpty()) {
            QFile::remove(copiedFilePath);
        }
        fail(QStringLiteral("当前仍有 %1 册未归还，总库存不能调整为 %2 册。")
                 .arg(borrowedCopies)
                 .arg(totalCount));
        return;
    }

    const int availableCount = totalCount - borrowedCopies;
    QSqlQuery updateQuery(database);
    updateQuery.prepare(QStringLiteral(
        "UPDATE books SET isbn = :isbn, title = :title, author = :author, "
        "publisher = :publisher, publish_date = :publish_date, category_id = :category_id, "
        "description = :description, cover_path = :cover_path, location = :location, "
        "total_count = :total_count, available_count = :available_count, status = :status "
        "WHERE id = :book_id AND is_deleted = 0"));
    updateQuery.bindValue(QStringLiteral(":isbn"), normalized.value(QStringLiteral("isbn")));
    updateQuery.bindValue(QStringLiteral(":title"), normalized.value(QStringLiteral("title")));
    updateQuery.bindValue(QStringLiteral(":author"), normalized.value(QStringLiteral("author")));
    updateQuery.bindValue(QStringLiteral(":publisher"), normalized.value(QStringLiteral("publisher")));
    updateQuery.bindValue(QStringLiteral(":publish_date"),
                          nullableDate(normalized.value(QStringLiteral("publishDate")).toString()));
    updateQuery.bindValue(QStringLiteral(":category_id"),
                          nullableInteger(normalized.value(QStringLiteral("categoryId")).toInt()));
    updateQuery.bindValue(QStringLiteral(":description"), normalized.value(QStringLiteral("description")));
    updateQuery.bindValue(QStringLiteral(":cover_path"), storedCoverPath);
    updateQuery.bindValue(QStringLiteral(":location"), normalized.value(QStringLiteral("location")));
    updateQuery.bindValue(QStringLiteral(":total_count"), totalCount);
    updateQuery.bindValue(QStringLiteral(":available_count"), availableCount);
    updateQuery.bindValue(QStringLiteral(":status"), normalized.value(QStringLiteral("status")));
    updateQuery.bindValue(QStringLiteral(":book_id"), bookId);

    if (!updateQuery.exec()) {
        const QString message = friendlyDatabaseError(QStringLiteral("编辑图书失败"),
                                                       updateQuery.lastError());
        database.rollback();
        if (!copiedFilePath.isEmpty()) {
            QFile::remove(copiedFilePath);
        }
        fail(message);
        return;
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("图书修改保存失败：%1").arg(database.lastError().text());
        database.rollback();
        if (!copiedFilePath.isEmpty()) {
            QFile::remove(copiedFilePath);
        }
        fail(message);
        return;
    }

    setBusy(false);
    emit bookUpdated(bookId,
                     QStringLiteral("《%1》的馆藏信息已更新。")
                         .arg(normalized.value(QStringLiteral("title")).toString()));
}

void AdminCatalogService::updateBookStock(int bookId, int totalCount)
{
    if (m_busy) {
        return;
    }
    if (bookId <= 0 || totalCount < 0 || totalCount > 9999) {
        fail(QStringLiteral("库存数量必须在 0 到 9999 之间。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareAdminDatabase(database)) {
        return;
    }
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启库存调整事务：%1").arg(database.lastError().text()));
        return;
    }

    QSqlQuery lockQuery(database);
    lockQuery.prepare(QStringLiteral(
        "SELECT title FROM books WHERE id = :book_id AND is_deleted = 0 FOR UPDATE"));
    lockQuery.bindValue(QStringLiteral(":book_id"), bookId);
    if (!lockQuery.exec() || !lockQuery.next()) {
        const QString message = lockQuery.lastError().isValid()
                                    ? QStringLiteral("读取图书信息失败：%1").arg(lockQuery.lastError().text())
                                    : QStringLiteral("该图书不存在或已经删除。");
        database.rollback();
        fail(message);
        return;
    }

    const QString title = lockQuery.value(QStringLiteral("title")).toString();
    bool countOk = false;
    const int borrowedCopies = checkedOutCount(database, bookId, &countOk);
    if (!countOk) {
        database.rollback();
        return;
    }
    if (totalCount < borrowedCopies) {
        database.rollback();
        fail(QStringLiteral("《%1》仍有 %2 册未归还，总库存不能低于该数量。")
                 .arg(title)
                 .arg(borrowedCopies));
        return;
    }

    const int availableCount = totalCount - borrowedCopies;
    QSqlQuery updateQuery(database);
    updateQuery.prepare(QStringLiteral(
        "UPDATE books SET total_count = :total_count, available_count = :available_count "
        "WHERE id = :book_id AND is_deleted = 0"));
    updateQuery.bindValue(QStringLiteral(":total_count"), totalCount);
    updateQuery.bindValue(QStringLiteral(":available_count"), availableCount);
    updateQuery.bindValue(QStringLiteral(":book_id"), bookId);

    if (!updateQuery.exec()) {
        const QString message = QStringLiteral("库存调整失败：%1")
                                    .arg(updateQuery.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("库存调整保存失败：%1").arg(database.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    setBusy(false);
    emit bookStockUpdated(bookId,
                          totalCount,
                          availableCount,
                          QStringLiteral("《%1》的库存已调整为 %2 册，可借 %3 册。")
                              .arg(title)
                              .arg(totalCount)
                              .arg(availableCount));
}

void AdminCatalogService::setBookStatus(int bookId, const QString &status)
{
    if (m_busy) {
        return;
    }

    const QString normalizedStatus = status.trimmed().toLower();
    if (bookId <= 0
        || (normalizedStatus != QStringLiteral("available")
            && normalizedStatus != QStringLiteral("offline"))) {
        fail(QStringLiteral("图书状态参数无效。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareAdminDatabase(database)) {
        return;
    }

    QSqlQuery query(database);
    query.prepare(QStringLiteral(
        "UPDATE books SET status = :status WHERE id = :book_id AND is_deleted = 0"));
    query.bindValue(QStringLiteral(":status"), normalizedStatus);
    query.bindValue(QStringLiteral(":book_id"), bookId);

    if (!query.exec() || query.numRowsAffected() != 1) {
        const QString message = query.lastError().isValid()
                                    ? QStringLiteral("图书状态修改失败：%1").arg(query.lastError().text())
                                    : QStringLiteral("该图书不存在、已删除或状态没有变化。");
        fail(message);
        return;
    }

    setBusy(false);
    emit bookStatusUpdated(bookId,
                           normalizedStatus,
                           normalizedStatus == QStringLiteral("available")
                               ? QStringLiteral("图书已上架，读者端可以查询和申请借阅。")
                               : QStringLiteral("图书已下架，现有借阅记录不受影响。"));
}

void AdminCatalogService::deleteBook(int bookId)
{
    if (m_busy) {
        return;
    }
    if (bookId <= 0) {
        fail(QStringLiteral("图书编号无效，请刷新后重试。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareAdminDatabase(database)) {
        return;
    }
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启删除图书事务：%1").arg(database.lastError().text()));
        return;
    }

    QSqlQuery lockQuery(database);
    lockQuery.prepare(QStringLiteral(
        "SELECT title FROM books WHERE id = :book_id AND is_deleted = 0 FOR UPDATE"));
    lockQuery.bindValue(QStringLiteral(":book_id"), bookId);
    if (!lockQuery.exec() || !lockQuery.next()) {
        const QString message = lockQuery.lastError().isValid()
                                    ? QStringLiteral("读取图书信息失败：%1").arg(lockQuery.lastError().text())
                                    : QStringLiteral("该图书不存在或已经删除。");
        database.rollback();
        fail(message);
        return;
    }

    const QString title = lockQuery.value(QStringLiteral("title")).toString();
    bool countOk = false;
    const int unresolvedCount = unresolvedBorrowCount(database, bookId, &countOk);
    if (!countOk) {
        database.rollback();
        return;
    }
    if (unresolvedCount > 0) {
        database.rollback();
        fail(QStringLiteral("《%1》还有 %2 条未结束的借阅或申请记录，不能删除。")
                 .arg(title)
                 .arg(unresolvedCount));
        return;
    }

    QSqlQuery updateQuery(database);
    updateQuery.prepare(QStringLiteral(
        "UPDATE books SET is_deleted = 1, status = 'offline' "
        "WHERE id = :book_id AND is_deleted = 0"));
    updateQuery.bindValue(QStringLiteral(":book_id"), bookId);
    if (!updateQuery.exec() || updateQuery.numRowsAffected() != 1) {
        const QString message = updateQuery.lastError().isValid()
                                    ? QStringLiteral("删除图书失败：%1").arg(updateQuery.lastError().text())
                                    : QStringLiteral("图书信息已经发生变化，请刷新后重试。");
        database.rollback();
        fail(message);
        return;
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("删除图书保存失败：%1").arg(database.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    setBusy(false);
    emit bookDeleted(bookId,
                     QStringLiteral("《%1》已从当前馆藏中删除，历史借阅记录仍然保留。")
                         .arg(title));
}


void AdminCatalogService::setBooksStatus(const QVariantList &bookIds, const QString &status)
{
    if (m_busy) {
        return;
    }

    const QString normalizedStatus = status.trimmed().toLower();
    if (normalizedStatus != QStringLiteral("available")
        && normalizedStatus != QStringLiteral("offline")) {
        fail(QStringLiteral("批量图书状态参数无效。"));
        return;
    }

    QSet<int> uniqueIds;
    for (const QVariant &value : bookIds) {
        const int id = value.toInt();
        if (id > 0) {
            uniqueIds.insert(id);
        }
    }
    if (uniqueIds.isEmpty()) {
        fail(QStringLiteral("请至少选择一本图书。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareAdminDatabase(database)) {
        return;
    }
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启批量状态事务：%1").arg(database.lastError().text()));
        return;
    }

    QStringList placeholders;
    int placeholderIndex = 0;
    for (int id : std::as_const(uniqueIds)) {
        Q_UNUSED(id)
        placeholders << QStringLiteral(":book_%1").arg(placeholderIndex++);
    }

    QSqlQuery query(database);
    query.prepare(QStringLiteral(
        "UPDATE books SET status = :status "
        "WHERE is_deleted = 0 AND id IN (%1)")
                      .arg(placeholders.join(QLatin1Char(','))));
    query.bindValue(QStringLiteral(":status"), normalizedStatus);
    placeholderIndex = 0;
    for (int id : std::as_const(uniqueIds)) {
        query.bindValue(QStringLiteral(":book_%1").arg(placeholderIndex++), id);
    }

    if (!query.exec()) {
        const QString message = QStringLiteral("批量修改图书状态失败：%1")
                                    .arg(query.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    const int affectedCount = int(qMax<qint64>(0, query.numRowsAffected()));
    if (!database.commit()) {
        const QString message = QStringLiteral("批量状态保存失败：%1")
                                    .arg(database.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    setBusy(false);
    emit booksStatusUpdated(
        affectedCount,
        normalizedStatus,
        QStringLiteral("已将所选图书批量%1。共选择 %2 本，实际更新 %3 本。")
            .arg(normalizedStatus == QStringLiteral("available")
                     ? QStringLiteral("上架")
                     : QStringLiteral("下架"))
            .arg(uniqueIds.size())
            .arg(affectedCount));
}

void AdminCatalogService::importBooksCsv(const QString &fileUrl)
{
    if (m_busy) {
        return;
    }

    const QString filePath = normalizedLocalFilePath(fileUrl);
    QFile file(filePath);
    if (filePath.isEmpty() || !file.exists() || !file.open(QIODevice::ReadOnly)) {
        fail(QStringLiteral("无法读取 CSV 文件：%1")
                 .arg(file.errorString().isEmpty() ? filePath : file.errorString()));
        return;
    }
    if (file.size() > 10 * 1024 * 1024) {
        fail(QStringLiteral("CSV 文件不能超过 10 MB。"));
        return;
    }

    QString parseError;
    const QList<QStringList> rows = parseCsv(file.readAll(), parseError);
    if (!parseError.isEmpty()) {
        fail(parseError);
        return;
    }
    if (rows.size() < 2) {
        fail(QStringLiteral("CSV 中没有可导入的数据行。"));
        return;
    }

    QHash<QString, int> columnIndexes;
    const QStringList headers = rows.first();
    for (int column = 0; column < headers.size(); ++column) {
        const QString key = normalizedHeader(headers.at(column));
        if (!key.isEmpty() && !columnIndexes.contains(key)) {
            columnIndexes.insert(key, column);
        }
    }
    const QStringList requiredHeaders = {
        QStringLiteral("isbn"),
        QStringLiteral("title"),
        QStringLiteral("author"),
        QStringLiteral("totalCount")
    };
    for (const QString &required : requiredHeaders) {
        if (!columnIndexes.contains(required)) {
            fail(QStringLiteral("CSV 缺少必需列：%1。请先导出导入模板。")
                     .arg(required));
            return;
        }
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareAdminDatabase(database)) {
        return;
    }
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启 CSV 导入事务：%1").arg(database.lastError().text()));
        return;
    }

    QHash<QString, int> categoryCache;
    QSqlQuery categoryQuery(database);
    if (!categoryQuery.exec(QStringLiteral("SELECT id, name FROM categories"))) {
        const QString message = QStringLiteral("分类信息读取失败：%1")
                                    .arg(categoryQuery.lastError().text());
        database.rollback();
        fail(message);
        return;
    }
    while (categoryQuery.next()) {
        categoryCache.insert(categoryQuery.value(QStringLiteral("name"))
                                 .toString()
                                 .trimmed()
                                 .toLower(),
                             categoryQuery.value(QStringLiteral("id")).toInt());
    }

    QStringList copiedFiles;
    int createdCount = 0;
    int updatedCount = 0;
    int skippedCount = 0;

    auto rollbackWithError = [&](int lineNumber, const QString &message) {
        database.rollback();
        for (const QString &copiedFile : std::as_const(copiedFiles)) {
            QFile::remove(copiedFile);
        }
        fail(lineNumber > 0
                 ? QStringLiteral("CSV 第 %1 行：%2").arg(lineNumber).arg(message)
                 : message);
    };

    auto valueAt = [&](const QStringList &row, const QString &key) -> QString {
        const int column = columnIndexes.value(key, -1);
        return column >= 0 && column < row.size() ? row.at(column).trimmed() : QString();
    };

    for (int rowIndex = 1; rowIndex < rows.size(); ++rowIndex) {
        const QStringList &row = rows.at(rowIndex);
        bool completelyEmpty = true;
        for (const QString &field : row) {
            if (!field.trimmed().isEmpty()) {
                completelyEmpty = false;
                break;
            }
        }
        if (completelyEmpty) {
            ++skippedCount;
            continue;
        }

        const int lineNumber = rowIndex + 1;
        const QString isbn = valueAt(row, QStringLiteral("isbn"));
        const QString title = valueAt(row, QStringLiteral("title"));
        const QString author = valueAt(row, QStringLiteral("author"));
        const QString publisher = valueAt(row, QStringLiteral("publisher"));
        const QString publishDate = valueAt(row, QStringLiteral("publishDate"));
        const QString categoryName = valueAt(row, QStringLiteral("categoryName"));
        const QString description = valueAt(row, QStringLiteral("description"));
        const QString coverSource = valueAt(row, QStringLiteral("coverPath"));
        const QString location = valueAt(row, QStringLiteral("location"));
        QString status = valueAt(row, QStringLiteral("status")).toLower();
        bool totalOk = false;
        const int totalCount = valueAt(row, QStringLiteral("totalCount")).toInt(&totalOk);

        if (isbn.isEmpty() || title.isEmpty() || author.isEmpty()) {
            rollbackWithError(lineNumber, QStringLiteral("ISBN、书名和作者不能为空。"));
            return;
        }
        if (isbn.size() > 32 || title.size() > 160 || author.size() > 120
            || publisher.size() > 120 || location.size() > 80
            || description.size() > 5000 || categoryName.size() > 50) {
            rollbackWithError(lineNumber, QStringLiteral("字段长度超过数据库允许范围。"));
            return;
        }
        if (!publishDate.isEmpty()
            && !QDate::fromString(publishDate, QStringLiteral("yyyy-MM-dd")).isValid()) {
            rollbackWithError(lineNumber,
                              QStringLiteral("出版日期必须使用 yyyy-MM-dd 格式。"));
            return;
        }
        if (!totalOk || totalCount < 0 || totalCount > 9999) {
            rollbackWithError(lineNumber,
                              QStringLiteral("总库存必须是 0 到 9999 之间的整数。"));
            return;
        }
        if (status.isEmpty() || status == QStringLiteral("上架")
            || status == QStringLiteral("已上架")) {
            status = QStringLiteral("available");
        } else if (status == QStringLiteral("下架")
                   || status == QStringLiteral("已下架")) {
            status = QStringLiteral("offline");
        }
        if (status != QStringLiteral("available") && status != QStringLiteral("offline")) {
            rollbackWithError(lineNumber,
                              QStringLiteral("状态只能填写 available、offline、上架或下架。"));
            return;
        }

        QString categoryError;
        const int categoryId = ensureCategory(database,
                                              categoryName,
                                              categoryCache,
                                              categoryError);
        if (!categoryError.isEmpty()) {
            rollbackWithError(lineNumber, categoryError);
            return;
        }

        QString storedCoverPath;
        QString copiedFilePath;
        if (!prepareCoverPath(coverSource, storedCoverPath, copiedFilePath)) {
            database.rollback();
            for (const QString &copiedFile : std::as_const(copiedFiles)) {
                QFile::remove(copiedFile);
            }
            return;
        }
        if (!copiedFilePath.isEmpty()) {
            copiedFiles.append(copiedFilePath);
        }

        QSqlQuery existingQuery(database);
        existingQuery.prepare(QStringLiteral(
            "SELECT id FROM books WHERE isbn = :isbn FOR UPDATE"));
        existingQuery.bindValue(QStringLiteral(":isbn"), isbn);
        if (!existingQuery.exec()) {
            rollbackWithError(lineNumber,
                              QStringLiteral("ISBN 检查失败：%1")
                                  .arg(existingQuery.lastError().text()));
            return;
        }

        if (existingQuery.next()) {
            const int bookId = existingQuery.value(QStringLiteral("id")).toInt();
            bool checkedOk = false;
            const int checkedOut = checkedOutCount(database, bookId, &checkedOk);
            if (!checkedOk) {
                database.rollback();
                for (const QString &copiedFile : std::as_const(copiedFiles)) {
                    QFile::remove(copiedFile);
                }
                return;
            }
            if (totalCount < checkedOut) {
                rollbackWithError(
                    lineNumber,
                    QStringLiteral("总库存不能低于当前未归还数量 %1。")
                        .arg(checkedOut));
                return;
            }

            QSqlQuery updateQuery(database);
            updateQuery.prepare(QStringLiteral(
                "UPDATE books SET title = :title, author = :author, publisher = :publisher, "
                "publish_date = :publish_date, category_id = :category_id, "
                "description = :description, cover_path = :cover_path, location = :location, "
                "total_count = :total_count, available_count = :available_count, "
                "status = :status, is_deleted = 0 WHERE id = :book_id"));
            updateQuery.bindValue(QStringLiteral(":title"), title);
            updateQuery.bindValue(QStringLiteral(":author"), author);
            updateQuery.bindValue(QStringLiteral(":publisher"), publisher);
            updateQuery.bindValue(QStringLiteral(":publish_date"), nullableDate(publishDate));
            updateQuery.bindValue(QStringLiteral(":category_id"), nullableInteger(categoryId));
            updateQuery.bindValue(QStringLiteral(":description"), description);
            updateQuery.bindValue(QStringLiteral(":cover_path"), storedCoverPath);
            updateQuery.bindValue(QStringLiteral(":location"), location);
            updateQuery.bindValue(QStringLiteral(":total_count"), totalCount);
            updateQuery.bindValue(QStringLiteral(":available_count"), totalCount - checkedOut);
            updateQuery.bindValue(QStringLiteral(":status"), status);
            updateQuery.bindValue(QStringLiteral(":book_id"), bookId);
            if (!updateQuery.exec()) {
                rollbackWithError(lineNumber,
                                  friendlyDatabaseError(QStringLiteral("更新图书失败"),
                                                        updateQuery.lastError()));
                return;
            }
            ++updatedCount;
        } else {
            QSqlQuery insertQuery(database);
            insertQuery.prepare(QStringLiteral(
                "INSERT INTO books "
                "(isbn, title, author, publisher, publish_date, category_id, description, "
                "cover_path, location, total_count, available_count, borrow_count, status, is_deleted) "
                "VALUES (:isbn, :title, :author, :publisher, :publish_date, :category_id, "
                ":description, :cover_path, :location, :total_count, :total_count, 0, :status, 0)"));
            insertQuery.bindValue(QStringLiteral(":isbn"), isbn);
            insertQuery.bindValue(QStringLiteral(":title"), title);
            insertQuery.bindValue(QStringLiteral(":author"), author);
            insertQuery.bindValue(QStringLiteral(":publisher"), publisher);
            insertQuery.bindValue(QStringLiteral(":publish_date"), nullableDate(publishDate));
            insertQuery.bindValue(QStringLiteral(":category_id"), nullableInteger(categoryId));
            insertQuery.bindValue(QStringLiteral(":description"), description);
            insertQuery.bindValue(QStringLiteral(":cover_path"), storedCoverPath);
            insertQuery.bindValue(QStringLiteral(":location"), location);
            insertQuery.bindValue(QStringLiteral(":total_count"), totalCount);
            insertQuery.bindValue(QStringLiteral(":status"), status);
            if (!insertQuery.exec()) {
                rollbackWithError(lineNumber,
                                  friendlyDatabaseError(QStringLiteral("新增图书失败"),
                                                        insertQuery.lastError()));
                return;
            }
            ++createdCount;
        }
    }

    if (createdCount + updatedCount == 0) {
        database.rollback();
        for (const QString &copiedFile : std::as_const(copiedFiles)) {
            QFile::remove(copiedFile);
        }
        fail(QStringLiteral("CSV 中没有有效图书数据。"));
        return;
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("CSV 导入提交失败：%1")
                                    .arg(database.lastError().text());
        database.rollback();
        for (const QString &copiedFile : std::as_const(copiedFiles)) {
            QFile::remove(copiedFile);
        }
        fail(message);
        return;
    }

    setBusy(false);
    emit booksImported(
        createdCount,
        updatedCount,
        skippedCount,
        QStringLiteral("CSV 导入完成：新增 %1 本，更新 %2 本，跳过空行 %3 行。")
            .arg(createdCount)
            .arg(updatedCount)
            .arg(skippedCount));
}

void AdminCatalogService::exportBooksCsv(const QString &fileUrl, const QVariantList &books)
{
    if (m_busy) {
        return;
    }
    if (books.isEmpty()) {
        fail(QStringLiteral("当前筛选结果为空，无法导出。"));
        return;
    }

    QString filePath = normalizedLocalFilePath(fileUrl);
    if (filePath.isEmpty()) {
        fail(QStringLiteral("请选择有效的 CSV 保存路径。"));
        return;
    }
    if (!filePath.endsWith(QStringLiteral(".csv"), Qt::CaseInsensitive)) {
        filePath += QStringLiteral(".csv");
    }

    setBusy(true);
    setLastError(QString());

    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        fail(QStringLiteral("CSV 文件创建失败：%1").arg(file.errorString()));
        return;
    }

    QByteArray output("\xEF\xBB\xBF");
    output += QStringLiteral(
                  "ISBN,书名,作者,出版社,出版日期,分类,简介,封面路径,馆藏位置,总库存,可借库存,累计借阅,状态\r\n")
                  .toUtf8();
    for (const QVariant &item : books) {
        const QVariantMap book = item.toMap();
        const QStringList fields = {
            book.value(QStringLiteral("isbn")).toString(),
            book.value(QStringLiteral("title")).toString(),
            book.value(QStringLiteral("author")).toString(),
            book.value(QStringLiteral("publisher")).toString(),
            book.value(QStringLiteral("publishDate")).toString(),
            book.value(QStringLiteral("categoryName")).toString(),
            book.value(QStringLiteral("description")).toString(),
            book.value(QStringLiteral("coverPath")).toString(),
            book.value(QStringLiteral("location")).toString(),
            book.value(QStringLiteral("totalCount")).toString(),
            book.value(QStringLiteral("availableCount")).toString(),
            book.value(QStringLiteral("borrowCount")).toString(),
            book.value(QStringLiteral("bookStatus")).toString()
        };
        QStringList escaped;
        escaped.reserve(fields.size());
        for (const QString &field : fields) {
            escaped.append(csvEscape(field));
        }
        output += escaped.join(QLatin1Char(',')).toUtf8();
        output += "\r\n";
    }

    if (file.write(output) != output.size() || !file.commit()) {
        fail(QStringLiteral("CSV 导出失败：%1").arg(file.errorString()));
        return;
    }

    setBusy(false);
    emit booksExported(books.size(),
                       filePath,
                       QStringLiteral("已导出当前筛选结果，共 %1 本图书。")
                           .arg(books.size()));
}

void AdminCatalogService::exportBookImportTemplate(const QString &fileUrl)
{
    if (m_busy) {
        return;
    }

    QString filePath = normalizedLocalFilePath(fileUrl);
    if (filePath.isEmpty()) {
        fail(QStringLiteral("请选择有效的模板保存路径。"));
        return;
    }
    if (!filePath.endsWith(QStringLiteral(".csv"), Qt::CaseInsensitive)) {
        filePath += QStringLiteral(".csv");
    }

    setBusy(true);
    setLastError(QString());

    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        fail(QStringLiteral("导入模板创建失败：%1").arg(file.errorString()));
        return;
    }

    QByteArray output("\xEF\xBB\xBF");
    output += QStringLiteral(
                  "ISBN,书名,作者,出版社,出版日期,分类,简介,封面路径,馆藏位置,总库存,状态\r\n"
                  "9787300000999,Qt 示例图书,示例作者,示例出版社,2026-01-01,编程开发,"
                  "用于演示 CSV 导入，可删除本示例行后填写真实数据,,A区-09-09,3,available\r\n")
                  .toUtf8();

    if (file.write(output) != output.size() || !file.commit()) {
        fail(QStringLiteral("导入模板保存失败：%1").arg(file.errorString()));
        return;
    }

    setBusy(false);
    emit bookImportTemplateExported(filePath,
                                    QStringLiteral("图书 CSV 导入模板已保存。"));
}

void AdminCatalogService::createCategory(const QString &name, const QString &description)
{
    if (m_busy) {
        return;
    }

    const QString normalizedName = name.trimmed();
    const QString normalizedDescription = description.trimmed();
    if (normalizedName.isEmpty()) {
        fail(QStringLiteral("分类名称不能为空。"));
        return;
    }
    if (normalizedName.size() > 50) {
        fail(QStringLiteral("分类名称不能超过 50 个字符。"));
        return;
    }
    if (normalizedDescription.size() > 255) {
        fail(QStringLiteral("分类说明不能超过 255 个字符。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareAdminDatabase(database)) {
        return;
    }

    QSqlQuery query(database);
    query.prepare(QStringLiteral(
        "INSERT INTO categories (name, description) VALUES (:name, :description)"));
    query.bindValue(QStringLiteral(":name"), normalizedName);
    query.bindValue(QStringLiteral(":description"), normalizedDescription);

    if (!query.exec()) {
        fail(friendlyDatabaseError(QStringLiteral("新增分类失败"), query.lastError()));
        return;
    }

    const int categoryId = query.lastInsertId().toInt();
    setBusy(false);
    emit categoryCreated(categoryId,
                         QStringLiteral("分类“%1”已创建。").arg(normalizedName));
}

void AdminCatalogService::updateCategory(int categoryId,
                                         const QString &name,
                                         const QString &description)
{
    if (m_busy) {
        return;
    }

    const QString normalizedName = name.trimmed();
    const QString normalizedDescription = description.trimmed();
    if (categoryId <= 0) {
        fail(QStringLiteral("分类编号无效，请刷新后重试。"));
        return;
    }
    if (normalizedName.isEmpty()) {
        fail(QStringLiteral("分类名称不能为空。"));
        return;
    }
    if (normalizedName.size() > 50) {
        fail(QStringLiteral("分类名称不能超过 50 个字符。"));
        return;
    }
    if (normalizedDescription.size() > 255) {
        fail(QStringLiteral("分类说明不能超过 255 个字符。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareAdminDatabase(database)) {
        return;
    }

    QSqlQuery existsQuery(database);
    existsQuery.prepare(QStringLiteral(
        "SELECT id FROM categories WHERE id = :category_id"));
    existsQuery.bindValue(QStringLiteral(":category_id"), categoryId);
    if (!existsQuery.exec() || !existsQuery.next()) {
        const QString message = existsQuery.lastError().isValid()
                                    ? QStringLiteral("读取分类信息失败：%1")
                                          .arg(existsQuery.lastError().text())
                                    : QStringLiteral("该分类已经不存在。");
        fail(message);
        return;
    }

    QSqlQuery query(database);
    query.prepare(QStringLiteral(
        "UPDATE categories SET name = :name, description = :description WHERE id = :category_id"));
    query.bindValue(QStringLiteral(":name"), normalizedName);
    query.bindValue(QStringLiteral(":description"), normalizedDescription);
    query.bindValue(QStringLiteral(":category_id"), categoryId);

    if (!query.exec()) {
        const QString message = friendlyDatabaseError(QStringLiteral("修改分类失败"),
                                                       query.lastError());
        fail(message);
        return;
    }

    setBusy(false);
    emit categoryUpdated(categoryId, QStringLiteral("分类“%1”已更新。").arg(normalizedName));
}

void AdminCatalogService::deleteCategory(int categoryId)
{
    if (m_busy) {
        return;
    }
    if (categoryId <= 0) {
        fail(QStringLiteral("分类编号无效，请刷新后重试。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareAdminDatabase(database)) {
        return;
    }
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启删除分类事务：%1").arg(database.lastError().text()));
        return;
    }

    QSqlQuery lockQuery(database);
    lockQuery.prepare(QStringLiteral(
        "SELECT name FROM categories WHERE id = :category_id FOR UPDATE"));
    lockQuery.bindValue(QStringLiteral(":category_id"), categoryId);
    if (!lockQuery.exec() || !lockQuery.next()) {
        const QString message = lockQuery.lastError().isValid()
                                    ? QStringLiteral("读取分类信息失败：%1").arg(lockQuery.lastError().text())
                                    : QStringLiteral("该分类已经不存在。");
        database.rollback();
        fail(message);
        return;
    }

    const QString categoryName = lockQuery.value(QStringLiteral("name")).toString();
    QSqlQuery countQuery(database);
    countQuery.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM books WHERE category_id = :category_id AND is_deleted = 0"));
    countQuery.bindValue(QStringLiteral(":category_id"), categoryId);
    if (!countQuery.exec() || !countQuery.next()) {
        const QString message = QStringLiteral("分类图书数量检查失败：%1").arg(countQuery.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    const int bookCount = countQuery.value(0).toInt();
    if (bookCount > 0) {
        database.rollback();
        fail(QStringLiteral("分类“%1”仍包含 %2 本图书，必须先调整这些图书的分类。")
                 .arg(categoryName)
                 .arg(bookCount));
        return;
    }

    QSqlQuery deleteQuery(database);
    deleteQuery.prepare(QStringLiteral("DELETE FROM categories WHERE id = :category_id"));
    deleteQuery.bindValue(QStringLiteral(":category_id"), categoryId);
    if (!deleteQuery.exec() || deleteQuery.numRowsAffected() != 1) {
        const QString message = deleteQuery.lastError().isValid()
                                    ? QStringLiteral("删除分类失败：%1").arg(deleteQuery.lastError().text())
                                    : QStringLiteral("分类信息已经发生变化，请刷新后重试。");
        database.rollback();
        fail(message);
        return;
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("删除分类保存失败：%1").arg(database.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    setBusy(false);
    emit categoryDeleted(categoryId, QStringLiteral("空分类“%1”已删除。").arg(categoryName));
}

bool AdminCatalogService::prepareAdminDatabase(QSqlDatabase &database)
{
    SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn() || !session->admin()) {
        fail(QStringLiteral("当前账号没有管理员馆藏维护权限。"));
        return false;
    }

    DatabaseManager *databaseManager = DatabaseManager::instance();
    if (!databaseManager || !databaseManager->connectToDatabase()) {
        const QString message = databaseManager
                                    ? QStringLiteral("数据库连接失败：%1").arg(databaseManager->lastError())
                                    : QStringLiteral("数据库服务尚未初始化。");
        fail(message);
        return false;
    }

    database = databaseManager->database();
    return true;
}

bool AdminCatalogService::validateBookData(const QVariantMap &input, QVariantMap &normalized)
{
    const QString isbn = input.value(QStringLiteral("isbn")).toString().trimmed();
    const QString title = input.value(QStringLiteral("title")).toString().trimmed();
    const QString author = input.value(QStringLiteral("author")).toString().trimmed();
    const QString publisher = input.value(QStringLiteral("publisher")).toString().trimmed();
    const QString publishDate = input.value(QStringLiteral("publishDate")).toString().trimmed();
    const int categoryId = input.value(QStringLiteral("categoryId")).toInt();
    const QString description = input.value(QStringLiteral("description")).toString().trimmed();
    const QString coverPath = input.value(QStringLiteral("coverPath")).toString().trimmed();
    const QString location = input.value(QStringLiteral("location")).toString().trimmed();
    bool totalOk = false;
    const int totalCount = input.value(QStringLiteral("totalCount")).toString().toInt(&totalOk);
    const QString status = input.value(QStringLiteral("status")).toString().trimmed().toLower();

    if (isbn.isEmpty() || title.isEmpty() || author.isEmpty()) {
        fail(QStringLiteral("ISBN、书名和作者为必填项。"));
        return false;
    }
    if (isbn.size() > 32 || title.size() > 160 || author.size() > 120) {
        fail(QStringLiteral("ISBN、书名或作者长度超过数据库限制。"));
        return false;
    }
    if (publisher.size() > 120 || location.size() > 80 || description.size() > 5000) {
        fail(QStringLiteral("出版社、馆藏位置或简介长度超过允许范围。"));
        return false;
    }
    if (!publishDate.isEmpty()
        && !QDate::fromString(publishDate, QStringLiteral("yyyy-MM-dd")).isValid()) {
        fail(QStringLiteral("出版日期必须使用 yyyy-MM-dd 格式。"));
        return false;
    }
    if (!totalOk || totalCount < 0 || totalCount > 9999) {
        fail(QStringLiteral("总库存必须是 0 到 9999 之间的整数。"));
        return false;
    }
    if (status != QStringLiteral("available") && status != QStringLiteral("offline")) {
        fail(QStringLiteral("图书状态只能是上架或下架。"));
        return false;
    }

    normalized = {
        {QStringLiteral("isbn"), isbn},
        {QStringLiteral("title"), title},
        {QStringLiteral("author"), author},
        {QStringLiteral("publisher"), publisher},
        {QStringLiteral("publishDate"), publishDate},
        {QStringLiteral("categoryId"), qMax(0, categoryId)},
        {QStringLiteral("description"), description},
        {QStringLiteral("coverPath"), coverPath},
        {QStringLiteral("location"), location},
        {QStringLiteral("totalCount"), totalCount},
        {QStringLiteral("status"), status}
    };
    return true;
}

bool AdminCatalogService::prepareCoverPath(const QString &source,
                                           QString &storedPath,
                                           QString &copiedFilePath)
{
    copiedFilePath.clear();
    QString normalizedSource = normalizeResourcePath(source.trimmed());
    if (normalizedSource.isEmpty()) {
        storedPath = QStringLiteral("qrc:/Resource/Images/default_book_cover.png");
        return true;
    }
    if (normalizedSource.startsWith(QStringLiteral("qrc:/"))) {
        storedPath = normalizedSource;
        return true;
    }

    QString localPath;
    const QUrl sourceUrl(normalizedSource);
    if (sourceUrl.isLocalFile()) {
        localPath = sourceUrl.toLocalFile();
    } else if (QFileInfo::exists(normalizedSource)) {
        localPath = normalizedSource;
    }

    QFileInfo sourceInfo(localPath);
    if (localPath.isEmpty() || !sourceInfo.exists() || !sourceInfo.isFile()) {
        fail(QStringLiteral("所选封面文件不存在或无法读取。"));
        return false;
    }

    const QString suffix = sourceInfo.suffix().toLower();
    const QSet<QString> allowedSuffixes = {
        QStringLiteral("jpg"),
        QStringLiteral("jpeg"),
        QStringLiteral("png"),
        QStringLiteral("webp"),
        QStringLiteral("bmp")
    };
    if (!allowedSuffixes.contains(suffix)) {
        fail(QStringLiteral("封面仅支持 JPG、PNG、WEBP 或 BMP 图片。"));
        return false;
    }

    const QString coverDirectoryPath =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/Covers");
    QDir coverDirectory;
    if (!coverDirectory.mkpath(coverDirectoryPath)) {
        fail(QStringLiteral("无法创建本地图书封面目录。"));
        return false;
    }

    const QString canonicalSource = sourceInfo.canonicalFilePath();
    const QDir storedCoverDirectory(coverDirectoryPath);
    const QString relativeSource = storedCoverDirectory.relativeFilePath(canonicalSource);
    if (relativeSource != QStringLiteral("..")
        && !relativeSource.startsWith(QStringLiteral("../"))
        && !relativeSource.startsWith(QStringLiteral("..\\"))
        && !QDir::isAbsolutePath(relativeSource)) {
        storedPath = QUrl::fromLocalFile(canonicalSource).toString();
        return true;
    }

    const QString fileName = QStringLiteral("book_%1_%2.%3")
                                 .arg(QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMddHHmmsszzz")))
                                 .arg(QUuid::createUuid().toString(QUuid::Id128).left(10))
                                 .arg(suffix);
    const QString destinationPath = QDir(coverDirectoryPath).filePath(fileName);
    if (!QFile::copy(canonicalSource, destinationPath)) {
        fail(QStringLiteral("复制图书封面失败，请检查图片权限。"));
        return false;
    }

    copiedFilePath = destinationPath;
    storedPath = QUrl::fromLocalFile(destinationPath).toString();
    return true;
}

int AdminCatalogService::checkedOutCount(QSqlDatabase &database, int bookId, bool *ok)
{
    QSqlQuery query(database);
    query.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM borrow_records "
        "WHERE book_id = :book_id AND status IN ('borrowed', 'return_pending', 'renew_pending')"));
    query.bindValue(QStringLiteral(":book_id"), bookId);
    if (!query.exec() || !query.next()) {
        if (ok) {
            *ok = false;
        }
        fail(QStringLiteral("未归还库存检查失败：%1").arg(query.lastError().text()));
        return 0;
    }
    if (ok) {
        *ok = true;
    }
    return query.value(0).toInt();
}

int AdminCatalogService::unresolvedBorrowCount(QSqlDatabase &database, int bookId, bool *ok)
{
    QSqlQuery query(database);
    query.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM borrow_records "
        "WHERE book_id = :book_id "
        "AND status IN ('pending', 'borrowed', 'return_pending', 'renew_pending')"));
    query.bindValue(QStringLiteral(":book_id"), bookId);
    if (!query.exec() || !query.next()) {
        if (ok) {
            *ok = false;
        }
        fail(QStringLiteral("借阅状态检查失败：%1").arg(query.lastError().text()));
        return 0;
    }
    if (ok) {
        *ok = true;
    }
    return query.value(0).toInt();
}


int AdminCatalogService::ensureCategory(QSqlDatabase &database,
                                        const QString &categoryName,
                                        QHash<QString, int> &categoryCache,
                                        QString &errorMessage)
{
    const QString normalizedName = categoryName.trimmed();
    if (normalizedName.isEmpty()) {
        errorMessage.clear();
        return 0;
    }

    const QString cacheKey = normalizedName.toLower();
    if (categoryCache.contains(cacheKey)) {
        errorMessage.clear();
        return categoryCache.value(cacheKey);
    }

    QSqlQuery query(database);
    query.prepare(QStringLiteral("SELECT id FROM categories WHERE name = :name LIMIT 1"));
    query.bindValue(QStringLiteral(":name"), normalizedName);
    if (!query.exec()) {
        errorMessage = QStringLiteral("分类检查失败：%1").arg(query.lastError().text());
        return 0;
    }
    if (query.next()) {
        const int categoryId = query.value(0).toInt();
        categoryCache.insert(cacheKey, categoryId);
        errorMessage.clear();
        return categoryId;
    }

    QSqlQuery insertQuery(database);
    insertQuery.prepare(QStringLiteral(
        "INSERT INTO categories (name, description) VALUES (:name, :description)"));
    insertQuery.bindValue(QStringLiteral(":name"), normalizedName);
    insertQuery.bindValue(QStringLiteral(":description"),
                          QStringLiteral("由图书 CSV 导入自动创建"));
    if (!insertQuery.exec()) {
        errorMessage = friendlyDatabaseError(QStringLiteral("自动创建分类失败"),
                                             insertQuery.lastError());
        return 0;
    }

    const int categoryId = insertQuery.lastInsertId().toInt();
    categoryCache.insert(cacheKey, categoryId);
    errorMessage.clear();
    return categoryId;
}

QList<QStringList> AdminCatalogService::parseCsv(const QByteArray &content,
                                                 QString &errorMessage)
{
    QString text = QString::fromUtf8(content);
    if (!text.isEmpty() && text.front() == QChar(0xFEFF)) {
        text.remove(0, 1);
    }

    QList<QStringList> rows;
    QStringList currentRow;
    QString currentField;
    bool inQuotes = false;

    for (qsizetype index = 0; index < text.size(); ++index) {
        const QChar character = text.at(index);
        if (inQuotes) {
            if (character == QLatin1Char('"')) {
                if (index + 1 < text.size() && text.at(index + 1) == QLatin1Char('"')) {
                    currentField += QLatin1Char('"');
                    ++index;
                } else {
                    inQuotes = false;
                }
            } else {
                currentField += character;
            }
            continue;
        }

        if (character == QLatin1Char('"')) {
            if (!currentField.isEmpty()) {
                errorMessage = QStringLiteral("CSV 引号格式错误，请使用导出的模板编辑。");
                return {};
            }
            inQuotes = true;
        } else if (character == QLatin1Char(',')) {
            currentRow.append(currentField);
            currentField.clear();
        } else if (character == QLatin1Char('\n')) {
            currentRow.append(currentField);
            currentField.clear();
            rows.append(currentRow);
            currentRow.clear();
        } else if (character != QLatin1Char('\r')) {
            currentField += character;
        }
    }

    if (inQuotes) {
        errorMessage = QStringLiteral("CSV 存在未闭合的引号。");
        return {};
    }
    if (!currentField.isEmpty() || !currentRow.isEmpty()) {
        currentRow.append(currentField);
        rows.append(currentRow);
    }

    errorMessage.clear();
    return rows;
}

QString AdminCatalogService::csvEscape(const QString &value)
{
    QString escaped = value;
    escaped.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    if (escaped.contains(QLatin1Char(','))
        || escaped.contains(QLatin1Char('"'))
        || escaped.contains(QLatin1Char('\n'))
        || escaped.contains(QLatin1Char('\r'))) {
        return QStringLiteral("\"") + escaped + QStringLiteral("\"");
    }
    return escaped;
}

QString AdminCatalogService::normalizedLocalFilePath(const QString &fileUrl)
{
    const QString trimmed = fileUrl.trimmed();
    if (trimmed.isEmpty()) {
        return {};
    }
    const QUrl url(trimmed);
    const QString path = url.isLocalFile() ? url.toLocalFile() : trimmed;
    return path.trimmed().isEmpty() ? QString() : QDir::cleanPath(path);
}

QString AdminCatalogService::normalizedHeader(const QString &header)
{
    QString compact = header.trimmed().toLower();
    compact.remove(QRegularExpression(QStringLiteral("[\\s_\\-]")));

    if (compact == QStringLiteral("isbn") || compact == QStringLiteral("书号"))
        return QStringLiteral("isbn");
    if (compact == QStringLiteral("title") || compact == QStringLiteral("书名"))
        return QStringLiteral("title");
    if (compact == QStringLiteral("author") || compact == QStringLiteral("作者"))
        return QStringLiteral("author");
    if (compact == QStringLiteral("publisher") || compact == QStringLiteral("出版社"))
        return QStringLiteral("publisher");
    if (compact == QStringLiteral("publishdate") || compact == QStringLiteral("出版日期"))
        return QStringLiteral("publishDate");
    if (compact == QStringLiteral("category") || compact == QStringLiteral("categoryname")
        || compact == QStringLiteral("分类"))
        return QStringLiteral("categoryName");
    if (compact == QStringLiteral("description") || compact == QStringLiteral("简介")
        || compact == QStringLiteral("内容简介"))
        return QStringLiteral("description");
    if (compact == QStringLiteral("coverpath") || compact == QStringLiteral("封面路径"))
        return QStringLiteral("coverPath");
    if (compact == QStringLiteral("location") || compact == QStringLiteral("馆藏位置"))
        return QStringLiteral("location");
    if (compact == QStringLiteral("totalcount") || compact == QStringLiteral("总库存")
        || compact == QStringLiteral("馆藏总量"))
        return QStringLiteral("totalCount");
    if (compact == QStringLiteral("availablecount") || compact == QStringLiteral("可借库存"))
        return QStringLiteral("availableCount");
    if (compact == QStringLiteral("borrowcount") || compact == QStringLiteral("累计借阅"))
        return QStringLiteral("borrowCount");
    if (compact == QStringLiteral("status") || compact == QStringLiteral("状态"))
        return QStringLiteral("status");
    return QString();
}

QVariant AdminCatalogService::nullableInteger(int value)
{
    return value > 0 ? QVariant(value) : QVariant(QMetaType::fromType<int>());
}

QVariant AdminCatalogService::nullableDate(const QString &isoDate)
{
    if (isoDate.isEmpty()) {
        return QVariant(QMetaType::fromType<QDate>());
    }
    return QDate::fromString(isoDate, QStringLiteral("yyyy-MM-dd"));
}

QString AdminCatalogService::friendlyDatabaseError(const QString &prefix, const QSqlError &error)
{
    if (error.nativeErrorCode() == QStringLiteral("1062")) {
        return prefix + QStringLiteral("：存在重复的唯一字段，请检查 ISBN 或分类名称。");
    }
    return QStringLiteral("%1：%2").arg(prefix, error.text());
}

QString AdminCatalogService::normalizeResourcePath(const QString &path)
{
    QString normalized = path;
    normalized.replace(QStringLiteral("qrc:/Resources/"), QStringLiteral("qrc:/Resource/"));
    return normalized;
}

void AdminCatalogService::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void AdminCatalogService::setLastError(const QString &message)
{
    if (m_lastError == message) {
        return;
    }
    m_lastError = message;
    emit lastErrorChanged();
}

void AdminCatalogService::fail(const QString &message)
{
    setLastError(message);
    setBusy(false);
    emit operationFailed(message);
}
