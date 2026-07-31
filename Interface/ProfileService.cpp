#include "ProfileService.h"

#include "DatabaseManager.h"
#include "EmailVerificationService.h"
#include "SessionManager.h"

#include <QCryptographicHash>
#include <QDate>
#include <QDateTime>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

ProfileService::ProfileService(QObject *parent)
    : QObject(parent)
{
}

bool ProfileService::busy() const
{
    return m_busy;
}

QString ProfileService::lastError() const
{
    return m_lastError;
}

QVariantMap ProfileService::profile() const
{
    return m_profile;
}

QVariantMap ProfileService::readingSummary() const
{
    return m_readingSummary;
}

QVariantList ProfileService::monthlyTrend() const
{
    return m_monthlyTrend;
}

QVariantList ProfileService::recentBorrows() const
{
    return m_recentBorrows;
}

void ProfileService::refresh()
{
    if (m_busy) {
        return;
    }

    SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn() || session->admin()) {
        fail(QStringLiteral("当前登录账号不是普通读者。"));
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

    QSqlQuery profileQuery(manager->database());
    profileQuery.prepare(QStringLiteral(
        "SELECT account, name, class_name, email, phone, avatar, credit_score, created_at "
        "FROM users WHERE id = :user_id AND role = 'reader' LIMIT 1"));
    profileQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!profileQuery.exec() || !profileQuery.next()) {
        fail(QStringLiteral("个人资料读取失败：%1").arg(profileQuery.lastError().text()));
        return;
    }

    QVariantMap profileData;
    profileData.insert(QStringLiteral("account"), profileQuery.value(QStringLiteral("account")));
    profileData.insert(QStringLiteral("name"), profileQuery.value(QStringLiteral("name")));
    profileData.insert(QStringLiteral("className"), profileQuery.value(QStringLiteral("class_name")));
    profileData.insert(QStringLiteral("email"), profileQuery.value(QStringLiteral("email")));
    profileData.insert(QStringLiteral("phone"), profileQuery.value(QStringLiteral("phone")));
    profileData.insert(QStringLiteral("avatar"), profileQuery.value(QStringLiteral("avatar")));
    profileData.insert(QStringLiteral("creditScore"), profileQuery.value(QStringLiteral("credit_score")));
    const QDateTime createdAt = profileQuery.value(QStringLiteral("created_at")).toDateTime();
    profileData.insert(QStringLiteral("createdText"), createdAt.toString(QStringLiteral("yyyy-MM-dd")));

    QSqlQuery summaryQuery(manager->database());
    summaryQuery.prepare(QStringLiteral(
        "SELECT "
        "COUNT(CASE WHEN status IN ('borrowed','returned','return_pending','renew_pending') THEN 1 END) AS total_borrows, "
        "COUNT(CASE WHEN status IN ('borrowed','return_pending','renew_pending') THEN 1 END) AS current_borrows, "
        "COUNT(CASE WHEN status = 'returned' THEN 1 END) AS returned_borrows, "
        "COUNT(CASE WHEN status IN ('borrowed','return_pending','renew_pending') AND due_time < NOW() THEN 1 END) AS overdue_borrows "
        "FROM borrow_records WHERE user_id = :user_id"));
    summaryQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!summaryQuery.exec() || !summaryQuery.next()) {
        fail(QStringLiteral("阅读统计读取失败：%1").arg(summaryQuery.lastError().text()));
        return;
    }

    QVariantMap summaryData;
    summaryData.insert(QStringLiteral("totalBorrows"), summaryQuery.value(QStringLiteral("total_borrows")));
    summaryData.insert(QStringLiteral("currentBorrows"), summaryQuery.value(QStringLiteral("current_borrows")));
    summaryData.insert(QStringLiteral("returnedBorrows"), summaryQuery.value(QStringLiteral("returned_borrows")));
    summaryData.insert(QStringLiteral("overdueBorrows"), summaryQuery.value(QStringLiteral("overdue_borrows")));

    QSqlQuery favoriteQuery(manager->database());
    favoriteQuery.prepare(QStringLiteral(
        "SELECT COALESCE(c.name, '未分类') AS category_name, COUNT(*) AS borrow_total "
        "FROM borrow_records br "
        "JOIN books b ON b.id = br.book_id "
        "LEFT JOIN categories c ON c.id = b.category_id "
        "WHERE br.user_id = :user_id "
        "AND br.status IN ('borrowed','returned','return_pending','renew_pending') "
        "GROUP BY c.id, c.name ORDER BY borrow_total DESC, category_name ASC LIMIT 1"));
    favoriteQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!favoriteQuery.exec()) {
        fail(QStringLiteral("偏好分类读取失败：%1").arg(favoriteQuery.lastError().text()));
        return;
    }
    summaryData.insert(QStringLiteral("favoriteCategory"),
                       favoriteQuery.next()
                           ? favoriteQuery.value(QStringLiteral("category_name"))
                           : QVariant(QStringLiteral("暂无数据")));

    QSqlQuery postQuery(manager->database());
    postQuery.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM community_posts "
        "WHERE user_id = :user_id AND status = 'published'"));
    postQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!postQuery.exec() || !postQuery.next()) {
        fail(QStringLiteral("社区统计读取失败：%1").arg(postQuery.lastError().text()));
        return;
    }
    summaryData.insert(QStringLiteral("communityPosts"), postQuery.value(0));

    QVariantList trendItems;
    const QDate currentMonth(QDate::currentDate().year(), QDate::currentDate().month(), 1);
    for (int offset = 5; offset >= 0; --offset) {
        const QDate monthStart = currentMonth.addMonths(-offset);
        const QDate nextMonth = monthStart.addMonths(1);

        QSqlQuery trendQuery(manager->database());
        trendQuery.prepare(QStringLiteral(
            "SELECT COUNT(*) FROM borrow_records "
            "WHERE user_id = :user_id "
            "AND COALESCE(borrow_time, approve_time, request_time) >= :month_start "
            "AND COALESCE(borrow_time, approve_time, request_time) < :next_month "
            "AND status IN ('borrowed','returned','return_pending','renew_pending')"));
        trendQuery.bindValue(QStringLiteral(":user_id"), session->userId());
        trendQuery.bindValue(QStringLiteral(":month_start"), monthStart);
        trendQuery.bindValue(QStringLiteral(":next_month"), nextMonth);
        if (!trendQuery.exec() || !trendQuery.next()) {
            fail(QStringLiteral("阅读趋势读取失败：%1").arg(trendQuery.lastError().text()));
            return;
        }

        QVariantMap monthItem;
        monthItem.insert(QStringLiteral("label"), monthStart.toString(QStringLiteral("M月")));
        monthItem.insert(QStringLiteral("value"), trendQuery.value(0));
        trendItems.append(monthItem);
    }

    QSqlQuery recentQuery(manager->database());
    recentQuery.prepare(QStringLiteral(
        "SELECT b.title, b.author, b.cover_path, br.status, "
        "COALESCE(br.return_time, br.borrow_time, br.approve_time, br.request_time) AS action_time "
        "FROM borrow_records br JOIN books b ON b.id = br.book_id "
        "WHERE br.user_id = :user_id "
        "ORDER BY action_time DESC, br.id DESC LIMIT 6"));
    recentQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!recentQuery.exec()) {
        fail(QStringLiteral("最近借阅读取失败：%1").arg(recentQuery.lastError().text()));
        return;
    }

    QVariantList recentItems;
    while (recentQuery.next()) {
        QVariantMap item;
        item.insert(QStringLiteral("title"), recentQuery.value(QStringLiteral("title")));
        item.insert(QStringLiteral("author"), recentQuery.value(QStringLiteral("author")));
        item.insert(QStringLiteral("coverPath"), recentQuery.value(QStringLiteral("cover_path")));
        const QString status = recentQuery.value(QStringLiteral("status")).toString();
        QString statusText = QStringLiteral("待审核");
        if (status == QStringLiteral("borrowed")) statusText = QStringLiteral("借阅中");
        else if (status == QStringLiteral("returned")) statusText = QStringLiteral("已归还");
        else if (status == QStringLiteral("rejected")) statusText = QStringLiteral("已拒绝");
        else if (status == QStringLiteral("return_pending")) statusText = QStringLiteral("归还审核中");
        else if (status == QStringLiteral("renew_pending")) statusText = QStringLiteral("续借审核中");
        item.insert(QStringLiteral("statusText"), statusText);
        const QDateTime actionTime = recentQuery.value(QStringLiteral("action_time")).toDateTime();
        item.insert(QStringLiteral("timeText"), actionTime.toString(QStringLiteral("yyyy-MM-dd HH:mm")));
        recentItems.append(item);
    }

    m_profile = profileData;
    m_readingSummary = summaryData;
    m_monthlyTrend = trendItems;
    m_recentBorrows = recentItems;
    setBusy(false);
    emit profileChanged();
}

void ProfileService::updateProfile(const QString &name,
                                   const QString &className,
                                   const QString &email,
                                   const QString &phone,
                                   const QString &avatar)
{
    if (m_busy) {
        return;
    }

    SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn() || session->admin()) {
        fail(QStringLiteral("请使用普通读者账号修改个人资料。"));
        return;
    }

    const QString normalizedName = name.trimmed();
    const QString normalizedClass = className.trimmed();
    const QString normalizedEmail = email.trimmed();
    const QString normalizedPhone = phone.trimmed();
    const QString normalizedAvatar = avatar.trimmed();

    if (normalizedName.isEmpty() || normalizedName.size() > 40) {
        fail(QStringLiteral("姓名不能为空，且不能超过 40 个字符。"));
        return;
    }
    if (normalizedClass.size() > 60) {
        fail(QStringLiteral("班级不能超过 60 个字符。"));
        return;
    }
    if (!normalizedEmail.isEmpty() && !isEmailValid(normalizedEmail)) {
        fail(QStringLiteral("邮箱格式不正确。"));
        return;
    }
    if (!normalizedPhone.isEmpty() && !isPhoneValid(normalizedPhone)) {
        fail(QStringLiteral("手机号格式不正确。"));
        return;
    }
    if (normalizedAvatar.size() > 512) {
        fail(QStringLiteral("头像路径过长，请重新选择图片。"));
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

    if (!normalizedEmail.isEmpty()) {
        QSqlQuery duplicateQuery(manager->database());
        duplicateQuery.prepare(QStringLiteral(
            "SELECT id FROM users WHERE email = :email AND id <> :user_id LIMIT 1"));
        duplicateQuery.bindValue(QStringLiteral(":email"), normalizedEmail);
        duplicateQuery.bindValue(QStringLiteral(":user_id"), session->userId());
        if (!duplicateQuery.exec()) {
            fail(QStringLiteral("邮箱检查失败：%1").arg(duplicateQuery.lastError().text()));
            return;
        }
        if (duplicateQuery.next()) {
            fail(QStringLiteral("该邮箱已被其他账号使用。"));
            return;
        }
    }

    QSqlQuery query(manager->database());
    query.prepare(QStringLiteral(
        "UPDATE users SET name = :name, class_name = NULLIF(:class_name, ''), "
        "email = NULLIF(:email, ''), phone = NULLIF(:phone, ''), avatar = NULLIF(:avatar, '') "
        "WHERE id = :user_id AND role = 'reader'"));
    query.bindValue(QStringLiteral(":name"), normalizedName);
    query.bindValue(QStringLiteral(":class_name"), normalizedClass);
    query.bindValue(QStringLiteral(":email"), normalizedEmail);
    query.bindValue(QStringLiteral(":phone"), normalizedPhone);
    query.bindValue(QStringLiteral(":avatar"), normalizedAvatar);
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!query.exec()) {
        fail(QStringLiteral("个人资料保存失败：%1").arg(query.lastError().text()));
        return;
    }

    session->updateIdentity(normalizedName, normalizedAvatar);
    setBusy(false);
    succeed(QStringLiteral("个人资料已保存。"));
    refresh();
}

void ProfileService::changePassword(const QString &currentPassword,
                                    const QString &newPassword,
                                    const QString &confirmPassword,
                                    const QString &emailCode)
{
    if (m_busy) {
        return;
    }

    SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn()) {
        fail(QStringLiteral("登录状态已失效，请重新登录。"));
        return;
    }
    if (currentPassword.isEmpty()) {
        fail(QStringLiteral("请输入当前密码。"));
        return;
    }
    if (newPassword.size() < 6) {
        fail(QStringLiteral("新密码至少需要 6 个字符。"));
        return;
    }
    if (newPassword != confirmPassword) {
        fail(QStringLiteral("两次输入的新密码不一致。"));
        return;
    }
    if (newPassword == currentPassword) {
        fail(QStringLiteral("新密码不能与当前密码相同。"));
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

    QSqlQuery selectQuery(manager->database());
    selectQuery.prepare(QStringLiteral(
        "SELECT password_hash, password_salt, email FROM users WHERE id = :user_id LIMIT 1"));
    selectQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!selectQuery.exec() || !selectQuery.next()) {
        fail(QStringLiteral("当前密码校验失败：%1").arg(selectQuery.lastError().text()));
        return;
    }

    const QString oldHash = selectQuery.value(QStringLiteral("password_hash")).toString();
    const QString oldSalt = selectQuery.value(QStringLiteral("password_salt")).toString();
    const QString email = selectQuery.value(QStringLiteral("email")).toString().trimmed().toLower();
    if (hashPassword(currentPassword, oldSalt).compare(oldHash, Qt::CaseInsensitive) != 0) {
        fail(QStringLiteral("当前密码不正确。"));
        return;
    }
    if (email.isEmpty() || !isEmailValid(email)) {
        fail(QStringLiteral("当前账号没有可用邮箱，请先为账号配置有效邮箱。"));
        return;
    }

    EmailVerificationService *verificationService = EmailVerificationService::instance();
    QString verificationError;
    if (!verificationService
        || !verificationService->verifyPasswordChangeCode(session->userId(),
                                                          email,
                                                          emailCode,
                                                          false,
                                                          &verificationError)) {
        fail(verificationService
                 ? verificationError
                 : QStringLiteral("邮箱验证码服务尚未初始化，请重新打开修改密码窗口。"));
        return;
    }

    const QString newSalt = createSalt();
    const QString newHash = hashPassword(newPassword, newSalt);
    QSqlQuery updateQuery(manager->database());
    updateQuery.prepare(QStringLiteral(
        "UPDATE users SET password_hash = :password_hash, password_salt = :password_salt "
        "WHERE id = :user_id"));
    updateQuery.bindValue(QStringLiteral(":password_hash"), newHash);
    updateQuery.bindValue(QStringLiteral(":password_salt"), newSalt);
    updateQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!updateQuery.exec()) {
        fail(QStringLiteral("密码修改失败：%1").arg(updateQuery.lastError().text()));
        return;
    }

    verificationService->verifyPasswordChangeCode(session->userId(),
                                                   email,
                                                   emailCode,
                                                   true,
                                                   nullptr);
    setBusy(false);
    succeed(QStringLiteral("密码修改成功，请妥善保管新密码。"));
}

void ProfileService::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void ProfileService::setLastError(const QString &message)
{
    if (m_lastError == message) {
        return;
    }
    m_lastError = message;
    emit lastErrorChanged();
}

void ProfileService::fail(const QString &message)
{
    setLastError(message);
    setBusy(false);
    emit actionFailed(message);
}

void ProfileService::succeed(const QString &message)
{
    setLastError(QString());
    setBusy(false);
    emit actionSucceeded(message);
}

QString ProfileService::createSalt()
{
    QString salt = QUuid::createUuid().toString(QUuid::WithoutBraces);
    salt.remove(QLatin1Char('-'));
    return salt;
}

QString ProfileService::hashPassword(const QString &password, const QString &salt)
{
    const QByteArray payload = salt.toUtf8() + password.toUtf8();
    return QString::fromLatin1(QCryptographicHash::hash(payload, QCryptographicHash::Sha256).toHex());
}

bool ProfileService::isEmailValid(const QString &email)
{
    static const QRegularExpression expression(
        QStringLiteral("^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\\.[A-Za-z]{2,}$"));
    return expression.match(email).hasMatch();
}

bool ProfileService::isPhoneValid(const QString &phone)
{
    static const QRegularExpression expression(QStringLiteral("^[0-9+() -]{6,20}$"));
    return expression.match(phone).hasMatch();
}
