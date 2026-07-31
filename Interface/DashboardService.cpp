#include "DashboardService.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

DashboardService::DashboardService(QObject *parent)
    : QObject(parent)
{
}

bool DashboardService::busy() const
{
    return m_busy;
}

QString DashboardService::lastError() const
{
    return m_lastError;
}

QString DashboardService::lastUpdatedText() const
{
    return m_lastUpdatedText;
}

QVariantMap DashboardService::readerSummary() const
{
    return m_readerSummary;
}

QVariantList DashboardService::popularBooks() const
{
    return m_popularBooks;
}

QVariantList DashboardService::readerReminders() const
{
    return m_readerReminders;
}

QVariantMap DashboardService::adminSummary() const
{
    return m_adminSummary;
}

QVariantList DashboardService::categoryStats() const
{
    return m_categoryStats;
}

QVariantList DashboardService::pendingAudits() const
{
    return m_pendingAudits;
}

void DashboardService::refreshReaderDashboard()
{
    if (m_busy) {
        return;
    }

    const SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn() || session->admin() || session->userId() <= 0) {
        fail(QStringLiteral("当前会话不是有效的读者账号。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareDatabase(database, false)) {
        return;
    }

    QVariantMap summary;
    QVariantList popularBooks;
    QVariantList reminders;

    QSqlQuery profileQuery(database);
    profileQuery.prepare(QStringLiteral(
        "SELECT credit_score, status FROM users "
        "WHERE id=:user_id AND role='reader' LIMIT 1"));
    profileQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!profileQuery.exec() || !profileQuery.next()) {
        fail(profileQuery.lastError().isValid()
                 ? QStringLiteral("读者首页资料读取失败：%1").arg(profileQuery.lastError().text())
                 : QStringLiteral("当前读者资料不存在。"));
        return;
    }

    summary.insert(QStringLiteral("creditScore"), profileQuery.value(QStringLiteral("credit_score")).toInt());
    summary.insert(QStringLiteral("accountStatus"), profileQuery.value(QStringLiteral("status")).toString());

    QSqlQuery summaryQuery(database);
    summaryQuery.prepare(QStringLiteral(
        "SELECT "
        "COALESCE(SUM(CASE WHEN status IN ('borrowed','return_pending','renew_pending') THEN 1 ELSE 0 END),0) AS current_borrowed, "
        "COALESCE(SUM(CASE WHEN status IN ('pending','return_pending','renew_pending') THEN 1 ELSE 0 END),0) AS pending_actions, "
        "COALESCE(SUM(CASE WHEN status='borrowed' AND due_time>=NOW() "
        "AND due_time<DATE_ADD(NOW(), INTERVAL 3 DAY) THEN 1 ELSE 0 END),0) AS due_soon, "
        "COALESCE(SUM(CASE WHEN status IN ('borrowed','return_pending','renew_pending') "
        "AND due_time<NOW() THEN 1 ELSE 0 END),0) AS overdue_count, "
        "COALESCE(SUM(CASE WHEN status='returned' THEN 1 ELSE 0 END),0) AS completed_count "
        "FROM borrow_records WHERE user_id=:user_id"));
    summaryQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!summaryQuery.exec() || !summaryQuery.next()) {
        fail(QStringLiteral("读者借阅统计读取失败：%1").arg(summaryQuery.lastError().text()));
        return;
    }

    summary.insert(QStringLiteral("currentBorrowed"), summaryQuery.value(QStringLiteral("current_borrowed")).toInt());
    summary.insert(QStringLiteral("pendingActions"), summaryQuery.value(QStringLiteral("pending_actions")).toInt());
    summary.insert(QStringLiteral("dueSoon"), summaryQuery.value(QStringLiteral("due_soon")).toInt());
    summary.insert(QStringLiteral("overdueCount"), summaryQuery.value(QStringLiteral("overdue_count")).toInt());
    summary.insert(QStringLiteral("completedCount"), summaryQuery.value(QStringLiteral("completed_count")).toInt());

    QSqlQuery popularQuery(database);
    popularQuery.prepare(QStringLiteral(
        "SELECT b.id, b.title, b.author, COALESCE(c.name,'未分类') AS category_name, "
        "b.cover_path, b.available_count, b.total_count, b.borrow_count "
        "FROM books b LEFT JOIN categories c ON c.id=b.category_id "
        "WHERE b.is_deleted=0 AND b.status='available' "
        "ORDER BY b.borrow_count DESC, b.updated_at DESC, b.id DESC LIMIT 6"));
    if (!popularQuery.exec()) {
        fail(QStringLiteral("热门图书读取失败：%1").arg(popularQuery.lastError().text()));
        return;
    }

    while (popularQuery.next()) {
        QVariantMap book;
        book.insert(QStringLiteral("bookId"), popularQuery.value(QStringLiteral("id")).toInt());
        book.insert(QStringLiteral("title"), popularQuery.value(QStringLiteral("title")).toString());
        book.insert(QStringLiteral("author"), popularQuery.value(QStringLiteral("author")).toString());
        book.insert(QStringLiteral("category"), popularQuery.value(QStringLiteral("category_name")).toString());
        book.insert(QStringLiteral("coverPath"), popularQuery.value(QStringLiteral("cover_path")).toString());
        book.insert(QStringLiteral("availableCount"), popularQuery.value(QStringLiteral("available_count")).toInt());
        book.insert(QStringLiteral("totalCount"), popularQuery.value(QStringLiteral("total_count")).toInt());
        book.insert(QStringLiteral("borrowCount"), popularQuery.value(QStringLiteral("borrow_count")).toInt());
        popularBooks.append(book);
    }

    QSqlQuery pendingQuery(database);
    pendingQuery.prepare(QStringLiteral(
        "SELECT br.id, br.status, b.title, br.updated_at "
        "FROM borrow_records br JOIN books b ON b.id=br.book_id "
        "WHERE br.user_id=:user_id AND br.status IN ('pending','return_pending','renew_pending') "
        "ORDER BY br.updated_at DESC LIMIT 3"));
    pendingQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!pendingQuery.exec()) {
        fail(QStringLiteral("待处理提醒读取失败：%1").arg(pendingQuery.lastError().text()));
        return;
    }

    while (pendingQuery.next()) {
        const QString status = pendingQuery.value(QStringLiteral("status")).toString();
        const QString bookTitle = pendingQuery.value(QStringLiteral("title")).toString();
        QVariantMap reminder;
        reminder.insert(QStringLiteral("recordId"), pendingQuery.value(QStringLiteral("id")).toInt());
        reminder.insert(QStringLiteral("level"), QStringLiteral("info"));
        reminder.insert(QStringLiteral("tag"), requestTypeText(status));
        reminder.insert(QStringLiteral("timeText"), formatDateTime(pendingQuery.value(QStringLiteral("updated_at"))));
        if (status == QStringLiteral("pending")) {
            reminder.insert(QStringLiteral("title"), QStringLiteral("借阅申请等待审核"));
            reminder.insert(QStringLiteral("content"), QStringLiteral("《%1》的借阅申请正在等待管理员处理。").arg(bookTitle));
        } else if (status == QStringLiteral("return_pending")) {
            reminder.insert(QStringLiteral("title"), QStringLiteral("归还申请等待确认"));
            reminder.insert(QStringLiteral("content"), QStringLiteral("《%1》的归还申请已提交，请等待管理员确认。").arg(bookTitle));
        } else {
            reminder.insert(QStringLiteral("title"), QStringLiteral("续借申请等待审核"));
            reminder.insert(QStringLiteral("content"), QStringLiteral("《%1》的续借申请正在等待管理员处理。").arg(bookTitle));
        }
        reminders.append(reminder);
    }

    QSqlQuery dueQuery(database);
    dueQuery.prepare(QStringLiteral(
        "SELECT br.id, b.title, br.due_time, "
        "CASE WHEN br.due_time<NOW() THEN 1 ELSE 0 END AS is_overdue, "
        "DATEDIFF(CURDATE(), DATE(br.due_time)) AS overdue_days, "
        "DATEDIFF(DATE(br.due_time), CURDATE()) AS remaining_days "
        "FROM borrow_records br JOIN books b ON b.id=br.book_id "
        "WHERE br.user_id=:user_id AND br.status='borrowed' AND br.due_time IS NOT NULL "
        "AND br.due_time<DATE_ADD(NOW(), INTERVAL 3 DAY) "
        "ORDER BY CASE WHEN br.due_time<NOW() THEN 0 ELSE 1 END, br.due_time ASC LIMIT 5"));
    dueQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!dueQuery.exec()) {
        fail(QStringLiteral("到期提醒读取失败：%1").arg(dueQuery.lastError().text()));
        return;
    }

    while (dueQuery.next() && reminders.size() < 5) {
        const QString bookTitle = dueQuery.value(QStringLiteral("title")).toString();
        const bool isOverdue = dueQuery.value(QStringLiteral("is_overdue")).toBool();
        const int overdueDays = dueQuery.value(QStringLiteral("overdue_days")).toInt();
        const int remainingDays = dueQuery.value(QStringLiteral("remaining_days")).toInt();
        QVariantMap reminder;
        reminder.insert(QStringLiteral("recordId"), dueQuery.value(QStringLiteral("id")).toInt());
        reminder.insert(QStringLiteral("timeText"), formatDateTime(dueQuery.value(QStringLiteral("due_time"))));
        if (isOverdue) {
            reminder.insert(QStringLiteral("level"), QStringLiteral("danger"));
            reminder.insert(QStringLiteral("tag"), QStringLiteral("已逾期"));
            reminder.insert(QStringLiteral("title"), QStringLiteral("图书已经逾期"));
            reminder.insert(QStringLiteral("content"), overdueDays > 0
                                                        ? QStringLiteral("《%1》已逾期 %2 天，请尽快提交归还申请。").arg(bookTitle).arg(overdueDays)
                                                        : QStringLiteral("《%1》已超过应还时间，请尽快提交归还申请。").arg(bookTitle));
        } else {
            reminder.insert(QStringLiteral("level"), QStringLiteral("warning"));
            reminder.insert(QStringLiteral("tag"), QStringLiteral("即将到期"));
            reminder.insert(QStringLiteral("title"), remainingDays <= 0
                                                       ? QStringLiteral("图书今天到期")
                                                       : QStringLiteral("图书即将到期"));
            reminder.insert(QStringLiteral("content"), remainingDays <= 0
                                                        ? QStringLiteral("《%1》今天到期，请及时归还或申请续借。").arg(bookTitle)
                                                        : QStringLiteral("《%1》还有 %2 天到期。").arg(bookTitle).arg(remainingDays));
        }
        reminders.append(reminder);
    }

    m_readerSummary = summary;
    m_popularBooks = popularBooks;
    m_readerReminders = reminders;
    setLastUpdatedNow();
    setBusy(false);
    emit readerDashboardChanged();
}

void DashboardService::refreshAdminDashboard()
{
    if (m_busy) {
        return;
    }

    const SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn() || !session->admin()) {
        fail(QStringLiteral("当前账号没有管理概览权限。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareDatabase(database, true)) {
        return;
    }

    QVariantMap summary;
    QVariantList categoryStats;
    QVariantList pendingAudits;

    QSqlQuery summaryQuery(database);
    summaryQuery.prepare(QStringLiteral(
        "SELECT "
        "(SELECT COUNT(*) FROM books WHERE is_deleted=0) AS book_types, "
        "(SELECT COALESCE(SUM(total_count),0) FROM books WHERE is_deleted=0) AS total_inventory, "
        "(SELECT COALESCE(SUM(available_count),0) FROM books WHERE is_deleted=0) AS available_inventory, "
        "(SELECT COUNT(*) FROM borrow_records WHERE status IN ('pending','return_pending','renew_pending')) AS pending_audits, "
        "(SELECT COUNT(*) FROM users WHERE role='reader') AS registered_readers, "
        "(SELECT COUNT(*) FROM categories) AS category_count, "
        "(SELECT COUNT(*) FROM users WHERE role='reader' AND status='active') AS active_readers, "
        "(SELECT COUNT(*) FROM borrow_records WHERE status IN ('borrowed','return_pending','renew_pending')) AS active_borrows, "
        "(SELECT COUNT(*) FROM borrow_records WHERE status IN ('borrowed','return_pending','renew_pending') AND due_time<NOW()) AS overdue_borrows, "
        "(SELECT COUNT(*) FROM books WHERE is_deleted=0 AND status='offline') AS offline_books, "
        "(SELECT COUNT(*) FROM users WHERE role='reader' AND status='blacklisted') AS blacklisted_readers"));
    if (!summaryQuery.exec() || !summaryQuery.next()) {
        fail(QStringLiteral("管理概览统计读取失败：%1").arg(summaryQuery.lastError().text()));
        return;
    }

    const int totalInventory = summaryQuery.value(QStringLiteral("total_inventory")).toInt();
    summary.insert(QStringLiteral("bookTypes"), summaryQuery.value(QStringLiteral("book_types")).toInt());
    summary.insert(QStringLiteral("totalInventory"), totalInventory);
    summary.insert(QStringLiteral("availableInventory"), summaryQuery.value(QStringLiteral("available_inventory")).toInt());
    summary.insert(QStringLiteral("pendingAudits"), summaryQuery.value(QStringLiteral("pending_audits")).toInt());
    summary.insert(QStringLiteral("registeredReaders"), summaryQuery.value(QStringLiteral("registered_readers")).toInt());
    summary.insert(QStringLiteral("categoryCount"), summaryQuery.value(QStringLiteral("category_count")).toInt());
    summary.insert(QStringLiteral("activeReaders"), summaryQuery.value(QStringLiteral("active_readers")).toInt());
    summary.insert(QStringLiteral("activeBorrows"), summaryQuery.value(QStringLiteral("active_borrows")).toInt());
    summary.insert(QStringLiteral("overdueBorrows"), summaryQuery.value(QStringLiteral("overdue_borrows")).toInt());
    summary.insert(QStringLiteral("offlineBooks"), summaryQuery.value(QStringLiteral("offline_books")).toInt());
    summary.insert(QStringLiteral("blacklistedReaders"), summaryQuery.value(QStringLiteral("blacklisted_readers")).toInt());

    QSqlQuery categoryQuery(database);
    categoryQuery.prepare(QStringLiteral(
        "SELECT c.id, c.name, COUNT(b.id) AS book_types, COALESCE(SUM(b.total_count),0) AS total_count "
        "FROM categories c LEFT JOIN books b ON b.category_id=c.id AND b.is_deleted=0 "
        "GROUP BY c.id, c.name ORDER BY total_count DESC, c.name ASC LIMIT 6"));
    if (!categoryQuery.exec()) {
        fail(QStringLiteral("馆藏分类统计读取失败：%1").arg(categoryQuery.lastError().text()));
        return;
    }

    while (categoryQuery.next()) {
        const int categoryTotal = categoryQuery.value(QStringLiteral("total_count")).toInt();
        QVariantMap category;
        category.insert(QStringLiteral("categoryId"), categoryQuery.value(QStringLiteral("id")).toInt());
        category.insert(QStringLiteral("name"), categoryQuery.value(QStringLiteral("name")).toString());
        category.insert(QStringLiteral("bookTypes"), categoryQuery.value(QStringLiteral("book_types")).toInt());
        category.insert(QStringLiteral("totalCount"), categoryTotal);
        category.insert(QStringLiteral("ratio"), totalInventory > 0
                                                    ? static_cast<double>(categoryTotal) / totalInventory
                                                    : 0.0);
        categoryStats.append(category);
    }

    QSqlQuery pendingQuery(database);
    pendingQuery.prepare(QStringLiteral(
        "SELECT br.id, br.status, u.name AS reader_name, u.account, b.title, "
        "br.request_time, br.borrow_time, br.due_time, "
        "CASE WHEN br.due_time<NOW() THEN DATEDIFF(CURDATE(), DATE(br.due_time)) ELSE 0 END AS overdue_days "
        "FROM borrow_records br "
        "JOIN users u ON u.id=br.user_id "
        "JOIN books b ON b.id=br.book_id "
        "WHERE br.status IN ('pending','return_pending','renew_pending') "
        "ORDER BY br.updated_at ASC, br.id ASC LIMIT 6"));
    if (!pendingQuery.exec()) {
        fail(QStringLiteral("待办审核读取失败：%1").arg(pendingQuery.lastError().text()));
        return;
    }

    while (pendingQuery.next()) {
        const QString status = pendingQuery.value(QStringLiteral("status")).toString();
        QVariantMap audit;
        audit.insert(QStringLiteral("recordId"), pendingQuery.value(QStringLiteral("id")).toInt());
        audit.insert(QStringLiteral("requestType"), requestTypeText(status));
        audit.insert(QStringLiteral("status"), status);
        audit.insert(QStringLiteral("readerName"), pendingQuery.value(QStringLiteral("reader_name")).toString());
        audit.insert(QStringLiteral("readerAccount"), pendingQuery.value(QStringLiteral("account")).toString());
        audit.insert(QStringLiteral("bookTitle"), pendingQuery.value(QStringLiteral("title")).toString());
        audit.insert(QStringLiteral("requestTime"), formatDateTime(pendingQuery.value(QStringLiteral("request_time"))));
        audit.insert(QStringLiteral("borrowTime"), formatDateTime(pendingQuery.value(QStringLiteral("borrow_time"))));
        audit.insert(QStringLiteral("dueTime"), formatDateTime(pendingQuery.value(QStringLiteral("due_time"))));
        audit.insert(QStringLiteral("overdueDays"), pendingQuery.value(QStringLiteral("overdue_days")).toInt());
        audit.insert(QStringLiteral("level"), status == QStringLiteral("return_pending")
                                                  ? QStringLiteral("warning")
                                                  : QStringLiteral("info"));
        pendingAudits.append(audit);
    }

    m_adminSummary = summary;
    m_categoryStats = categoryStats;
    m_pendingAudits = pendingAudits;
    setLastUpdatedNow();
    setBusy(false);
    emit adminDashboardChanged();
}

bool DashboardService::prepareDatabase(QSqlDatabase &database, bool requireAdmin)
{
    const SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn()) {
        fail(QStringLiteral("登录会话已经失效，请重新登录。"));
        return false;
    }
    if (requireAdmin && !session->admin()) {
        fail(QStringLiteral("当前账号没有管理概览权限。"));
        return false;
    }
    if (!requireAdmin && session->admin()) {
        fail(QStringLiteral("管理员账号不能加载读者首页。"));
        return false;
    }

    DatabaseManager *manager = DatabaseManager::instance();
    if (!manager || !manager->connectToDatabase()) {
        fail(manager
                 ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                 : QStringLiteral("数据库服务尚未初始化。"));
        return false;
    }

    database = manager->database();
    if (!database.isValid() || !database.isOpen()) {
        fail(QStringLiteral("数据库连接无效，请检查 MySQL 配置后重试。"));
        return false;
    }
    return true;
}

void DashboardService::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void DashboardService::setLastError(const QString &message)
{
    if (m_lastError == message) {
        return;
    }
    m_lastError = message;
    emit lastErrorChanged();
}

void DashboardService::setLastUpdatedNow()
{
    m_lastUpdatedText = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    emit lastUpdatedChanged();
}

void DashboardService::fail(const QString &message)
{
    setLastError(message);
    setBusy(false);
    emit loadFailed(message);
}

QString DashboardService::formatDateTime(const QVariant &value)
{
    if (!value.isValid() || value.isNull()) {
        return QStringLiteral("-");
    }

    const QDateTime dateTime = value.toDateTime();
    if (dateTime.isValid()) {
        return dateTime.toString(QStringLiteral("yyyy-MM-dd HH:mm"));
    }
    return value.toString();
}

QString DashboardService::requestTypeText(const QString &status)
{
    if (status == QStringLiteral("pending")) {
        return QStringLiteral("借阅申请");
    }
    if (status == QStringLiteral("return_pending")) {
        return QStringLiteral("归还确认");
    }
    if (status == QStringLiteral("renew_pending")) {
        return QStringLiteral("续借申请");
    }
    return QStringLiteral("待处理事项");
}
