#include "AdminUserService.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QDateTime>
#include <QRegularExpression>
#include <QVariant>
#include <QSqlError>
#include <QSqlQuery>

AdminUserService::AdminUserService(QObject *parent) : QObject(parent) {}
bool AdminUserService::busy() const { return m_busy; }
QString AdminUserService::lastError() const { return m_lastError; }

void AdminUserService::updateReaderProfile(int userId, const QString &name,
                                           const QString &className, const QString &email,
                                           const QString &phone)
{
    if (m_busy) return;
    const QString normalizedName = name.trimmed();
    const QString normalizedEmail = email.trimmed();
    const QString normalizedPhone = phone.trimmed();
    if (userId <= 0 || normalizedName.isEmpty()) {
        fail(QStringLiteral("读者编号无效，姓名不能为空。"));
        return;
    }
    if (normalizedName.size() > 40 || className.trimmed().size() > 60
        || normalizedEmail.size() > 120) {
        fail(QStringLiteral("姓名、班级或邮箱长度超过数据库限制。"));
        return;
    }
    static const QRegularExpression emailPattern(QStringLiteral("^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\\.[A-Za-z]{2,}$"));
    if (!normalizedEmail.isEmpty() && !emailPattern.match(normalizedEmail).hasMatch()) {
        fail(QStringLiteral("邮箱格式不正确。"));
        return;
    }
    if (normalizedPhone.size() > 20) {
        fail(QStringLiteral("联系电话不能超过 20 个字符。"));
        return;
    }

    setBusy(true); setLastError(QString());
    QSqlDatabase database;
    if (!prepareAdminDatabase(database)) return;
    if (!database.transaction()) { fail(QStringLiteral("无法开启读者资料事务：%1").arg(database.lastError().text())); return; }
    QString account, oldName;
    if (!lockReader(database, userId, account, oldName)) { database.rollback(); return; }

    QSqlQuery query(database);
    query.prepare(QStringLiteral("UPDATE users SET name=:name, class_name=:class_name, email=:email, phone=:phone "
                                 "WHERE id=:user_id AND role='reader'"));
    query.bindValue(QStringLiteral(":name"), normalizedName);
    query.bindValue(QStringLiteral(":class_name"), className.trimmed().isEmpty() ? QVariant() : QVariant(className.trimmed()));
    query.bindValue(QStringLiteral(":email"), normalizedEmail.isEmpty() ? QVariant() : QVariant(normalizedEmail));
    query.bindValue(QStringLiteral(":phone"), normalizedPhone.isEmpty() ? QVariant() : QVariant(normalizedPhone));
    query.bindValue(QStringLiteral(":user_id"), userId);
    if (!query.exec()) {
        database.rollback();
        const QString text = query.lastError().text();
        fail(text.contains(QStringLiteral("Duplicate"), Qt::CaseInsensitive)
                 ? QStringLiteral("该邮箱已经被其他账号使用。")
                 : QStringLiteral("读者资料修改失败：%1").arg(text));
        return;
    }
    if (!writeNotification(database, userId, QStringLiteral("profile_updated"),
                           QStringLiteral("个人资料已更新"),
                           QStringLiteral("管理员更新了你的读者资料。"))) {
        database.rollback(); return;
    }
    if (!database.commit()) { database.rollback(); fail(QStringLiteral("读者资料保存失败：%1").arg(database.lastError().text())); return; }
    setBusy(false);
    emit readerUpdated(userId, QStringLiteral("读者 %1（%2）的资料已更新。").arg(normalizedName, account));
}

void AdminUserService::setReaderStatus(int userId, const QString &status, const QString &reason)
{
    if (m_busy) return;
    const QString normalizedStatus = status.trimmed().toLower();
    const QString normalizedReason = reason.trimmed();
    if (userId <= 0 || (normalizedStatus != QStringLiteral("active")
                       && normalizedStatus != QStringLiteral("disabled")
                       && normalizedStatus != QStringLiteral("blacklisted"))) {
        fail(QStringLiteral("读者状态参数无效。")); return;
    }
    if (normalizedStatus != QStringLiteral("active") && normalizedReason.isEmpty()) {
        fail(QStringLiteral("禁用或加入黑名单时必须填写原因。")); return;
    }
    if (normalizedReason.size() > 240) {
        fail(QStringLiteral("状态原因不能超过 240 个字符。")); return;
    }

    setBusy(true); setLastError(QString());
    QSqlDatabase database;
    if (!prepareAdminDatabase(database)) return;
    if (!database.transaction()) { fail(QStringLiteral("无法开启状态修改事务：%1").arg(database.lastError().text())); return; }
    QString account, name;
    if (!lockReader(database, userId, account, name)) { database.rollback(); return; }

    QSqlQuery update(database);
    update.prepare(QStringLiteral(
        "UPDATE users SET status=:status, "
        "blacklist_reason=:reason, blacklisted_at=:blacklisted_at WHERE id=:user_id AND role='reader'"));
    update.bindValue(QStringLiteral(":status"), normalizedStatus);
    update.bindValue(QStringLiteral(":reason"), normalizedStatus == QStringLiteral("active") ? QVariant() : QVariant(normalizedReason));
    update.bindValue(QStringLiteral(":blacklisted_at"), normalizedStatus == QStringLiteral("blacklisted") ? QVariant(QDateTime::currentDateTime()) : QVariant());
    update.bindValue(QStringLiteral(":user_id"), userId);
    if (!update.exec() || update.numRowsAffected() != 1) {
        database.rollback();
        fail(update.lastError().isValid() ? QStringLiteral("读者状态修改失败：%1").arg(update.lastError().text())
                                         : QStringLiteral("读者状态没有变化，请刷新后重试。"));
        return;
    }

    if (normalizedStatus != QStringLiteral("active")) {
        const QString statusReason = QStringLiteral("账号状态变更：%1").arg(normalizedReason);

        QSqlQuery cancelPending(database);
        cancelPending.prepare(QStringLiteral(
            "UPDATE borrow_records SET status='rejected', reject_reason=:reason, operator_id=:operator_id "
            "WHERE user_id=:user_id AND status='pending'"));
        cancelPending.bindValue(QStringLiteral(":reason"), statusReason);
        cancelPending.bindValue(QStringLiteral(":operator_id"), SessionManager::instance()->userId());
        cancelPending.bindValue(QStringLiteral(":user_id"), userId);
        if (!cancelPending.exec()) {
            database.rollback(); fail(QStringLiteral("待审核借阅申请清理失败：%1").arg(cancelPending.lastError().text())); return;
        }

        QSqlQuery cancelRenew(database);
        cancelRenew.prepare(QStringLiteral(
            "UPDATE borrow_records SET status='borrowed', reject_reason=:reason, operator_id=:operator_id "
            "WHERE user_id=:user_id AND status='renew_pending'"));
        cancelRenew.bindValue(QStringLiteral(":reason"), statusReason);
        cancelRenew.bindValue(QStringLiteral(":operator_id"), SessionManager::instance()->userId());
        cancelRenew.bindValue(QStringLiteral(":user_id"), userId);
        if (!cancelRenew.exec()) {
            database.rollback(); fail(QStringLiteral("待审核续借申请清理失败：%1").arg(cancelRenew.lastError().text())); return;
        }
    }

    const QString statusText = normalizedStatus == QStringLiteral("active") ? QStringLiteral("正常")
                               : normalizedStatus == QStringLiteral("disabled") ? QStringLiteral("已禁用")
                                                                                : QStringLiteral("黑名单");
    if (!writeNotification(database, userId, QStringLiteral("account_status_changed"),
                           QStringLiteral("账号状态已变更"),
                           normalizedStatus == QStringLiteral("active")
                               ? QStringLiteral("你的账号已恢复正常使用。")
                               : QStringLiteral("你的账号状态已变更为“%1”。原因：%2").arg(statusText, normalizedReason))) {
        database.rollback(); return;
    }
    if (!database.commit()) { database.rollback(); fail(QStringLiteral("读者状态保存失败：%1").arg(database.lastError().text())); return; }
    setBusy(false);
    emit readerStatusUpdated(userId, normalizedStatus,
                             QStringLiteral("读者 %1（%2）的状态已设为%3。").arg(name, account, statusText));
}

void AdminUserService::setCreditScore(int userId, int score, const QString &reason)
{
    if (m_busy) return;
    const QString normalizedReason = reason.trimmed();
    if (userId <= 0 || score < 0 || score > 100) { fail(QStringLiteral("信用分必须在 0 到 100 之间。")); return; }
    if (normalizedReason.isEmpty()) { fail(QStringLiteral("调整信用分时必须填写原因。")); return; }
    if (normalizedReason.size() > 240) { fail(QStringLiteral("信用分调整原因不能超过 240 个字符。")); return; }

    setBusy(true); setLastError(QString());
    QSqlDatabase database;
    if (!prepareAdminDatabase(database)) return;
    if (!database.transaction()) { fail(QStringLiteral("无法开启信用分事务：%1").arg(database.lastError().text())); return; }
    QString account, name;
    if (!lockReader(database, userId, account, name)) { database.rollback(); return; }
    QSqlQuery query(database);
    query.prepare(QStringLiteral("UPDATE users SET credit_score=:score WHERE id=:user_id AND role='reader'"));
    query.bindValue(QStringLiteral(":score"), score);
    query.bindValue(QStringLiteral(":user_id"), userId);
    if (!query.exec() || query.numRowsAffected() != 1) {
        database.rollback();
        fail(query.lastError().isValid() ? QStringLiteral("信用分调整失败：%1").arg(query.lastError().text())
                                        : QStringLiteral("信用分没有变化，请刷新后重试。"));
        return;
    }
    if (!writeNotification(database, userId, QStringLiteral("credit_changed"),
                           QStringLiteral("信用分已调整"),
                           QStringLiteral("你的信用分已调整为 %1 分。原因：%2").arg(score).arg(normalizedReason))) {
        database.rollback(); return;
    }
    if (!database.commit()) { database.rollback(); fail(QStringLiteral("信用分保存失败：%1").arg(database.lastError().text())); return; }
    setBusy(false);
    emit creditScoreUpdated(userId, score,
                            QStringLiteral("读者 %1（%2）的信用分已调整为 %3。").arg(name, account).arg(score));
}


void AdminUserService::setMemberLevel(int userId,
                                      const QString &memberLevel,
                                      const QString &reason)
{
    if (m_busy) return;

    const QString normalizedLevel = memberLevel.trimmed().toLower();
    const QString normalizedReason = reason.trimmed();
    if (userId <= 0
        || (normalizedLevel != QStringLiteral("normal")
            && normalizedLevel != QStringLiteral("vip"))) {
        fail(QStringLiteral("会员等级参数无效。"));
        return;
    }
    if (normalizedReason.size() > 240) {
        fail(QStringLiteral("会员变更说明不能超过 240 个字符。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareAdminDatabase(database)) return;
    if (!database.transaction()) {
        fail(QStringLiteral("无法开启会员等级事务：%1").arg(database.lastError().text()));
        return;
    }

    QString account;
    QString name;
    if (!lockReader(database, userId, account, name)) {
        database.rollback();
        return;
    }

    QSqlQuery update(database);
    update.prepare(QStringLiteral(
        "UPDATE users SET member_level=:member_level "
        "WHERE id=:user_id AND role='reader'"));
    update.bindValue(QStringLiteral(":member_level"), normalizedLevel);
    update.bindValue(QStringLiteral(":user_id"), userId);
    if (!update.exec()) {
        database.rollback();
        fail(QStringLiteral("会员等级修改失败：%1").arg(update.lastError().text()));
        return;
    }

    const QString levelText = normalizedLevel == QStringLiteral("vip")
                                  ? QStringLiteral("VIP 会员")
                                  : QStringLiteral("普通会员");
    QString notificationContent = normalizedLevel == QStringLiteral("vip")
                                      ? QStringLiteral("管理员已将你的会员等级设为 VIP，购书结算可享受会员折扣。")
                                      : QStringLiteral("管理员已将你的会员等级调整为普通会员。");
    if (!normalizedReason.isEmpty()) {
        notificationContent += QStringLiteral(" 说明：%1").arg(normalizedReason);
    }

    if (!writeNotification(database,
                           userId,
                           QStringLiteral("membership_changed"),
                           QStringLiteral("会员等级已变更"),
                           notificationContent)) {
        database.rollback();
        return;
    }

    if (!database.commit()) {
        database.rollback();
        fail(QStringLiteral("会员等级保存失败：%1").arg(database.lastError().text()));
        return;
    }

    setBusy(false);
    emit memberLevelUpdated(
        userId,
        normalizedLevel,
        QStringLiteral("读者 %1（%2）已设为%3。").arg(name, account, levelText));
}

bool AdminUserService::prepareAdminDatabase(QSqlDatabase &database)
{
    const SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn() || !session->admin()) { fail(QStringLiteral("当前账号没有读者管理权限。")); return false; }
    DatabaseManager *manager = DatabaseManager::instance();
    if (!manager || !manager->connectToDatabase()) {
        fail(manager ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError()) : QStringLiteral("数据库服务尚未初始化。"));
        return false;
    }
    database = manager->database();
    return true;
}

bool AdminUserService::lockReader(QSqlDatabase &database, int userId, QString &account, QString &name)
{
    QSqlQuery query(database);
    query.prepare(QStringLiteral("SELECT account, name FROM users WHERE id=:user_id AND role='reader' FOR UPDATE"));
    query.bindValue(QStringLiteral(":user_id"), userId);
    if (!query.exec() || !query.next()) {
        fail(query.lastError().isValid() ? QStringLiteral("读者信息读取失败：%1").arg(query.lastError().text())
                                        : QStringLiteral("该读者不存在或账号类型已经变化。"));
        return false;
    }
    account = query.value(QStringLiteral("account")).toString();
    name = query.value(QStringLiteral("name")).toString();
    return true;
}

bool AdminUserService::writeNotification(QSqlDatabase &database, int userId, const QString &type,
                                         const QString &title, const QString &content)
{
    QSqlQuery query(database);
    query.prepare(QStringLiteral("INSERT INTO notifications(user_id,type,title,content) VALUES(:user_id,:type,:title,:content)"));
    query.bindValue(QStringLiteral(":user_id"), userId);
    query.bindValue(QStringLiteral(":type"), type);
    query.bindValue(QStringLiteral(":title"), title);
    query.bindValue(QStringLiteral(":content"), content);
    if (!query.exec()) { fail(QStringLiteral("通知写入失败：%1").arg(query.lastError().text())); return false; }
    return true;
}

void AdminUserService::setBusy(bool busy) { if (m_busy == busy) return; m_busy = busy; emit busyChanged(); }
void AdminUserService::setLastError(const QString &message) { if (m_lastError == message) return; m_lastError = message; emit lastErrorChanged(); }
void AdminUserService::fail(const QString &message) { setLastError(message); setBusy(false); emit operationFailed(message); }
