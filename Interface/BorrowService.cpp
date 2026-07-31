#include "BorrowService.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>

namespace {

bool readBorrowRules(QSqlDatabase &database,
                     int &borrowDays,
                     int &renewDays,
                     int &maxRenewals,
                     QString &error)
{
    QSqlQuery query(database);
    query.prepare(QStringLiteral(
        "SELECT borrow_days, renew_days, max_renewals FROM borrow_rules WHERE id = 1"));
    if (!query.exec() || !query.next()) {
        error = query.lastError().isValid()
                    ? QStringLiteral("借阅规则读取失败：%1。请检查预约与借阅规则数据库迁移。")
                          .arg(query.lastError().text())
                    : QStringLiteral("借阅规则尚未初始化，请执行预约与借阅规则数据库迁移。");
        return false;
    }

    borrowDays = query.value(QStringLiteral("borrow_days")).toInt();
    renewDays = query.value(QStringLiteral("renew_days")).toInt();
    maxRenewals = query.value(QStringLiteral("max_renewals")).toInt();
    return true;
}

}

BorrowService::BorrowService(QObject *parent)
    : QObject(parent)
{
}

bool BorrowService::busy() const
{
    return m_busy;
}

QString BorrowService::lastError() const
{
    return m_lastError;
}

void BorrowService::requestReturn(int recordId)
{
    if (m_busy) {
        return;
    }
    if (!ensureReader()) {
        fail(QStringLiteral("当前账号不能提交归还申请。"));
        return;
    }
    if (recordId <= 0) {
        fail(QStringLiteral("借阅记录无效，请刷新后重试。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启归还事务：%1").arg(database.lastError().text()));
        return;
    }

    QVariantMap record;
    if (!loadLockedRecord(database, recordId, record)) {
        database.rollback();
        return;
    }

    SessionManager *session = SessionManager::instance();
    if (record.value(QStringLiteral("userId")).toInt() != session->userId()) {
        database.rollback();
        fail(QStringLiteral("你不能操作其他读者的借阅记录。"));
        return;
    }
    if (record.value(QStringLiteral("status")).toString() != QStringLiteral("borrowed")) {
        database.rollback();
        fail(QStringLiteral("该记录当前不能提交归还申请，请刷新状态。"));
        return;
    }

    QSqlQuery updateQuery(database);
    updateQuery.prepare(QStringLiteral(
        "UPDATE borrow_records SET status = 'return_pending', reject_reason = NULL "
        "WHERE id = :record_id AND status = 'borrowed'"));
    updateQuery.bindValue(QStringLiteral(":record_id"), recordId);

    if (!updateQuery.exec() || updateQuery.numRowsAffected() != 1) {
        const QString message = updateQuery.lastError().isValid()
                                    ? QStringLiteral("归还申请提交失败：%1").arg(updateQuery.lastError().text())
                                    : QStringLiteral("借阅状态已经发生变化，请刷新后重试。");
        database.rollback();
        fail(message);
        return;
    }

    if (!writeNotification(database,
                           session->userId(),
                           QStringLiteral("return_submitted"),
                           QStringLiteral("归还申请已提交"),
                           QStringLiteral("《%1》的归还申请已提交，请等待管理员确认。")
                               .arg(record.value(QStringLiteral("bookTitle")).toString()),
                           recordId)) {
        database.rollback();
        return;
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("归还申请保存失败：%1").arg(database.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    succeed(QStringLiteral("《%1》的归还申请已提交。")
                .arg(record.value(QStringLiteral("bookTitle")).toString()));
}

void BorrowService::requestRenew(int recordId)
{
    if (m_busy) {
        return;
    }
    if (!ensureReader()) {
        fail(QStringLiteral("当前账号不能提交续借申请。"));
        return;
    }
    if (recordId <= 0) {
        fail(QStringLiteral("借阅记录无效，请刷新后重试。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启续借事务：%1").arg(database.lastError().text()));
        return;
    }

    SessionManager *session = SessionManager::instance();
    QSqlQuery userQuery(database);
    userQuery.prepare(QStringLiteral(
        "SELECT status FROM users WHERE id = :user_id AND role = 'reader' FOR UPDATE"));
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
        fail(QStringLiteral("当前账号已被禁用或加入黑名单，不能提交续借申请。"));
        return;
    }

    int borrowDays = 30;
    int renewDays = 15;
    int maxRenewals = 1;
    QString rulesError;
    if (!readBorrowRules(database, borrowDays, renewDays, maxRenewals, rulesError)) {
        database.rollback();
        fail(rulesError);
        return;
    }

    QVariantMap record;
    if (!loadLockedRecord(database, recordId, record)) {
        database.rollback();
        return;
    }

    if (record.value(QStringLiteral("userId")).toInt() != session->userId()) {
        database.rollback();
        fail(QStringLiteral("你不能操作其他读者的借阅记录。"));
        return;
    }
    if (record.value(QStringLiteral("status")).toString() != QStringLiteral("borrowed")) {
        database.rollback();
        fail(QStringLiteral("该记录当前不能提交续借申请，请刷新状态。"));
        return;
    }
    if (record.value(QStringLiteral("renewCount")).toInt() >= maxRenewals) {
        database.rollback();
        fail(QStringLiteral("每条借阅记录最多只能续借 %1 次。").arg(maxRenewals));
        return;
    }

    const QDateTime dueTime = record.value(QStringLiteral("dueTime")).toDateTime();
    if (!dueTime.isValid() || dueTime < QDateTime::currentDateTime()) {
        database.rollback();
        fail(QStringLiteral("该图书已经逾期，不能申请续借，请先归还。"));
        return;
    }

    QSqlQuery updateQuery(database);
    updateQuery.prepare(QStringLiteral(
        "UPDATE borrow_records SET status = 'renew_pending', reject_reason = NULL "
        "WHERE id = :record_id AND status = 'borrowed' AND renew_count < :max_renewals"));
    updateQuery.bindValue(QStringLiteral(":record_id"), recordId);
    updateQuery.bindValue(QStringLiteral(":max_renewals"), maxRenewals);

    if (!updateQuery.exec() || updateQuery.numRowsAffected() != 1) {
        const QString message = updateQuery.lastError().isValid()
                                    ? QStringLiteral("续借申请提交失败：%1").arg(updateQuery.lastError().text())
                                    : QStringLiteral("借阅状态已经发生变化，请刷新后重试。");
        database.rollback();
        fail(message);
        return;
    }

    if (!writeNotification(database,
                           session->userId(),
                           QStringLiteral("renew_submitted"),
                           QStringLiteral("续借申请已提交"),
                           QStringLiteral("《%1》的续借申请已提交，请等待管理员审核。")
                               .arg(record.value(QStringLiteral("bookTitle")).toString()),
                           recordId)) {
        database.rollback();
        return;
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("续借申请保存失败：%1").arg(database.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    succeed(QStringLiteral("《%1》的续借申请已提交。")
                .arg(record.value(QStringLiteral("bookTitle")).toString()));
}

void BorrowService::approveAudit(int recordId)
{
    if (m_busy) {
        return;
    }
    if (!ensureAdmin()) {
        fail(QStringLiteral("当前账号没有借阅审核权限。"));
        return;
    }
    if (recordId <= 0) {
        fail(QStringLiteral("审核记录无效，请刷新后重试。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启审核事务：%1").arg(database.lastError().text()));
        return;
    }

    QVariantMap record;
    if (!loadLockedRecord(database, recordId, record)) {
        database.rollback();
        return;
    }

    const QString status = record.value(QStringLiteral("status")).toString();
    bool approved = false;
    if (status == QStringLiteral("pending")) {
        approved = approveBorrow(database, record);
    } else if (status == QStringLiteral("return_pending")) {
        approved = approveReturn(database, record);
    } else if (status == QStringLiteral("renew_pending")) {
        approved = approveRenew(database, record);
    } else {
        database.rollback();
        fail(QStringLiteral("该申请已经处理，不能重复审核。"));
        return;
    }

    if (!approved) {
        database.rollback();
        return;
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("审核结果保存失败：%1").arg(database.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    const QString title = record.value(QStringLiteral("bookTitle")).toString();
    if (status == QStringLiteral("pending")) {
        succeed(QStringLiteral("已批准《%1》的借阅申请，库存已同步扣减。").arg(title));
    } else if (status == QStringLiteral("return_pending")) {
        succeed(QStringLiteral("已确认《%1》归还，库存已恢复。").arg(title));
    } else {
        succeed(QStringLiteral("已批准《%1》的续借申请，到期时间已按当前规则延长。").arg(title));
    }
}

void BorrowService::rejectAudit(int recordId, const QString &reason)
{
    if (m_busy) {
        return;
    }
    if (!ensureAdmin()) {
        fail(QStringLiteral("当前账号没有借阅审核权限。"));
        return;
    }
    if (recordId <= 0) {
        fail(QStringLiteral("审核记录无效，请刷新后重试。"));
        return;
    }

    const QString normalizedReason = reason.trimmed();
    if (normalizedReason.isEmpty()) {
        fail(QStringLiteral("拒绝申请时必须填写原因。"));
        return;
    }
    if (normalizedReason.size() > 240) {
        fail(QStringLiteral("拒绝原因不能超过 240 个字符。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启审核事务：%1").arg(database.lastError().text()));
        return;
    }

    QVariantMap record;
    if (!loadLockedRecord(database, recordId, record)) {
        database.rollback();
        return;
    }

    const QString status = record.value(QStringLiteral("status")).toString();
    QString nextStatus;
    QString notificationType;
    QString notificationTitle;
    QString operationName;

    if (status == QStringLiteral("pending")) {
        nextStatus = QStringLiteral("rejected");
        notificationType = QStringLiteral("borrow_rejected");
        notificationTitle = QStringLiteral("借阅申请未通过");
        operationName = QStringLiteral("借阅申请");
    } else if (status == QStringLiteral("return_pending")) {
        nextStatus = QStringLiteral("borrowed");
        notificationType = QStringLiteral("return_rejected");
        notificationTitle = QStringLiteral("归还申请未确认");
        operationName = QStringLiteral("归还申请");
    } else if (status == QStringLiteral("renew_pending")) {
        nextStatus = QStringLiteral("borrowed");
        notificationType = QStringLiteral("renew_rejected");
        notificationTitle = QStringLiteral("续借申请未通过");
        operationName = QStringLiteral("续借申请");
    } else {
        database.rollback();
        fail(QStringLiteral("该申请已经处理，不能重复审核。"));
        return;
    }

    QSqlQuery updateQuery(database);
    updateQuery.prepare(QStringLiteral(
        "UPDATE borrow_records SET status = :next_status, reject_reason = :reason, "
        "operator_id = :operator_id WHERE id = :record_id AND status = :old_status"));
    updateQuery.bindValue(QStringLiteral(":next_status"), nextStatus);
    updateQuery.bindValue(QStringLiteral(":reason"), normalizedReason);
    updateQuery.bindValue(QStringLiteral(":operator_id"), SessionManager::instance()->userId());
    updateQuery.bindValue(QStringLiteral(":record_id"), recordId);
    updateQuery.bindValue(QStringLiteral(":old_status"), status);

    if (!updateQuery.exec() || updateQuery.numRowsAffected() != 1) {
        const QString message = updateQuery.lastError().isValid()
                                    ? QStringLiteral("拒绝申请失败：%1").arg(updateQuery.lastError().text())
                                    : QStringLiteral("申请状态已经变化，请刷新后重试。");
        database.rollback();
        fail(message);
        return;
    }

    const QString bookTitle = record.value(QStringLiteral("bookTitle")).toString();
    if (!writeNotification(database,
                           record.value(QStringLiteral("userId")).toInt(),
                           notificationType,
                           notificationTitle,
                           QStringLiteral("《%1》的%2未通过。原因：%3")
                               .arg(bookTitle, operationName, normalizedReason),
                           recordId)) {
        database.rollback();
        return;
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("审核结果保存失败：%1").arg(database.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    succeed(QStringLiteral("已拒绝《%1》的%2。").arg(bookTitle, operationName));
}


void BorrowService::adminConfirmReturn(int recordId)
{
    if (m_busy) {
        return;
    }
    if (!ensureAdmin()) {
        fail(QStringLiteral("当前账号没有确认归还的权限。"));
        return;
    }
    if (recordId <= 0) {
        fail(QStringLiteral("借阅记录无效，请刷新后重试。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启归还事务：%1").arg(database.lastError().text()));
        return;
    }

    QVariantMap record;
    if (!loadLockedRecord(database, recordId, record)) {
        database.rollback();
        return;
    }

    const QString status = record.value(QStringLiteral("status")).toString();
    if (status != QStringLiteral("borrowed")
        && status != QStringLiteral("return_pending")) {
        database.rollback();
        fail(QStringLiteral("该记录当前不能确认归还，请刷新后重试。"));
        return;
    }

    QSqlQuery recordQuery(database);
    recordQuery.prepare(QStringLiteral(
        "UPDATE borrow_records SET status = 'returned', return_time = NOW(), "
        "reject_reason = NULL, operator_id = :operator_id "
        "WHERE id = :record_id AND status = :old_status"));
    recordQuery.bindValue(QStringLiteral(":operator_id"), SessionManager::instance()->userId());
    recordQuery.bindValue(QStringLiteral(":record_id"), recordId);
    recordQuery.bindValue(QStringLiteral(":old_status"), status);

    if (!recordQuery.exec() || recordQuery.numRowsAffected() != 1) {
        const QString message = recordQuery.lastError().isValid()
                                    ? QStringLiteral("归还确认失败：%1").arg(recordQuery.lastError().text())
                                    : QStringLiteral("借阅状态已经变化，请刷新后重试。");
        database.rollback();
        fail(message);
        return;
    }

    QSqlQuery bookQuery(database);
    bookQuery.prepare(QStringLiteral(
        "UPDATE books SET available_count = LEAST(total_count, available_count + 1) "
        "WHERE id = :book_id"));
    bookQuery.bindValue(QStringLiteral(":book_id"), record.value(QStringLiteral("bookId")));

    if (!bookQuery.exec() || bookQuery.numRowsAffected() != 1) {
        const QString message = bookQuery.lastError().isValid()
                                    ? QStringLiteral("馆藏库存恢复失败：%1").arg(bookQuery.lastError().text())
                                    : QStringLiteral("图书库存记录不存在。");
        database.rollback();
        fail(message);
        return;
    }

    const QString bookTitle = record.value(QStringLiteral("bookTitle")).toString();
    if (!writeNotification(database,
                           record.value(QStringLiteral("userId")).toInt(),
                           QStringLiteral("return_approved"),
                           QStringLiteral("图书归还已确认"),
                           QStringLiteral("《%1》已由管理员确认归还，馆藏库存已恢复。")
                               .arg(bookTitle),
                           recordId)) {
        database.rollback();
        return;
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("归还结果保存失败：%1").arg(database.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    succeed(QStringLiteral("已确认《%1》归还，库存已恢复。").arg(bookTitle));
}

bool BorrowService::prepareDatabase(QSqlDatabase &database)
{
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

bool BorrowService::ensureReader() const
{
    SessionManager *session = SessionManager::instance();
    return session && session->loggedIn() && !session->admin();
}

bool BorrowService::ensureAdmin() const
{
    SessionManager *session = SessionManager::instance();
    return session && session->loggedIn() && session->admin();
}

bool BorrowService::loadLockedRecord(QSqlDatabase &database, int recordId, QVariantMap &record)
{
    QSqlQuery query(database);
    query.prepare(QStringLiteral(
        "SELECT br.id, br.user_id, br.book_id, br.status, br.renew_count, br.due_time, "
        "b.title AS book_title, b.status AS book_status, b.available_count, b.total_count "
        "FROM borrow_records br "
        "INNER JOIN books b ON b.id = br.book_id "
        "WHERE br.id = :record_id FOR UPDATE"));
    query.bindValue(QStringLiteral(":record_id"), recordId);

    if (!query.exec()) {
        fail(QStringLiteral("借阅记录读取失败：%1").arg(query.lastError().text()));
        return false;
    }
    if (!query.next()) {
        fail(QStringLiteral("该借阅记录已经不存在。"));
        return false;
    }

    record = {
        {QStringLiteral("recordId"), query.value(QStringLiteral("id"))},
        {QStringLiteral("userId"), query.value(QStringLiteral("user_id"))},
        {QStringLiteral("bookId"), query.value(QStringLiteral("book_id"))},
        {QStringLiteral("status"), query.value(QStringLiteral("status"))},
        {QStringLiteral("renewCount"), query.value(QStringLiteral("renew_count"))},
        {QStringLiteral("dueTime"), query.value(QStringLiteral("due_time"))},
        {QStringLiteral("bookTitle"), query.value(QStringLiteral("book_title"))},
        {QStringLiteral("bookStatus"), query.value(QStringLiteral("book_status"))},
        {QStringLiteral("availableCount"), query.value(QStringLiteral("available_count"))},
        {QStringLiteral("totalCount"), query.value(QStringLiteral("total_count"))}
    };
    return true;
}

bool BorrowService::writeNotification(QSqlDatabase &database,
                                      int userId,
                                      const QString &type,
                                      const QString &title,
                                      const QString &content,
                                      int relatedId)
{
    QSqlQuery query(database);
    query.prepare(QStringLiteral(
        "INSERT INTO notifications (user_id, type, title, content, related_id) "
        "VALUES (:user_id, :type, :title, :content, :related_id)"));
    query.bindValue(QStringLiteral(":user_id"), userId);
    query.bindValue(QStringLiteral(":type"), type);
    query.bindValue(QStringLiteral(":title"), title);
    query.bindValue(QStringLiteral(":content"), content);
    query.bindValue(QStringLiteral(":related_id"), relatedId);

    if (!query.exec()) {
        fail(QStringLiteral("通知写入失败：%1").arg(query.lastError().text()));
        return false;
    }
    return true;
}

bool BorrowService::approveBorrow(QSqlDatabase &database, const QVariantMap &record)
{
    int borrowDays = 30;
    int renewDays = 15;
    int maxRenewals = 1;
    QString rulesError;
    if (!readBorrowRules(database, borrowDays, renewDays, maxRenewals, rulesError)) {
        fail(rulesError);
        return false;
    }

    if (record.value(QStringLiteral("bookStatus")).toString() != QStringLiteral("available")) {
        fail(QStringLiteral("该图书已经下架，不能批准借阅。"));
        return false;
    }
    if (record.value(QStringLiteral("availableCount")).toInt() <= 0) {
        fail(QStringLiteral("该图书当前没有可借库存，不能批准申请。"));
        return false;
    }

    QSqlQuery duplicateQuery(database);
    duplicateQuery.prepare(QStringLiteral(
        "SELECT id FROM borrow_records "
        "WHERE user_id = :user_id AND book_id = :book_id AND id <> :record_id "
        "AND status IN ('pending', 'borrowed', 'return_pending', 'renew_pending') "
        "LIMIT 1 FOR UPDATE"));
    duplicateQuery.bindValue(QStringLiteral(":user_id"), record.value(QStringLiteral("userId")));
    duplicateQuery.bindValue(QStringLiteral(":book_id"), record.value(QStringLiteral("bookId")));
    duplicateQuery.bindValue(QStringLiteral(":record_id"), record.value(QStringLiteral("recordId")));

    if (!duplicateQuery.exec()) {
        fail(QStringLiteral("重复借阅检查失败：%1").arg(duplicateQuery.lastError().text()));
        return false;
    }
    if (duplicateQuery.next()) {
        fail(QStringLiteral("该读者已经申请或正在借阅同一本图书，不能批准重复记录。"));
        return false;
    }

    QSqlQuery recordQuery(database);
    recordQuery.prepare(QStringLiteral(
        "UPDATE borrow_records SET status = 'borrowed', approve_time = NOW(), "
        "borrow_time = NOW(), due_time = :due_time, "
        "return_time = NULL, reject_reason = NULL, operator_id = :operator_id "
        "WHERE id = :record_id AND status = 'pending'"));
    recordQuery.bindValue(QStringLiteral(":due_time"), QDateTime::currentDateTime().addDays(borrowDays));
    recordQuery.bindValue(QStringLiteral(":operator_id"), SessionManager::instance()->userId());
    recordQuery.bindValue(QStringLiteral(":record_id"), record.value(QStringLiteral("recordId")));

    if (!recordQuery.exec() || recordQuery.numRowsAffected() != 1) {
        fail(recordQuery.lastError().isValid()
                 ? QStringLiteral("借阅审批失败：%1").arg(recordQuery.lastError().text())
                 : QStringLiteral("申请状态已经变化，请刷新后重试。"));
        return false;
    }

    QSqlQuery bookQuery(database);
    bookQuery.prepare(QStringLiteral(
        "UPDATE books SET available_count = available_count - 1, "
        "borrow_count = borrow_count + 1 "
        "WHERE id = :book_id AND available_count > 0"));
    bookQuery.bindValue(QStringLiteral(":book_id"), record.value(QStringLiteral("bookId")));

    if (!bookQuery.exec() || bookQuery.numRowsAffected() != 1) {
        fail(bookQuery.lastError().isValid()
                 ? QStringLiteral("馆藏库存更新失败：%1").arg(bookQuery.lastError().text())
                 : QStringLiteral("馆藏库存不足，无法批准借阅。"));
        return false;
    }

    return writeNotification(database,
                             record.value(QStringLiteral("userId")).toInt(),
                             QStringLiteral("borrow_approved"),
                             QStringLiteral("借阅申请已通过"),
                             QStringLiteral("《%1》的借阅申请已通过，借期 %2 天。")
                                 .arg(record.value(QStringLiteral("bookTitle")).toString())
                                 .arg(borrowDays),
                             record.value(QStringLiteral("recordId")).toInt());
}

bool BorrowService::approveReturn(QSqlDatabase &database, const QVariantMap &record)
{
    QSqlQuery recordQuery(database);
    recordQuery.prepare(QStringLiteral(
        "UPDATE borrow_records SET status = 'returned', return_time = NOW(), "
        "reject_reason = NULL, operator_id = :operator_id "
        "WHERE id = :record_id AND status = 'return_pending'"));
    recordQuery.bindValue(QStringLiteral(":operator_id"), SessionManager::instance()->userId());
    recordQuery.bindValue(QStringLiteral(":record_id"), record.value(QStringLiteral("recordId")));

    if (!recordQuery.exec() || recordQuery.numRowsAffected() != 1) {
        fail(recordQuery.lastError().isValid()
                 ? QStringLiteral("归还确认失败：%1").arg(recordQuery.lastError().text())
                 : QStringLiteral("归还申请状态已经变化，请刷新后重试。"));
        return false;
    }

    QSqlQuery bookQuery(database);
    bookQuery.prepare(QStringLiteral(
        "UPDATE books SET available_count = LEAST(total_count, available_count + 1) "
        "WHERE id = :book_id"));
    bookQuery.bindValue(QStringLiteral(":book_id"), record.value(QStringLiteral("bookId")));

    if (!bookQuery.exec() || bookQuery.numRowsAffected() != 1) {
        fail(bookQuery.lastError().isValid()
                 ? QStringLiteral("馆藏库存恢复失败：%1").arg(bookQuery.lastError().text())
                 : QStringLiteral("图书库存记录不存在。"));
        return false;
    }

    return writeNotification(database,
                             record.value(QStringLiteral("userId")).toInt(),
                             QStringLiteral("return_approved"),
                             QStringLiteral("图书归还已确认"),
                             QStringLiteral("《%1》已确认归还，感谢按时还书。")
                                 .arg(record.value(QStringLiteral("bookTitle")).toString()),
                             record.value(QStringLiteral("recordId")).toInt());
}

bool BorrowService::approveRenew(QSqlDatabase &database, const QVariantMap &record)
{
    int borrowDays = 30;
    int renewDays = 15;
    int maxRenewals = 1;
    QString rulesError;
    if (!readBorrowRules(database, borrowDays, renewDays, maxRenewals, rulesError)) {
        fail(rulesError);
        return false;
    }

    if (record.value(QStringLiteral("renewCount")).toInt() >= maxRenewals) {
        fail(QStringLiteral("该借阅记录已经达到 %1 次续借上限。").arg(maxRenewals));
        return false;
    }

    const QDateTime dueTime = record.value(QStringLiteral("dueTime")).toDateTime();
    if (!dueTime.isValid() || dueTime < QDateTime::currentDateTime()) {
        fail(QStringLiteral("该图书已经逾期，不能批准续借。"));
        return false;
    }

    QSqlQuery recordQuery(database);
    recordQuery.prepare(QStringLiteral(
        "UPDATE borrow_records SET status = 'borrowed', "
        "due_time = :due_time, renew_count = renew_count + 1, "
        "reject_reason = NULL, operator_id = :operator_id "
        "WHERE id = :record_id AND status = 'renew_pending' "
        "AND renew_count < :max_renewals"));
    recordQuery.bindValue(QStringLiteral(":due_time"), dueTime.addDays(renewDays));
    recordQuery.bindValue(QStringLiteral(":operator_id"), SessionManager::instance()->userId());
    recordQuery.bindValue(QStringLiteral(":record_id"), record.value(QStringLiteral("recordId")));
    recordQuery.bindValue(QStringLiteral(":max_renewals"), maxRenewals);

    if (!recordQuery.exec() || recordQuery.numRowsAffected() != 1) {
        fail(recordQuery.lastError().isValid()
                 ? QStringLiteral("续借审批失败：%1").arg(recordQuery.lastError().text())
                 : QStringLiteral("续借申请状态已经变化，请刷新后重试。"));
        return false;
    }

    return writeNotification(database,
                             record.value(QStringLiteral("userId")).toInt(),
                             QStringLiteral("renew_approved"),
                             QStringLiteral("续借申请已通过"),
                             QStringLiteral("《%1》的续借申请已通过，到期时间延长 %2 天。")
                                 .arg(record.value(QStringLiteral("bookTitle")).toString())
                                 .arg(renewDays),
                             record.value(QStringLiteral("recordId")).toInt());
}

void BorrowService::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void BorrowService::setLastError(const QString &message)
{
    if (m_lastError == message) {
        return;
    }
    m_lastError = message;
    emit lastErrorChanged();
}

void BorrowService::fail(const QString &message)
{
    setLastError(message);
    setBusy(false);
    emit actionFailed(message);
}

void BorrowService::succeed(const QString &message)
{
    setLastError(QString());
    setBusy(false);
    emit actionSucceeded(message);
}
