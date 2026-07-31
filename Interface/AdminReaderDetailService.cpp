#include "AdminReaderDetailService.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QDate>
#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>

AdminReaderDetailService::AdminReaderDetailService(QObject *parent)
    : QObject(parent)
{
}

bool AdminReaderDetailService::busy() const
{
    return m_busy;
}

QString AdminReaderDetailService::lastError() const
{
    return m_lastError;
}

QVariantMap AdminReaderDetailService::reader() const
{
    return m_reader;
}

QVariantList AdminReaderDetailService::borrowHistory() const
{
    return m_borrowHistory;
}

QVariantList AdminReaderDetailService::communityPosts() const
{
    return m_communityPosts;
}

void AdminReaderDetailService::loadReader(int userId)
{
    if (m_busy) {
        return;
    }
    if (userId <= 0) {
        fail(QStringLiteral("读者编号无效，请刷新后重试。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    if (!prepareDatabase()) {
        return;
    }

    QVariantMap readerData;
    QVariantList borrowRows;
    QVariantList postRows;
    if (!loadReaderProfile(userId, readerData)
        || !loadBorrowHistory(userId, borrowRows)
        || !loadCommunityPosts(userId, postRows)) {
        return;
    }

    m_reader = readerData;
    m_borrowHistory = borrowRows;
    m_communityPosts = postRows;
    setBusy(false);
    emit detailChanged();
    emit detailLoaded(userId);
}

void AdminReaderDetailService::clear()
{
    if (m_reader.isEmpty() && m_borrowHistory.isEmpty() && m_communityPosts.isEmpty()) {
        return;
    }
    m_reader.clear();
    m_borrowHistory.clear();
    m_communityPosts.clear();
    setLastError(QString());
    emit detailChanged();
}

bool AdminReaderDetailService::prepareDatabase()
{
    const SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn() || !session->admin()) {
        fail(QStringLiteral("当前账号没有查看读者详情的权限。"));
        return false;
    }

    DatabaseManager *manager = DatabaseManager::instance();
    if (!manager || !manager->connectToDatabase()) {
        fail(manager ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                     : QStringLiteral("数据库服务尚未初始化。"));
        return false;
    }
    return true;
}

bool AdminReaderDetailService::loadReaderProfile(int userId, QVariantMap &readerData)
{
    QSqlQuery query(DatabaseManager::instance()->database());
    query.prepare(QStringLiteral(
        "SELECT u.id, u.account, u.name, u.class_name, u.email, u.phone, u.avatar, "
        "u.status, u.credit_score, u.created_at, u.last_login_at, u.blacklist_reason, "
        "COALESCE(bs.total_borrow_count, 0) AS total_borrow_count, "
        "COALESCE(bs.current_borrow_count, 0) AS current_borrow_count, "
        "COALESCE(bs.overdue_count, 0) AS overdue_count, "
        "COALESCE(ps.post_count, 0) AS post_count "
        "FROM users u "
        "LEFT JOIN ("
        "  SELECT user_id, COUNT(*) AS total_borrow_count, "
        "  SUM(status IN ('borrowed','return_pending','renew_pending')) AS current_borrow_count, "
        "  SUM(status IN ('borrowed','return_pending','renew_pending') "
        "      AND due_time IS NOT NULL AND due_time < NOW()) AS overdue_count "
        "  FROM borrow_records GROUP BY user_id"
        ") bs ON bs.user_id = u.id "
        "LEFT JOIN ("
        "  SELECT user_id, COUNT(*) AS post_count FROM community_posts GROUP BY user_id"
        ") ps ON ps.user_id = u.id "
        "WHERE u.id = :user_id AND u.role = 'reader' LIMIT 1"));
    query.bindValue(QStringLiteral(":user_id"), userId);
    if (!query.exec()) {
        fail(QStringLiteral("读者资料加载失败：%1").arg(query.lastError().text()));
        return false;
    }
    if (!query.next()) {
        fail(QStringLiteral("该读者不存在或已经不再是普通读者。"));
        return false;
    }

    readerData = {
        {QStringLiteral("userId"), query.value(QStringLiteral("id"))},
        {QStringLiteral("account"), query.value(QStringLiteral("account"))},
        {QStringLiteral("name"), query.value(QStringLiteral("name"))},
        {QStringLiteral("className"), query.value(QStringLiteral("class_name"))},
        {QStringLiteral("email"), query.value(QStringLiteral("email"))},
        {QStringLiteral("phone"), query.value(QStringLiteral("phone"))},
        {QStringLiteral("avatar"), normalizeResourcePath(query.value(QStringLiteral("avatar")).toString())},
        {QStringLiteral("userStatus"), query.value(QStringLiteral("status"))},
        {QStringLiteral("creditScore"), query.value(QStringLiteral("credit_score"))},
        {QStringLiteral("createdAt"), dateTimeText(query.value(QStringLiteral("created_at")))},
        {QStringLiteral("lastLoginAt"), dateTimeText(query.value(QStringLiteral("last_login_at")))},
        {QStringLiteral("blacklistReason"), query.value(QStringLiteral("blacklist_reason"))},
        {QStringLiteral("totalBorrowCount"), query.value(QStringLiteral("total_borrow_count"))},
        {QStringLiteral("currentBorrowCount"), query.value(QStringLiteral("current_borrow_count"))},
        {QStringLiteral("overdueCount"), query.value(QStringLiteral("overdue_count"))},
        {QStringLiteral("postCount"), query.value(QStringLiteral("post_count"))}
    };
    return true;
}

bool AdminReaderDetailService::loadBorrowHistory(int userId, QVariantList &rows)
{
    QSqlQuery query(DatabaseManager::instance()->database());
    query.prepare(QStringLiteral(
        "SELECT br.id, br.status, br.request_time, br.approve_time, br.borrow_time, "
        "br.due_time, br.return_time, br.renew_count, br.reject_reason, "
        "b.id AS book_id, b.isbn, b.title, b.author, b.cover_path, "
        "op.name AS operator_name, "
        "CASE WHEN br.status IN ('borrowed','return_pending','renew_pending') "
        "          AND br.due_time IS NOT NULL AND br.due_time < NOW() "
        "     THEN DATEDIFF(CURDATE(), DATE(br.due_time)) ELSE 0 END AS overdue_days, "
        "CASE WHEN br.status IN ('borrowed','return_pending','renew_pending') "
        "          AND br.due_time IS NOT NULL AND br.due_time < NOW() "
        "     THEN 'overdue' ELSE br.status END AS display_status "
        "FROM borrow_records br "
        "INNER JOIN books b ON b.id = br.book_id "
        "LEFT JOIN users op ON op.id = br.operator_id "
        "WHERE br.user_id = :user_id "
        "ORDER BY COALESCE(br.return_time, br.updated_at, br.request_time) DESC, br.id DESC"));
    query.bindValue(QStringLiteral(":user_id"), userId);
    if (!query.exec()) {
        fail(QStringLiteral("读者借阅历史加载失败：%1").arg(query.lastError().text()));
        return false;
    }

    while (query.next()) {
        rows.append(QVariantMap{
            {QStringLiteral("recordId"), query.value(QStringLiteral("id"))},
            {QStringLiteral("bookId"), query.value(QStringLiteral("book_id"))},
            {QStringLiteral("isbn"), query.value(QStringLiteral("isbn"))},
            {QStringLiteral("title"), query.value(QStringLiteral("title"))},
            {QStringLiteral("author"), query.value(QStringLiteral("author"))},
            {QStringLiteral("coverPath"), normalizeResourcePath(query.value(QStringLiteral("cover_path")).toString()).isEmpty()
                                               ? QStringLiteral("qrc:/Resource/Images/default_book_cover.png")
                                               : normalizeResourcePath(query.value(QStringLiteral("cover_path")).toString())},
            {QStringLiteral("status"), query.value(QStringLiteral("display_status"))},
            {QStringLiteral("storedStatus"), query.value(QStringLiteral("status"))},
            {QStringLiteral("requestTime"), dateTimeText(query.value(QStringLiteral("request_time")))},
            {QStringLiteral("approveTime"), dateTimeText(query.value(QStringLiteral("approve_time")))},
            {QStringLiteral("borrowTime"), dateTimeText(query.value(QStringLiteral("borrow_time")))},
            {QStringLiteral("dueTime"), dateTimeText(query.value(QStringLiteral("due_time")))},
            {QStringLiteral("returnTime"), dateTimeText(query.value(QStringLiteral("return_time")))},
            {QStringLiteral("renewCount"), query.value(QStringLiteral("renew_count"))},
            {QStringLiteral("overdueDays"), query.value(QStringLiteral("overdue_days"))},
            {QStringLiteral("rejectReason"), query.value(QStringLiteral("reject_reason"))},
            {QStringLiteral("operatorName"), query.value(QStringLiteral("operator_name"))}
        });
    }
    return true;
}

bool AdminReaderDetailService::loadCommunityPosts(int userId, QVariantList &rows)
{
    QSqlQuery query(DatabaseManager::instance()->database());
    query.prepare(QStringLiteral(
        "SELECT cp.id, cp.post_type, cp.title, cp.content, cp.rating, cp.like_count, "
        "cp.comment_count, cp.status, cp.created_at, cp.deleted_at, cp.delete_reason, "
        "b.id AS book_id, b.title AS book_title, b.author AS book_author, b.cover_path "
        "FROM community_posts cp "
        "INNER JOIN books b ON b.id = cp.book_id "
        "WHERE cp.user_id = :user_id "
        "ORDER BY cp.created_at DESC, cp.id DESC"));
    query.bindValue(QStringLiteral(":user_id"), userId);
    if (!query.exec()) {
        fail(QStringLiteral("读者书评与动态加载失败：%1").arg(query.lastError().text()));
        return false;
    }

    while (query.next()) {
        rows.append(QVariantMap{
            {QStringLiteral("postId"), query.value(QStringLiteral("id"))},
            {QStringLiteral("postType"), query.value(QStringLiteral("post_type"))},
            {QStringLiteral("title"), query.value(QStringLiteral("title"))},
            {QStringLiteral("content"), query.value(QStringLiteral("content"))},
            {QStringLiteral("rating"), query.value(QStringLiteral("rating"))},
            {QStringLiteral("likeCount"), query.value(QStringLiteral("like_count"))},
            {QStringLiteral("commentCount"), query.value(QStringLiteral("comment_count"))},
            {QStringLiteral("status"), query.value(QStringLiteral("status"))},
            {QStringLiteral("createdAt"), dateTimeText(query.value(QStringLiteral("created_at")))},
            {QStringLiteral("deletedAt"), dateTimeText(query.value(QStringLiteral("deleted_at")))},
            {QStringLiteral("deleteReason"), query.value(QStringLiteral("delete_reason"))},
            {QStringLiteral("bookId"), query.value(QStringLiteral("book_id"))},
            {QStringLiteral("bookTitle"), query.value(QStringLiteral("book_title"))},
            {QStringLiteral("bookAuthor"), query.value(QStringLiteral("book_author"))},
            {QStringLiteral("coverPath"), normalizeResourcePath(query.value(QStringLiteral("cover_path")).toString())}
        });
    }
    return true;
}

void AdminReaderDetailService::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void AdminReaderDetailService::setLastError(const QString &message)
{
    if (m_lastError == message) {
        return;
    }
    m_lastError = message;
    emit lastErrorChanged();
}

void AdminReaderDetailService::fail(const QString &message)
{
    setLastError(message);
    setBusy(false);
    emit loadFailed(message);
}

QString AdminReaderDetailService::dateTimeText(const QVariant &value)
{
    const QDateTime dateTime = value.toDateTime();
    return dateTime.isValid() ? dateTime.toString(QStringLiteral("yyyy-MM-dd HH:mm"))
                              : QStringLiteral("—");
}

QString AdminReaderDetailService::dateText(const QVariant &value)
{
    const QDate date = value.toDate();
    return date.isValid() ? date.toString(QStringLiteral("yyyy-MM-dd")) : QStringLiteral("—");
}

QString AdminReaderDetailService::normalizeResourcePath(const QString &path)
{
    const QString trimmed = path.trimmed();
    if (trimmed.isEmpty()) {
        return {};
    }
    if (trimmed.startsWith(QStringLiteral("qrc:/"))
        || trimmed.startsWith(QStringLiteral("file:/"))) {
        return trimmed;
    }
    if (trimmed.startsWith(QStringLiteral(":/"))) {
        return QStringLiteral("qrc") + trimmed;
    }
    return trimmed;
}
