#include "ReservationService.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>

ReservationService::ReservationService(QObject *parent)
    : QObject(parent)
{
}

bool ReservationService::busy() const
{
    return m_busy;
}

QString ReservationService::lastError() const
{
    return m_lastError;
}

QVariantList ReservationService::mineReservations() const
{
    return m_mineReservations;
}

QVariantList ReservationService::adminReservations() const
{
    return m_adminReservations;
}

QVariantMap ReservationService::rules() const
{
    return m_rules;
}

int ReservationService::mineActiveCount() const
{
    return m_mineActiveCount;
}

int ReservationService::adminWaitingCount() const
{
    return m_adminWaitingCount;
}

int ReservationService::adminReadyCount() const
{
    return m_adminReadyCount;
}

void ReservationService::refreshMine()
{
    if (m_busy || !ensureReader()) {
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }
    if (!expireOverdueReservations(database)
        || !loadRules(database)
        || !loadMineData(database)) {
        fail(m_lastError.isEmpty() ? QStringLiteral("预约数据加载失败。") : m_lastError);
        return;
    }

    setBusy(false);
    emit rulesChanged();
    emit reservationsChanged();
}

void ReservationService::refreshAdmin(const QString &statusFilter, const QString &searchText)
{
    if (m_busy || !ensureAdmin()) {
        return;
    }

    static const QStringList allowedFilters = {
        QStringLiteral("all"),
        QStringLiteral("active"),
        QStringLiteral("waiting"),
        QStringLiteral("notified"),
        QStringLiteral("history")
    };
    m_adminStatusFilter = allowedFilters.contains(statusFilter)
                              ? statusFilter
                              : QStringLiteral("active");
    m_adminSearchText = searchText.trimmed();

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }
    if (!expireOverdueReservations(database)
        || !loadRules(database)
        || !loadAdminData(database)) {
        fail(m_lastError.isEmpty() ? QStringLiteral("预约管理数据加载失败。") : m_lastError);
        return;
    }

    setBusy(false);
    emit rulesChanged();
    emit reservationsChanged();
}

void ReservationService::requestReservation(int bookId)
{
    if (m_busy || !ensureReader()) {
        return;
    }
    if (bookId <= 0) {
        fail(QStringLiteral("图书信息无效，请刷新后重试。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启预约事务：%1").arg(database.lastError().text()));
        return;
    }

    if (!expireOverdueReservations(database) || !loadRules(database)) {
        database.rollback();
        fail(m_lastError);
        return;
    }

    SessionManager *session = SessionManager::instance();
    QSqlQuery userQuery(database);
    userQuery.prepare(QStringLiteral(
        "SELECT status, credit_score FROM users "
        "WHERE id = :user_id AND role = 'reader' FOR UPDATE"));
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
        fail(QStringLiteral("当前账号已被禁用，不能预约图书。"));
        return;
    }

    const int creditScore = userQuery.value(QStringLiteral("credit_score")).toInt();
    const int minCreditScore = m_rules.value(QStringLiteral("minCreditScore"), 60).toInt();
    if (creditScore < minCreditScore) {
        database.rollback();
        fail(QStringLiteral("当前信用分为 %1，低于预约要求的 %2 分。")
                 .arg(creditScore)
                 .arg(minCreditScore));
        return;
    }

    QSqlQuery bookQuery(database);
    bookQuery.prepare(QStringLiteral(
        "SELECT title, status, available_count FROM books "
        "WHERE id = :book_id AND is_deleted = 0 FOR UPDATE"));
    bookQuery.bindValue(QStringLiteral(":book_id"), bookId);
    if (!bookQuery.exec() || !bookQuery.next()) {
        const QString message = bookQuery.lastError().isValid()
                                    ? QStringLiteral("图书信息读取失败：%1").arg(bookQuery.lastError().text())
                                    : QStringLiteral("该图书已经不存在。");
        database.rollback();
        fail(message);
        return;
    }

    const QString bookTitle = bookQuery.value(QStringLiteral("title")).toString();
    if (bookQuery.value(QStringLiteral("status")).toString() != QStringLiteral("available")) {
        database.rollback();
        fail(QStringLiteral("《%1》当前已下架，不能预约。").arg(bookTitle));
        return;
    }
    if (bookQuery.value(QStringLiteral("available_count")).toInt() > 0) {
        database.rollback();
        fail(QStringLiteral("《%1》已有可借库存，请直接提交借阅申请。").arg(bookTitle));
        return;
    }

    QSqlQuery borrowQuery(database);
    borrowQuery.prepare(QStringLiteral(
        "SELECT id FROM borrow_records "
        "WHERE user_id = :user_id AND book_id = :book_id "
        "AND status IN ('pending','borrowed','return_pending','renew_pending') "
        "LIMIT 1 FOR UPDATE"));
    borrowQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    borrowQuery.bindValue(QStringLiteral(":book_id"), bookId);
    if (!borrowQuery.exec()) {
        const QString message = QStringLiteral("借阅状态检查失败：%1").arg(borrowQuery.lastError().text());
        database.rollback();
        fail(message);
        return;
    }
    if (borrowQuery.next()) {
        database.rollback();
        fail(QStringLiteral("你已经申请或正在借阅《%1》，不能重复预约。").arg(bookTitle));
        return;
    }

    QSqlQuery duplicateQuery(database);
    duplicateQuery.prepare(QStringLiteral(
        "SELECT id FROM book_reservations "
        "WHERE user_id = :user_id AND book_id = :book_id "
        "AND status IN ('waiting','notified') LIMIT 1 FOR UPDATE"));
    duplicateQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    duplicateQuery.bindValue(QStringLiteral(":book_id"), bookId);
    if (!duplicateQuery.exec()) {
        const QString message = QStringLiteral("预约状态检查失败：%1。请检查预约与借阅规则数据库迁移。")
                                    .arg(duplicateQuery.lastError().text());
        database.rollback();
        fail(message);
        return;
    }
    if (duplicateQuery.next()) {
        database.rollback();
        fail(QStringLiteral("你已经预约了《%1》，无需重复提交。").arg(bookTitle));
        return;
    }

    QSqlQuery insertQuery(database);
    insertQuery.prepare(QStringLiteral(
        "INSERT INTO book_reservations (user_id, book_id, status) "
        "VALUES (:user_id, :book_id, 'waiting')"));
    insertQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    insertQuery.bindValue(QStringLiteral(":book_id"), bookId);
    if (!insertQuery.exec()) {
        const QString message = QStringLiteral("预约提交失败：%1").arg(insertQuery.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    const int reservationId = insertQuery.lastInsertId().toInt();
    if (!writeNotification(database,
                           session->userId(),
                           QStringLiteral("reservation_submitted"),
                           QStringLiteral("图书预约已提交"),
                           QStringLiteral("你已加入《%1》的预约队列，可在预约中心查看进度。")
                               .arg(bookTitle),
                           reservationId)) {
        database.rollback();
        return;
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("预约保存失败：%1").arg(database.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    if (!loadMineData(database)) {
        fail(m_lastError);
        return;
    }
    setBusy(false);
    emit rulesChanged();
    emit reservationsChanged();
    succeed(QStringLiteral("《%1》已加入预约队列。").arg(bookTitle));
}

void ReservationService::cancelReservation(int reservationId)
{
    if (m_busy || !ensureReader()) {
        return;
    }
    if (reservationId <= 0) {
        fail(QStringLiteral("预约记录无效，请刷新后重试。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }

    SessionManager *session = SessionManager::instance();
    QSqlQuery query(database);
    query.prepare(QStringLiteral(
        "UPDATE book_reservations SET status = 'cancelled', cancelled_at = NOW(), "
        "cancel_reason = '读者主动取消' "
        "WHERE id = :reservation_id AND user_id = :user_id "
        "AND status IN ('waiting','notified')"));
    query.bindValue(QStringLiteral(":reservation_id"), reservationId);
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!query.exec()) {
        fail(QStringLiteral("取消预约失败：%1").arg(query.lastError().text()));
        return;
    }
    if (query.numRowsAffected() != 1) {
        fail(QStringLiteral("预约状态已经变化，请刷新后重试。"));
        return;
    }

    if (!loadMineData(database)) {
        fail(m_lastError);
        return;
    }
    setBusy(false);
    emit reservationsChanged();
    succeed(QStringLiteral("预约已取消。"));
}

void ReservationService::convertToBorrow(int reservationId)
{
    if (m_busy || !ensureReader()) {
        return;
    }
    if (reservationId <= 0) {
        fail(QStringLiteral("预约记录无效，请刷新后重试。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启转借阅事务：%1").arg(database.lastError().text()));
        return;
    }

    SessionManager *session = SessionManager::instance();
    QSqlQuery reservationQuery(database);
    reservationQuery.prepare(QStringLiteral(
        "SELECT r.book_id, r.status, r.expires_at, b.title, b.available_count, b.status AS book_status "
        "FROM book_reservations r JOIN books b ON b.id = r.book_id "
        "WHERE r.id = :reservation_id AND r.user_id = :user_id FOR UPDATE"));
    reservationQuery.bindValue(QStringLiteral(":reservation_id"), reservationId);
    reservationQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!reservationQuery.exec() || !reservationQuery.next()) {
        const QString message = reservationQuery.lastError().isValid()
                                    ? QStringLiteral("预约信息读取失败：%1").arg(reservationQuery.lastError().text())
                                    : QStringLiteral("预约记录不存在。");
        database.rollback();
        fail(message);
        return;
    }

    const int bookId = reservationQuery.value(QStringLiteral("book_id")).toInt();
    const QString bookTitle = reservationQuery.value(QStringLiteral("title")).toString();
    if (reservationQuery.value(QStringLiteral("status")).toString() != QStringLiteral("notified")) {
        database.rollback();
        fail(QStringLiteral("该预约尚未到书，暂时不能转为借阅申请。"));
        return;
    }
    const QDateTime expiresAt = reservationQuery.value(QStringLiteral("expires_at")).toDateTime();
    if (expiresAt.isValid() && expiresAt < QDateTime::currentDateTime()) {
        QSqlQuery expireQuery(database);
        expireQuery.prepare(QStringLiteral(
            "UPDATE book_reservations SET status = 'expired' WHERE id = :reservation_id"));
        expireQuery.bindValue(QStringLiteral(":reservation_id"), reservationId);
        expireQuery.exec();
        database.commit();
        fail(QStringLiteral("该预约取书期限已过，请重新预约。"));
        return;
    }
    if (reservationQuery.value(QStringLiteral("book_status")).toString() != QStringLiteral("available")
        || reservationQuery.value(QStringLiteral("available_count")).toInt() <= 0) {
        database.rollback();
        fail(QStringLiteral("《%1》当前库存尚未恢复，请稍后刷新。").arg(bookTitle));
        return;
    }

    QSqlQuery duplicateQuery(database);
    duplicateQuery.prepare(QStringLiteral(
        "SELECT id FROM borrow_records "
        "WHERE user_id = :user_id AND book_id = :book_id "
        "AND status IN ('pending','borrowed','return_pending','renew_pending') "
        "LIMIT 1 FOR UPDATE"));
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
        fail(QStringLiteral("你已经申请或正在借阅《%1》。").arg(bookTitle));
        return;
    }

    QSqlQuery borrowQuery(database);
    borrowQuery.prepare(QStringLiteral(
        "INSERT INTO borrow_records (user_id, book_id, status) "
        "VALUES (:user_id, :book_id, 'pending')"));
    borrowQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    borrowQuery.bindValue(QStringLiteral(":book_id"), bookId);
    if (!borrowQuery.exec()) {
        const QString message = QStringLiteral("借阅申请创建失败：%1").arg(borrowQuery.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    const int borrowRecordId = borrowQuery.lastInsertId().toInt();
    QSqlQuery finishQuery(database);
    finishQuery.prepare(QStringLiteral(
        "UPDATE book_reservations SET status = 'completed', completed_at = NOW(), "
        "borrow_record_id = :borrow_record_id "
        "WHERE id = :reservation_id AND status = 'notified'"));
    finishQuery.bindValue(QStringLiteral(":borrow_record_id"), borrowRecordId);
    finishQuery.bindValue(QStringLiteral(":reservation_id"), reservationId);
    if (!finishQuery.exec() || finishQuery.numRowsAffected() != 1) {
        const QString message = finishQuery.lastError().isValid()
                                    ? QStringLiteral("预约状态更新失败：%1").arg(finishQuery.lastError().text())
                                    : QStringLiteral("预约状态已经变化，请刷新后重试。");
        database.rollback();
        fail(message);
        return;
    }

    if (!writeNotification(database,
                           session->userId(),
                           QStringLiteral("reservation_converted"),
                           QStringLiteral("已转为借阅申请"),
                           QStringLiteral("《%1》的预约已转为借阅申请，请等待管理员审核。")
                               .arg(bookTitle),
                           borrowRecordId)) {
        database.rollback();
        return;
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("借阅申请保存失败：%1").arg(database.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    if (!loadMineData(database)) {
        fail(m_lastError);
        return;
    }
    setBusy(false);
    emit reservationsChanged();
    succeed(QStringLiteral("《%1》已转为借阅申请。").arg(bookTitle));
}

void ReservationService::adminMarkReady(int reservationId)
{
    if (m_busy || !ensureAdmin()) {
        return;
    }
    if (reservationId <= 0) {
        fail(QStringLiteral("预约记录无效，请刷新后重试。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启预约处理事务：%1").arg(database.lastError().text()));
        return;
    }
    if (!loadRules(database)) {
        database.rollback();
        fail(m_lastError);
        return;
    }

    QSqlQuery query(database);
    query.prepare(QStringLiteral(
        "SELECT r.user_id, r.book_id, r.status, b.title, b.available_count "
        "FROM book_reservations r JOIN books b ON b.id = r.book_id "
        "WHERE r.id = :reservation_id FOR UPDATE"));
    query.bindValue(QStringLiteral(":reservation_id"), reservationId);
    if (!query.exec() || !query.next()) {
        const QString message = query.lastError().isValid()
                                    ? QStringLiteral("预约信息读取失败：%1").arg(query.lastError().text())
                                    : QStringLiteral("预约记录不存在。");
        database.rollback();
        fail(message);
        return;
    }

    if (query.value(QStringLiteral("status")).toString() != QStringLiteral("waiting")) {
        database.rollback();
        fail(QStringLiteral("该预约已经处理，不能重复通知。"));
        return;
    }

    const int userId = query.value(QStringLiteral("user_id")).toInt();
    const int bookId = query.value(QStringLiteral("book_id")).toInt();
    const QString bookTitle = query.value(QStringLiteral("title")).toString();
    const int availableCount = query.value(QStringLiteral("available_count")).toInt();
    if (availableCount <= 0) {
        database.rollback();
        fail(QStringLiteral("《%1》当前仍无可借库存，不能发送到书通知。").arg(bookTitle));
        return;
    }

    QSqlQuery notifiedQuery(database);
    notifiedQuery.prepare(QStringLiteral(
        "SELECT COUNT(*) AS total FROM book_reservations "
        "WHERE book_id = :book_id AND status = 'notified'"));
    notifiedQuery.bindValue(QStringLiteral(":book_id"), bookId);
    if (!notifiedQuery.exec() || !notifiedQuery.next()) {
        const QString message = QStringLiteral("到书名额检查失败：%1").arg(notifiedQuery.lastError().text());
        database.rollback();
        fail(message);
        return;
    }
    if (notifiedQuery.value(QStringLiteral("total")).toInt() >= availableCount) {
        database.rollback();
        fail(QStringLiteral("当前可借库存已经全部分配给其他预约，请等待新的库存。"));
        return;
    }

    const int pickupDays = m_rules.value(QStringLiteral("pickupDays"), 2).toInt();
    const QDateTime expiresAt = QDateTime::currentDateTime().addDays(pickupDays);

    QSqlQuery updateQuery(database);
    updateQuery.prepare(QStringLiteral(
        "UPDATE book_reservations SET status = 'notified', notified_at = NOW(), "
        "expires_at = :expires_at, operator_id = :operator_id "
        "WHERE id = :reservation_id AND status = 'waiting'"));
    updateQuery.bindValue(QStringLiteral(":expires_at"), expiresAt);
    updateQuery.bindValue(QStringLiteral(":operator_id"), SessionManager::instance()->userId());
    updateQuery.bindValue(QStringLiteral(":reservation_id"), reservationId);
    if (!updateQuery.exec() || updateQuery.numRowsAffected() != 1) {
        const QString message = updateQuery.lastError().isValid()
                                    ? QStringLiteral("到书通知处理失败：%1").arg(updateQuery.lastError().text())
                                    : QStringLiteral("预约状态已经变化，请刷新后重试。");
        database.rollback();
        fail(message);
        return;
    }

    if (!writeNotification(database,
                           userId,
                           QStringLiteral("reservation_ready"),
                           QStringLiteral("预约图书已到馆"),
                           QStringLiteral("《%1》已有可借库存，请在 %2 天内前往预约中心转为借阅申请。")
                               .arg(bookTitle)
                               .arg(pickupDays),
                           reservationId)) {
        database.rollback();
        return;
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("预约处理结果保存失败：%1").arg(database.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    if (!loadAdminData(database)) {
        fail(m_lastError);
        return;
    }
    setBusy(false);
    emit rulesChanged();
    emit reservationsChanged();
    succeed(QStringLiteral("已向读者发送《%1》的到书通知。").arg(bookTitle));
}

void ReservationService::adminCancel(int reservationId, const QString &reason)
{
    if (m_busy || !ensureAdmin()) {
        return;
    }
    if (reservationId <= 0) {
        fail(QStringLiteral("预约记录无效，请刷新后重试。"));
        return;
    }

    QString normalizedReason = reason.trimmed();
    if (normalizedReason.isEmpty()) {
        normalizedReason = QStringLiteral("管理员取消预约");
    }
    if (normalizedReason.size() > 240) {
        fail(QStringLiteral("取消原因不能超过 240 个字符。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启取消预约事务：%1").arg(database.lastError().text()));
        return;
    }

    QSqlQuery selectQuery(database);
    selectQuery.prepare(QStringLiteral(
        "SELECT r.user_id, r.status, b.title FROM book_reservations r "
        "JOIN books b ON b.id = r.book_id WHERE r.id = :reservation_id FOR UPDATE"));
    selectQuery.bindValue(QStringLiteral(":reservation_id"), reservationId);
    if (!selectQuery.exec() || !selectQuery.next()) {
        const QString message = selectQuery.lastError().isValid()
                                    ? QStringLiteral("预约信息读取失败：%1").arg(selectQuery.lastError().text())
                                    : QStringLiteral("预约记录不存在。");
        database.rollback();
        fail(message);
        return;
    }
    if (selectQuery.value(QStringLiteral("status")).toString() != QStringLiteral("waiting")
        && selectQuery.value(QStringLiteral("status")).toString() != QStringLiteral("notified")) {
        database.rollback();
        fail(QStringLiteral("该预约已经结束，不能再次取消。"));
        return;
    }

    const int userId = selectQuery.value(QStringLiteral("user_id")).toInt();
    const QString bookTitle = selectQuery.value(QStringLiteral("title")).toString();

    QSqlQuery updateQuery(database);
    updateQuery.prepare(QStringLiteral(
        "UPDATE book_reservations SET status = 'cancelled', cancelled_at = NOW(), "
        "cancel_reason = :reason, operator_id = :operator_id "
        "WHERE id = :reservation_id AND status IN ('waiting','notified')"));
    updateQuery.bindValue(QStringLiteral(":reason"), normalizedReason);
    updateQuery.bindValue(QStringLiteral(":operator_id"), SessionManager::instance()->userId());
    updateQuery.bindValue(QStringLiteral(":reservation_id"), reservationId);
    if (!updateQuery.exec() || updateQuery.numRowsAffected() != 1) {
        const QString message = updateQuery.lastError().isValid()
                                    ? QStringLiteral("取消预约失败：%1").arg(updateQuery.lastError().text())
                                    : QStringLiteral("预约状态已经变化，请刷新后重试。");
        database.rollback();
        fail(message);
        return;
    }

    if (!writeNotification(database,
                           userId,
                           QStringLiteral("reservation_cancelled"),
                           QStringLiteral("预约已取消"),
                           QStringLiteral("《%1》的预约已由管理员取消。原因：%2")
                               .arg(bookTitle, normalizedReason),
                           reservationId)) {
        database.rollback();
        return;
    }

    if (!database.commit()) {
        const QString message = QStringLiteral("取消预约结果保存失败：%1").arg(database.lastError().text());
        database.rollback();
        fail(message);
        return;
    }

    if (!loadAdminData(database)) {
        fail(m_lastError);
        return;
    }
    setBusy(false);
    emit reservationsChanged();
    succeed(QStringLiteral("《%1》的预约已取消。").arg(bookTitle));
}

void ReservationService::saveRules(int maxActiveBorrows,
                                    int borrowDays,
                                    int renewDays,
                                    int maxRenewals,
                                    int pickupDays,
                                    int minCreditScore)
{
    if (m_busy || !ensureAdmin()) {
        return;
    }

    if (maxActiveBorrows < 1 || maxActiveBorrows > 20
        || borrowDays < 1 || borrowDays > 180
        || renewDays < 1 || renewDays > 90
        || maxRenewals < 0 || maxRenewals > 5
        || pickupDays < 1 || pickupDays > 14
        || minCreditScore < 0 || minCreditScore > 100) {
        fail(QStringLiteral("借阅规则参数超出允许范围，请检查后重试。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }

    QSqlQuery query(database);
    query.prepare(QStringLiteral(
        "UPDATE borrow_rules SET max_active_borrows = :max_active_borrows, "
        "borrow_days = :borrow_days, renew_days = :renew_days, "
        "max_renewals = :max_renewals, pickup_days = :pickup_days, "
        "min_credit_score = :min_credit_score, updated_by = :updated_by "
        "WHERE id = 1"));
    query.bindValue(QStringLiteral(":max_active_borrows"), maxActiveBorrows);
    query.bindValue(QStringLiteral(":borrow_days"), borrowDays);
    query.bindValue(QStringLiteral(":renew_days"), renewDays);
    query.bindValue(QStringLiteral(":max_renewals"), maxRenewals);
    query.bindValue(QStringLiteral(":pickup_days"), pickupDays);
    query.bindValue(QStringLiteral(":min_credit_score"), minCreditScore);
    query.bindValue(QStringLiteral(":updated_by"), SessionManager::instance()->userId());
    if (!query.exec()) {
        fail(QStringLiteral("借阅规则保存失败：%1。请检查预约与借阅规则数据库迁移。")
                 .arg(query.lastError().text()));
        return;
    }

    if (!loadRules(database)) {
        fail(m_lastError);
        return;
    }
    setBusy(false);
    emit rulesChanged();
    succeed(QStringLiteral("借阅与预约规则已保存。"));
}

bool ReservationService::prepareDatabase(QSqlDatabase &database)
{
    DatabaseManager *manager = DatabaseManager::instance();
    if (!manager || !manager->connectToDatabase()) {
        fail(manager ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                     : QStringLiteral("数据库服务尚未初始化。"));
        return false;
    }
    database = manager->database();
    return true;
}

bool ReservationService::ensureReader()
{
    SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn()) {
        fail(QStringLiteral("请先登录后再使用预约中心。"));
        return false;
    }
    if (session->admin()) {
        fail(QStringLiteral("管理员账号不能提交读者预约。"));
        return false;
    }
    return true;
}

bool ReservationService::ensureAdmin()
{
    SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn() || !session->admin()) {
        fail(QStringLiteral("当前账号没有预约管理权限。"));
        return false;
    }
    return true;
}

bool ReservationService::expireOverdueReservations(QSqlDatabase &database)
{
    QSqlQuery query(database);
    if (!query.exec(QStringLiteral(
            "UPDATE book_reservations SET status = 'expired' "
            "WHERE status = 'notified' AND expires_at IS NOT NULL AND expires_at < NOW()"))) {
        setLastError(QStringLiteral("预约到期状态更新失败：%1。请检查预约与借阅规则数据库迁移。")
                         .arg(query.lastError().text()));
        return false;
    }
    return true;
}

bool ReservationService::loadRules(QSqlDatabase &database)
{
    QSqlQuery query(database);
    query.prepare(QStringLiteral(
        "SELECT max_active_borrows, borrow_days, renew_days, max_renewals, "
        "pickup_days, min_credit_score, updated_at FROM borrow_rules WHERE id = 1"));
    if (!query.exec() || !query.next()) {
        setLastError(query.lastError().isValid()
                         ? QStringLiteral("借阅规则读取失败：%1。请检查预约与借阅规则数据库迁移。")
                               .arg(query.lastError().text())
                         : QStringLiteral("借阅规则尚未初始化，请执行预约与借阅规则数据库迁移。"));
        return false;
    }

    m_rules = {
        {QStringLiteral("maxActiveBorrows"), query.value(QStringLiteral("max_active_borrows"))},
        {QStringLiteral("borrowDays"), query.value(QStringLiteral("borrow_days"))},
        {QStringLiteral("renewDays"), query.value(QStringLiteral("renew_days"))},
        {QStringLiteral("maxRenewals"), query.value(QStringLiteral("max_renewals"))},
        {QStringLiteral("pickupDays"), query.value(QStringLiteral("pickup_days"))},
        {QStringLiteral("minCreditScore"), query.value(QStringLiteral("min_credit_score"))},
        {QStringLiteral("updatedAt"), query.value(QStringLiteral("updated_at")).toDateTime().toString(QStringLiteral("yyyy-MM-dd hh:mm"))}
    };
    return true;
}

bool ReservationService::loadMineData(QSqlDatabase &database)
{
    SessionManager *session = SessionManager::instance();
    QSqlQuery query(database);
    query.prepare(QStringLiteral(
        "SELECT r.id, r.user_id, r.book_id, r.status, r.created_at, r.notified_at, "
        "r.expires_at, r.completed_at, r.cancelled_at, r.cancel_reason, "
        "b.title, b.author, b.cover_path, b.location, b.available_count, b.total_count, "
        "CASE WHEN r.status = 'waiting' THEN ("
        "    SELECT COUNT(*) FROM book_reservations q "
        "    WHERE q.book_id = r.book_id AND q.status = 'waiting' "
        "      AND (q.created_at < r.created_at OR (q.created_at = r.created_at AND q.id <= r.id))"
        ") ELSE 0 END AS queue_position "
        "FROM book_reservations r JOIN books b ON b.id = r.book_id "
        "WHERE r.user_id = :user_id "
        "ORDER BY CASE r.status WHEN 'notified' THEN 0 WHEN 'waiting' THEN 1 ELSE 2 END, "
        "r.created_at DESC, r.id DESC"));
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!query.exec()) {
        setLastError(QStringLiteral("我的预约加载失败：%1。请检查预约与借阅规则数据库迁移。")
                         .arg(query.lastError().text()));
        return false;
    }

    QVariantList items;
    int activeCount = 0;
    while (query.next()) {
        const QString status = query.value(QStringLiteral("status")).toString();
        if (status == QStringLiteral("waiting") || status == QStringLiteral("notified")) {
            ++activeCount;
        }
        items.append(reservationMapFromQuery(query, false));
    }

    m_mineReservations = items;
    m_mineActiveCount = activeCount;
    return true;
}

bool ReservationService::loadAdminData(QSqlDatabase &database)
{
    QStringList conditions;
    if (m_adminStatusFilter == QStringLiteral("active")) {
        conditions << QStringLiteral("r.status IN ('waiting','notified')");
    } else if (m_adminStatusFilter == QStringLiteral("waiting")) {
        conditions << QStringLiteral("r.status = 'waiting'");
    } else if (m_adminStatusFilter == QStringLiteral("notified")) {
        conditions << QStringLiteral("r.status = 'notified'");
    } else if (m_adminStatusFilter == QStringLiteral("history")) {
        conditions << QStringLiteral("r.status IN ('completed','cancelled','expired')");
    }
    if (!m_adminSearchText.isEmpty()) {
        conditions << QStringLiteral(
            "(u.name LIKE :search_name OR u.account LIKE :search_account "
            "OR b.title LIKE :search_title OR b.author LIKE :search_author)");
    }
    if (conditions.isEmpty()) {
        conditions << QStringLiteral("1 = 1");
    }

    const QString statement = QStringLiteral(
        "SELECT r.id, r.user_id, r.book_id, r.status, r.created_at, r.notified_at, "
        "r.expires_at, r.completed_at, r.cancelled_at, r.cancel_reason, "
        "u.name AS user_name, u.account AS user_account, u.credit_score, "
        "b.title, b.author, b.cover_path, b.location, b.available_count, b.total_count, "
        "CASE WHEN r.status = 'waiting' THEN ("
        "    SELECT COUNT(*) FROM book_reservations q "
        "    WHERE q.book_id = r.book_id AND q.status = 'waiting' "
        "      AND (q.created_at < r.created_at OR (q.created_at = r.created_at AND q.id <= r.id))"
        ") ELSE 0 END AS queue_position "
        "FROM book_reservations r "
        "JOIN users u ON u.id = r.user_id "
        "JOIN books b ON b.id = r.book_id "
        "WHERE %1 "
        "ORDER BY CASE r.status WHEN 'notified' THEN 0 WHEN 'waiting' THEN 1 ELSE 2 END, "
        "r.created_at ASC, r.id ASC")
                                  .arg(conditions.join(QStringLiteral(" AND ")));

    QSqlQuery query(database);
    query.prepare(statement);
    if (!m_adminSearchText.isEmpty()) {
        const QString pattern = QStringLiteral("%") + m_adminSearchText + QStringLiteral("%");
        query.bindValue(QStringLiteral(":search_name"), pattern);
        query.bindValue(QStringLiteral(":search_account"), pattern);
        query.bindValue(QStringLiteral(":search_title"), pattern);
        query.bindValue(QStringLiteral(":search_author"), pattern);
    }
    if (!query.exec()) {
        setLastError(QStringLiteral("预约队列加载失败：%1。请检查预约与借阅规则数据库迁移。")
                         .arg(query.lastError().text()));
        return false;
    }

    QVariantList items;
    int waitingCount = 0;
    int readyCount = 0;
    while (query.next()) {
        const QString status = query.value(QStringLiteral("status")).toString();
        if (status == QStringLiteral("waiting")) {
            ++waitingCount;
        } else if (status == QStringLiteral("notified")) {
            ++readyCount;
        }
        items.append(reservationMapFromQuery(query, true));
    }

    m_adminReservations = items;
    m_adminWaitingCount = waitingCount;
    m_adminReadyCount = readyCount;
    return true;
}

bool ReservationService::writeNotification(QSqlDatabase &database,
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

QVariantMap ReservationService::reservationMapFromQuery(const QSqlQuery &query, bool adminMode) const
{
    const QString status = query.value(QStringLiteral("status")).toString();
    QVariantMap item = {
        {QStringLiteral("reservationId"), query.value(QStringLiteral("id"))},
        {QStringLiteral("bookId"), query.value(QStringLiteral("book_id"))},
        {QStringLiteral("title"), query.value(QStringLiteral("title"))},
        {QStringLiteral("author"), query.value(QStringLiteral("author"))},
        {QStringLiteral("coverPath"), normalizeCoverPath(query.value(QStringLiteral("cover_path")).toString())},
        {QStringLiteral("location"), query.value(QStringLiteral("location"))},
        {QStringLiteral("availableCount"), query.value(QStringLiteral("available_count"))},
        {QStringLiteral("totalCount"), query.value(QStringLiteral("total_count"))},
        {QStringLiteral("status"), status},
        {QStringLiteral("statusText"), statusText(status)},
        {QStringLiteral("statusTone"), statusTone(status)},
        {QStringLiteral("queuePosition"), query.value(QStringLiteral("queue_position"))},
        {QStringLiteral("createdAt"), query.value(QStringLiteral("created_at")).toDateTime().toString(QStringLiteral("yyyy-MM-dd hh:mm"))},
        {QStringLiteral("notifiedAt"), query.value(QStringLiteral("notified_at")).toDateTime().toString(QStringLiteral("yyyy-MM-dd hh:mm"))},
        {QStringLiteral("expiresAt"), query.value(QStringLiteral("expires_at")).toDateTime().toString(QStringLiteral("yyyy-MM-dd hh:mm"))},
        {QStringLiteral("completedAt"), query.value(QStringLiteral("completed_at")).toDateTime().toString(QStringLiteral("yyyy-MM-dd hh:mm"))},
        {QStringLiteral("cancelReason"), query.value(QStringLiteral("cancel_reason"))},
        {QStringLiteral("canCancel"), status == QStringLiteral("waiting") || status == QStringLiteral("notified")},
        {QStringLiteral("canConvert"), status == QStringLiteral("notified")
                                              && query.value(QStringLiteral("available_count")).toInt() > 0}
    };

    if (adminMode) {
        item.insert(QStringLiteral("userId"), query.value(QStringLiteral("user_id")));
        item.insert(QStringLiteral("userName"), query.value(QStringLiteral("user_name")));
        item.insert(QStringLiteral("userAccount"), query.value(QStringLiteral("user_account")));
        item.insert(QStringLiteral("creditScore"), query.value(QStringLiteral("credit_score")));
        item.insert(QStringLiteral("canMarkReady"), status == QStringLiteral("waiting")
                                                     && query.value(QStringLiteral("available_count")).toInt() > 0);
    }
    return item;
}

QString ReservationService::normalizeCoverPath(const QString &path)
{
    QString normalized = path.trimmed();
    if (normalized.isEmpty()) {
        return QStringLiteral("qrc:/Resource/Images/default_book_cover.png");
    }
    normalized.replace(QStringLiteral("qrc:/Resources/"), QStringLiteral("qrc:/Resource/"));
    return normalized;
}

QString ReservationService::statusText(const QString &status)
{
    if (status == QStringLiteral("waiting")) {
        return QStringLiteral("排队中");
    }
    if (status == QStringLiteral("notified")) {
        return QStringLiteral("已到书");
    }
    if (status == QStringLiteral("completed")) {
        return QStringLiteral("已转借阅");
    }
    if (status == QStringLiteral("cancelled")) {
        return QStringLiteral("已取消");
    }
    if (status == QStringLiteral("expired")) {
        return QStringLiteral("已过期");
    }
    return QStringLiteral("未知状态");
}

QString ReservationService::statusTone(const QString &status)
{
    if (status == QStringLiteral("waiting")) {
        return QStringLiteral("warning");
    }
    if (status == QStringLiteral("notified")) {
        return QStringLiteral("success");
    }
    if (status == QStringLiteral("completed")) {
        return QStringLiteral("info");
    }
    if (status == QStringLiteral("cancelled") || status == QStringLiteral("expired")) {
        return QStringLiteral("danger");
    }
    return QStringLiteral("neutral");
}

void ReservationService::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void ReservationService::setLastError(const QString &message)
{
    if (m_lastError == message) {
        return;
    }
    m_lastError = message;
    emit lastErrorChanged();
}

void ReservationService::fail(const QString &message)
{
    setLastError(message);
    setBusy(false);
    emit actionFailed(message);
}

void ReservationService::succeed(const QString &message)
{
    setLastError(QString());
    setBusy(false);
    emit actionSucceeded(message);
}
