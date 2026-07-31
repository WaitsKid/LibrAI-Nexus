#include "LibraryService.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QDate>
#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariantMap>

LibraryService::LibraryService(QObject *parent)
    : QObject(parent)
{
}

bool LibraryService::busy() const
{
    return m_busy;
}

QString LibraryService::lastError() const
{
    return m_lastError;
}

QVariantList LibraryService::favoriteBooks() const
{
    return m_favoriteBooks;
}

QVariantList LibraryService::recentBooks() const
{
    return m_recentBooks;
}

int LibraryService::favoriteCount() const
{
    return m_favoriteBooks.size();
}

int LibraryService::recentCount() const
{
    return m_recentBooks.size();
}

void LibraryService::refresh()
{
    if (m_busy) {
        return;
    }
    if (!ensureReaderSession()) {
        return;
    }

    setBusy(true);
    setLastError(QString());

    DatabaseManager *manager = DatabaseManager::instance();
    if (!manager || !manager->connectToDatabase()) {
        fail(manager ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                     : QStringLiteral("数据库服务尚未初始化。"));
        return;
    }

    if (!loadLibrary()) {
        return;
    }

    setBusy(false);
    emit libraryChanged();
}

void LibraryService::toggleFavorite(int bookId)
{
    if (m_busy || bookId <= 0) {
        return;
    }
    if (!ensureReaderSession()) {
        return;
    }

    setBusy(true);
    setLastError(QString());

    DatabaseManager *manager = DatabaseManager::instance();
    if (!manager || !manager->connectToDatabase()) {
        fail(manager ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                     : QStringLiteral("数据库服务尚未初始化。"));
        return;
    }

    SessionManager *session = SessionManager::instance();
    QSqlQuery existsQuery(manager->database());
    existsQuery.prepare(QStringLiteral(
        "SELECT 1 FROM book_favorites WHERE user_id = :user_id AND book_id = :book_id LIMIT 1"));
    existsQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    existsQuery.bindValue(QStringLiteral(":book_id"), bookId);
    if (!existsQuery.exec()) {
        fail(QStringLiteral("收藏状态读取失败：%1。请检查个人书架数据库迁移。")
                 .arg(existsQuery.lastError().text()));
        return;
    }

    const bool wasFavorite = existsQuery.next();
    QSqlQuery changeQuery(manager->database());
    if (wasFavorite) {
        changeQuery.prepare(QStringLiteral(
            "DELETE FROM book_favorites WHERE user_id = :user_id AND book_id = :book_id"));
    } else {
        changeQuery.prepare(QStringLiteral(
            "INSERT INTO book_favorites (user_id, book_id) VALUES (:user_id, :book_id)"));
    }
    changeQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    changeQuery.bindValue(QStringLiteral(":book_id"), bookId);
    if (!changeQuery.exec()) {
        fail(QStringLiteral("收藏操作失败：%1").arg(changeQuery.lastError().text()));
        return;
    }

    if (!loadLibrary()) {
        return;
    }

    setBusy(false);
    emit libraryChanged();
    emit favoriteStateChanged(bookId, !wasFavorite);
    emit actionSucceeded(wasFavorite ? QStringLiteral("已取消收藏。")
                                    : QStringLiteral("已加入我的书架。"));
}

void LibraryService::recordView(int bookId)
{
    if (m_busy || bookId <= 0) {
        return;
    }
    if (!ensureReaderSession()) {
        return;
    }

    DatabaseManager *manager = DatabaseManager::instance();
    if (!manager || !manager->connectToDatabase()) {
        fail(manager ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                     : QStringLiteral("数据库服务尚未初始化。"));
        return;
    }

    SessionManager *session = SessionManager::instance();
    QSqlQuery query(manager->database());
    query.prepare(QStringLiteral(
        "INSERT INTO book_view_history (user_id, book_id, view_count, last_viewed_at) "
        "VALUES (:user_id, :book_id, 1, CURRENT_TIMESTAMP) "
        "ON DUPLICATE KEY UPDATE view_count = view_count + 1, last_viewed_at = CURRENT_TIMESTAMP"));
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    query.bindValue(QStringLiteral(":book_id"), bookId);
    if (!query.exec()) {
        fail(QStringLiteral("浏览记录保存失败：%1。请检查个人书架数据库迁移。")
                 .arg(query.lastError().text()));
        return;
    }

    if (loadLibrary()) {
        emit libraryChanged();
    }
}

void LibraryService::removeRecent(int bookId)
{
    if (m_busy || bookId <= 0) {
        return;
    }
    if (!ensureReaderSession()) {
        return;
    }

    setBusy(true);
    setLastError(QString());

    DatabaseManager *manager = DatabaseManager::instance();
    if (!manager || !manager->connectToDatabase()) {
        fail(manager ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                     : QStringLiteral("数据库服务尚未初始化。"));
        return;
    }

    SessionManager *session = SessionManager::instance();
    QSqlQuery query(manager->database());
    query.prepare(QStringLiteral(
        "DELETE FROM book_view_history WHERE user_id = :user_id AND book_id = :book_id"));
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    query.bindValue(QStringLiteral(":book_id"), bookId);
    if (!query.exec()) {
        fail(QStringLiteral("浏览记录删除失败：%1").arg(query.lastError().text()));
        return;
    }

    if (!loadLibrary()) {
        return;
    }

    setBusy(false);
    emit libraryChanged();
    emit actionSucceeded(QStringLiteral("已移除该条浏览记录。"));
}

void LibraryService::clearRecent()
{
    if (m_busy) {
        return;
    }
    if (!ensureReaderSession()) {
        return;
    }

    setBusy(true);
    setLastError(QString());

    DatabaseManager *manager = DatabaseManager::instance();
    if (!manager || !manager->connectToDatabase()) {
        fail(manager ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                     : QStringLiteral("数据库服务尚未初始化。"));
        return;
    }

    SessionManager *session = SessionManager::instance();
    QSqlQuery query(manager->database());
    query.prepare(QStringLiteral("DELETE FROM book_view_history WHERE user_id = :user_id"));
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!query.exec()) {
        fail(QStringLiteral("浏览记录清空失败：%1").arg(query.lastError().text()));
        return;
    }

    if (!loadLibrary()) {
        return;
    }

    setBusy(false);
    emit libraryChanged();
    emit actionSucceeded(QStringLiteral("最近浏览已清空。"));
}

bool LibraryService::ensureReaderSession()
{
    SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn()) {
        fail(QStringLiteral("请先登录后再使用我的书架。"));
        return false;
    }
    if (session->admin()) {
        fail(QStringLiteral("管理员账号不提供个人书架。"));
        return false;
    }
    return true;
}

bool LibraryService::loadLibrary()
{
    DatabaseManager *manager = DatabaseManager::instance();
    SessionManager *session = SessionManager::instance();
    if (!manager || !session) {
        fail(QStringLiteral("书架服务尚未初始化。"));
        return false;
    }

    const QString baseFields = QStringLiteral(
        "b.id, b.isbn, b.title, b.author, b.publisher, b.publish_date, "
        "b.category_id, COALESCE(c.name, '未分类') AS category_name, "
        "b.description, b.cover_path, b.location, b.total_count, b.available_count, "
        "b.borrow_count, b.status, "
        "COALESCE((SELECT br.status FROM borrow_records br "
        "          WHERE br.user_id = :active_user_id AND br.book_id = b.id "
        "            AND br.status IN ('pending', 'borrowed', 'return_pending', 'renew_pending') "
        "          ORDER BY br.id DESC LIMIT 1), '') AS active_borrow_status, "
        "COALESCE((SELECT r.status FROM book_reservations r "
        "          WHERE r.user_id = :reservation_user_id AND r.book_id = b.id "
        "            AND (r.status = 'waiting' OR (r.status = 'notified' "
        "                 AND (r.expires_at IS NULL OR r.expires_at >= NOW()))) "
        "          ORDER BY r.id DESC LIMIT 1), '') AS active_reservation_status, "
        "EXISTS(SELECT 1 FROM book_favorites bf2 "
        "       WHERE bf2.user_id = :favorite_user_id AND bf2.book_id = b.id) AS is_favorite ");

    QSqlQuery favoriteQuery(manager->database());
    favoriteQuery.prepare(QStringLiteral(
        "SELECT %1, bf.created_at AS list_time, 0 AS view_count "
        "FROM book_favorites bf "
        "JOIN books b ON b.id = bf.book_id "
        "LEFT JOIN categories c ON c.id = b.category_id "
        "WHERE bf.user_id = :owner_user_id AND b.is_deleted = 0 "
        "ORDER BY bf.created_at DESC, b.id DESC").arg(baseFields));
    favoriteQuery.bindValue(QStringLiteral(":active_user_id"), session->userId());
    favoriteQuery.bindValue(QStringLiteral(":favorite_user_id"), session->userId());
    favoriteQuery.bindValue(QStringLiteral(":reservation_user_id"), session->userId());
    favoriteQuery.bindValue(QStringLiteral(":owner_user_id"), session->userId());
    if (!favoriteQuery.exec()) {
        fail(QStringLiteral("收藏列表读取失败：%1。请检查个人书架数据库迁移。")
                 .arg(favoriteQuery.lastError().text()));
        return false;
    }

    QVariantList favorites;
    while (favoriteQuery.next()) {
        favorites.append(bookMapFromQuery(favoriteQuery));
    }

    QSqlQuery recentQuery(manager->database());
    recentQuery.prepare(QStringLiteral(
        "SELECT %1, vh.last_viewed_at AS list_time, vh.view_count "
        "FROM book_view_history vh "
        "JOIN books b ON b.id = vh.book_id "
        "LEFT JOIN categories c ON c.id = b.category_id "
        "WHERE vh.user_id = :owner_user_id AND b.is_deleted = 0 "
        "ORDER BY vh.last_viewed_at DESC, b.id DESC LIMIT 30").arg(baseFields));
    recentQuery.bindValue(QStringLiteral(":active_user_id"), session->userId());
    recentQuery.bindValue(QStringLiteral(":favorite_user_id"), session->userId());
    recentQuery.bindValue(QStringLiteral(":reservation_user_id"), session->userId());
    recentQuery.bindValue(QStringLiteral(":owner_user_id"), session->userId());
    if (!recentQuery.exec()) {
        fail(QStringLiteral("最近浏览读取失败：%1。请检查个人书架数据库迁移。")
                 .arg(recentQuery.lastError().text()));
        return false;
    }

    QVariantList recent;
    while (recentQuery.next()) {
        recent.append(bookMapFromQuery(recentQuery));
    }

    m_favoriteBooks = favorites;
    m_recentBooks = recent;
    return true;
}

QVariantMap LibraryService::bookMapFromQuery(const QSqlQuery &query) const
{
    QString coverPath = query.value(QStringLiteral("cover_path")).toString().trimmed();
    if (coverPath.isEmpty()) {
        coverPath = QStringLiteral("qrc:/Resource/Images/default_book_cover.png");
    }
    coverPath.replace(QStringLiteral("qrc:/Resources/"), QStringLiteral("qrc:/Resource/"));

    const QString activeStatus = query.value(QStringLiteral("active_borrow_status")).toString();
    const QString reservationStatus = query.value(QStringLiteral("active_reservation_status")).toString();
    const QString status = query.value(QStringLiteral("status")).toString();
    const int availableCount = query.value(QStringLiteral("available_count")).toInt();
    const QDateTime listTime = query.value(QStringLiteral("list_time")).toDateTime();

    return {
        {QStringLiteral("bookId"), query.value(QStringLiteral("id"))},
        {QStringLiteral("isbn"), query.value(QStringLiteral("isbn"))},
        {QStringLiteral("title"), query.value(QStringLiteral("title"))},
        {QStringLiteral("author"), query.value(QStringLiteral("author"))},
        {QStringLiteral("publisher"), query.value(QStringLiteral("publisher"))},
        {QStringLiteral("publishDate"), query.value(QStringLiteral("publish_date")).toDate().toString(QStringLiteral("yyyy-MM-dd"))},
        {QStringLiteral("categoryId"), query.value(QStringLiteral("category_id"))},
        {QStringLiteral("categoryName"), query.value(QStringLiteral("category_name"))},
        {QStringLiteral("description"), query.value(QStringLiteral("description"))},
        {QStringLiteral("coverPath"), coverPath},
        {QStringLiteral("location"), query.value(QStringLiteral("location"))},
        {QStringLiteral("totalCount"), query.value(QStringLiteral("total_count"))},
        {QStringLiteral("availableCount"), availableCount},
        {QStringLiteral("borrowCount"), query.value(QStringLiteral("borrow_count"))},
        {QStringLiteral("bookStatus"), status},
        {QStringLiteral("activeBorrowStatus"), activeStatus},
        {QStringLiteral("activeReservationStatus"), reservationStatus},
        {QStringLiteral("canBorrow"), status == QStringLiteral("available")
                                         && availableCount > 0
                                         && activeStatus.isEmpty()
                                         && reservationStatus.isEmpty()},
        {QStringLiteral("canReserve"), status == QStringLiteral("available")
                                          && availableCount <= 0
                                          && activeStatus.isEmpty()
                                          && reservationStatus.isEmpty()},
        {QStringLiteral("isFavorite"), query.value(QStringLiteral("is_favorite")).toBool()},
        {QStringLiteral("viewCount"), query.value(QStringLiteral("view_count")).toInt()},
        {QStringLiteral("listTime"), listTime.toString(QStringLiteral("yyyy-MM-dd HH:mm"))}
    };
}

void LibraryService::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void LibraryService::setLastError(const QString &message)
{
    if (m_lastError == message) {
        return;
    }
    m_lastError = message;
    emit lastErrorChanged();
}

void LibraryService::fail(const QString &message)
{
    setLastError(message);
    setBusy(false);
    emit actionFailed(message);
}
