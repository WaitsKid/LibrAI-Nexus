#include "BookService.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

BookService::BookService(QObject *parent)
    : QObject(parent)
{
}

bool BookService::busy() const
{
    return m_busy;
}

QString BookService::lastError() const
{
    return m_lastError;
}

void BookService::requestBorrow(int bookId)
{
    if (m_busy) {
        return;
    }

    SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn()) {
        fail(QStringLiteral("请先登录后再申请借阅。"));
        return;
    }
    if (session->admin()) {
        fail(QStringLiteral("管理员账号不能提交读者借阅申请。"));
        return;
    }
    if (bookId <= 0) {
        fail(QStringLiteral("图书信息无效，请刷新后重试。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    DatabaseManager *databaseManager = DatabaseManager::instance();
    if (!databaseManager || !databaseManager->connectToDatabase()) {
        const QString message = databaseManager
                                    ? QStringLiteral("数据库连接失败：%1").arg(databaseManager->lastError())
                                    : QStringLiteral("数据库服务尚未初始化。");
        fail(message);
        return;
    }

    QSqlDatabase database = databaseManager->database();
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启借阅事务：%1").arg(database.lastError().text()));
        return;
    }

    QSqlQuery userQuery(database);
    userQuery.prepare(QStringLiteral(
        "SELECT status, credit_score FROM users WHERE id = :user_id AND role = 'reader' FOR UPDATE"));
    userQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!userQuery.exec() || !userQuery.next()) {
        const QString message = userQuery.lastError().isValid()
                                    ? QStringLiteral("读者状态检查失败：%1").arg(userQuery.lastError().text())
                                    : QStringLiteral("当前读者账号已经不存在。");
        database.rollback();
        fail(message);
        return;
    }
    if (userQuery.value(QStringLiteral("status")).toString() != QStringLiteral("active")) {
        database.rollback();
        fail(QStringLiteral("当前账号已被禁用或加入黑名单，不能提交新的借阅申请。"));
        return;
    }

    QSqlQuery rulesQuery(database);
    rulesQuery.prepare(QStringLiteral(
        "SELECT max_active_borrows, min_credit_score FROM borrow_rules WHERE id = 1"));
    if (!rulesQuery.exec() || !rulesQuery.next()) {
        const QString message = rulesQuery.lastError().isValid()
                                    ? QStringLiteral("借阅规则读取失败：%1。请检查预约与借阅规则数据库迁移。")
                                          .arg(rulesQuery.lastError().text())
                                    : QStringLiteral("借阅规则尚未初始化，请执行预约与借阅规则数据库迁移。");
        database.rollback();
        fail(message);
        return;
    }

    const int minCreditScore = rulesQuery.value(QStringLiteral("min_credit_score")).toInt();
    const int creditScore = userQuery.value(QStringLiteral("credit_score")).toInt();
    if (creditScore < minCreditScore) {
        database.rollback();
        fail(QStringLiteral("当前信用分为 %1，低于借阅要求的 %2 分。")
                 .arg(creditScore)
                 .arg(minCreditScore));
        return;
    }

    QSqlQuery activeCountQuery(database);
    activeCountQuery.prepare(QStringLiteral(
        "SELECT COUNT(*) AS total FROM borrow_records WHERE user_id = :user_id "
        "AND status IN ('pending','borrowed','return_pending','renew_pending')"));
    activeCountQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!activeCountQuery.exec() || !activeCountQuery.next()) {
        const QString message = QStringLiteral("在借数量检查失败：%1")
                                    .arg(activeCountQuery.lastError().text());
        database.rollback();
        fail(message);
        return;
    }
    const int maxActiveBorrows = rulesQuery.value(QStringLiteral("max_active_borrows")).toInt();
    if (activeCountQuery.value(QStringLiteral("total")).toInt() >= maxActiveBorrows) {
        database.rollback();
        fail(QStringLiteral("当前进行中的借阅已达到 %1 本上限。").arg(maxActiveBorrows));
        return;
    }

    QSqlQuery bookQuery(database);
    bookQuery.prepare(QStringLiteral(
        "SELECT title, status, available_count "
        "FROM books WHERE id = :book_id AND is_deleted = 0 FOR UPDATE"));
    bookQuery.bindValue(QStringLiteral(":book_id"), bookId);

    if (!bookQuery.exec() || !bookQuery.next()) {
        const QString message = bookQuery.lastError().isValid()
                                    ? QStringLiteral("读取图书信息失败：%1").arg(bookQuery.lastError().text())
                                    : QStringLiteral("该图书已经不存在。 ");
        database.rollback();
        fail(message);
        return;
    }

    const QString title = bookQuery.value(QStringLiteral("title")).toString();
    const QString status = bookQuery.value(QStringLiteral("status")).toString();
    const int availableCount = bookQuery.value(QStringLiteral("available_count")).toInt();

    if (status != QStringLiteral("available")) {
        database.rollback();
        fail(QStringLiteral("《%1》当前已下架，无法申请借阅。").arg(title));
        return;
    }
    if (availableCount <= 0) {
        database.rollback();
        fail(QStringLiteral("《%1》当前没有可借库存。").arg(title));
        return;
    }

    QSqlQuery duplicateQuery(database);
    duplicateQuery.prepare(QStringLiteral(
        "SELECT id, status FROM borrow_records "
        "WHERE user_id = :user_id AND book_id = :book_id "
        "AND status IN ('pending', 'borrowed', 'return_pending', 'renew_pending') "
        "ORDER BY id DESC LIMIT 1 FOR UPDATE"));
    duplicateQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    duplicateQuery.bindValue(QStringLiteral(":book_id"), bookId);

    if (!duplicateQuery.exec()) {
        const QString message = QStringLiteral("借阅状态检查失败：%1").arg(duplicateQuery.lastError().text());
        database.rollback();
        fail(message);
        return;
    }
    if (duplicateQuery.next()) {
        database.rollback();
        fail(QStringLiteral("你已经申请或正在借阅《%1》，不能重复提交。").arg(title));
        return;
    }

    QSqlQuery insertQuery(database);
    insertQuery.prepare(QStringLiteral(
        "INSERT INTO borrow_records (user_id, book_id, status) "
        "VALUES (:user_id, :book_id, 'pending')"));
    insertQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    insertQuery.bindValue(QStringLiteral(":book_id"), bookId);

    if (!insertQuery.exec()) {
        const QString message = QStringLiteral("借阅申请提交失败：%1").arg(insertQuery.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    QSqlQuery notificationQuery(database);
    notificationQuery.prepare(QStringLiteral(
        "INSERT INTO notifications (user_id, type, title, content, related_id) "
        "VALUES (:user_id, 'borrow_submitted', '借阅申请已提交', :content, :book_id)"));
    notificationQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    notificationQuery.bindValue(QStringLiteral(":content"),
                                QStringLiteral("你已提交《%1》的借阅申请，请等待管理员审核。").arg(title));
    notificationQuery.bindValue(QStringLiteral(":book_id"), bookId);

    if (!notificationQuery.exec()) {
        const QString message = QStringLiteral("通知写入失败：%1").arg(notificationQuery.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("借阅申请保存失败：%1").arg(database.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    setBusy(false);
    emit borrowRequestSucceeded(bookId, title);
}

void BookService::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void BookService::setLastError(const QString &message)
{
    if (m_lastError == message) {
        return;
    }
    m_lastError = message;
    emit lastErrorChanged();
}

void BookService::fail(const QString &message)
{
    setLastError(message);
    setBusy(false);
    emit borrowRequestFailed(message);
}
