#include "AuthService.h"

#include "DatabaseManager.h"
#include "EmailVerificationService.h"
#include "SessionManager.h"
#include "SettingsManager.h"

#include <QCryptographicHash>
#include <QRegularExpression>
#include <QMetaType>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariantMap>

AuthService::AuthService(QObject *parent)
    : QObject(parent)
{
}

bool AuthService::busy() const
{
    return m_busy;
}

void AuthService::login(const QString &account,
                        const QString &password,
                        bool rememberAccount)
{
    if (m_busy) {
        return;
    }

    const QString normalizedAccount = account.trimmed();
    if (normalizedAccount.isEmpty() || password.isEmpty()) {
        emit loginFailed(QStringLiteral("请输入账号和密码。"));
        return;
    }

    setBusy(true);

    DatabaseManager *databaseManager = DatabaseManager::instance();
    if (!databaseManager || !databaseManager->connectToDatabase()) {
        const QString message = databaseManager
                                    ? QStringLiteral("数据库连接失败：%1").arg(databaseManager->lastError())
                                    : QStringLiteral("数据库服务尚未初始化。请重新启动程序。 ");
        setBusy(false);
        emit loginFailed(message);
        return;
    }

    QSqlQuery query(databaseManager->database());
    query.prepare(QStringLiteral(
        "SELECT id, account, password_hash, password_salt, name, role, status, avatar "
        "FROM users WHERE account = :account LIMIT 1"));
    query.bindValue(QStringLiteral(":account"), normalizedAccount);

    if (!query.exec()) {
        const QString message = QStringLiteral("登录查询失败：%1").arg(query.lastError().text());
        setBusy(false);
        emit loginFailed(message);
        return;
    }

    if (!query.next()) {
        setBusy(false);
        emit loginFailed(QStringLiteral("账号不存在，请检查后重试。"));
        return;
    }

    const QString status = query.value(QStringLiteral("status")).toString();
    if (status.compare(QStringLiteral("active"), Qt::CaseInsensitive) != 0) {
        setBusy(false);
        emit loginFailed(status.compare(QStringLiteral("blacklisted"), Qt::CaseInsensitive) == 0
                             ? QStringLiteral("该账号已被加入黑名单，暂时无法登录。")
                             : QStringLiteral("该账号已被管理员禁用。"));
        return;
    }

    const QString salt = query.value(QStringLiteral("password_salt")).toString();
    const QString expectedHash = query.value(QStringLiteral("password_hash")).toString();
    const QString actualHash = hashPassword(password, salt);

    if (actualHash.compare(expectedHash, Qt::CaseInsensitive) != 0) {
        setBusy(false);
        emit loginFailed(QStringLiteral("密码错误，请重新输入。"));
        return;
    }

    QVariantMap userData;
    userData.insert(QStringLiteral("id"), query.value(QStringLiteral("id")));
    userData.insert(QStringLiteral("account"), query.value(QStringLiteral("account")));
    userData.insert(QStringLiteral("name"), query.value(QStringLiteral("name")));
    userData.insert(QStringLiteral("role"), query.value(QStringLiteral("role")));
    userData.insert(QStringLiteral("avatar"), query.value(QStringLiteral("avatar")));

    QSqlQuery loginTimeQuery(databaseManager->database());
    loginTimeQuery.prepare(QStringLiteral(
        "UPDATE users SET last_login_at = NOW() WHERE id = :user_id"));
    loginTimeQuery.bindValue(QStringLiteral(":user_id"), query.value(QStringLiteral("id")));
    loginTimeQuery.exec();

    SessionManager *sessionManager = SessionManager::instance();
    if (!sessionManager) {
        setBusy(false);
        emit loginFailed(QStringLiteral("用户会话服务尚未初始化。"));
        return;
    }

    if (SettingsManager::instance()) {
        SettingsManager::instance()->saveLoginPreference(normalizedAccount, rememberAccount);
    }

    sessionManager->beginSession(userData);
    setBusy(false);
    emit loginSucceeded(userData.value(QStringLiteral("name")).toString(),
                        userData.value(QStringLiteral("role")).toString());
}

void AuthService::registerReader(const QString &account,
                                 const QString &name,
                                 const QString &className,
                                 const QString &email,
                                 const QString &phone,
                                 const QString &password,
                                 const QString &emailCode)
{
    if (m_busy) {
        return;
    }

    const QString normalizedAccount = account.trimmed();
    const QString normalizedName = name.trimmed();
    const QString normalizedClassName = className.trimmed();
    const QString normalizedEmail = email.trimmed();
    const QString normalizedPhone = phone.trimmed();

    if (normalizedAccount.size() < 4) {
        emit registrationFailed(QStringLiteral("账号至少需要 4 个字符。"));
        return;
    }
    if (normalizedName.isEmpty()) {
        emit registrationFailed(QStringLiteral("请输入姓名。"));
        return;
    }
    if (normalizedEmail.isEmpty()) {
        emit registrationFailed(QStringLiteral("注册必须填写邮箱并完成验证码校验。"));
        return;
    }
    if (!isEmailValid(normalizedEmail)) {
        emit registrationFailed(QStringLiteral("邮箱格式不正确。"));
        return;
    }
    if (password.size() < 6) {
        emit registrationFailed(QStringLiteral("密码至少需要 6 个字符。"));
        return;
    }

    setBusy(true);

    DatabaseManager *databaseManager = DatabaseManager::instance();
    if (!databaseManager || !databaseManager->connectToDatabase()) {
        const QString message = databaseManager
                                    ? QStringLiteral("数据库连接失败：%1").arg(databaseManager->lastError())
                                    : QStringLiteral("数据库服务尚未初始化。" );
        setBusy(false);
        emit registrationFailed(message);
        return;
    }

    QSqlQuery duplicateQuery(databaseManager->database());
    duplicateQuery.prepare(QStringLiteral(
        "SELECT id FROM users WHERE account = :account "
        "OR (:email <> '' AND email = :email) LIMIT 1"));
    duplicateQuery.bindValue(QStringLiteral(":account"), normalizedAccount);
    duplicateQuery.bindValue(QStringLiteral(":email"), normalizedEmail);

    if (!duplicateQuery.exec()) {
        const QString message = QStringLiteral("账号检查失败：%1").arg(duplicateQuery.lastError().text());
        setBusy(false);
        emit registrationFailed(message);
        return;
    }

    if (duplicateQuery.next()) {
        setBusy(false);
        emit registrationFailed(QStringLiteral("账号或邮箱已经被使用。"));
        return;
    }

    EmailVerificationService *verificationService = EmailVerificationService::instance();
    QString verificationError;
    if (!verificationService
        || !verificationService->verifyRegistrationCode(normalizedEmail,
                                                        emailCode,
                                                        false,
                                                        &verificationError)) {
        setBusy(false);
        emit registrationFailed(verificationService
                                    ? verificationError
                                    : QStringLiteral("邮箱验证码服务尚未初始化，请重新打开注册页。"));
        return;
    }

    const QString salt = createSalt();
    const QString passwordHash = hashPassword(password, salt);

    QSqlQuery insertQuery(databaseManager->database());
    insertQuery.prepare(QStringLiteral(
        "INSERT INTO users "
        "(account, password_hash, password_salt, name, class_name, email, phone, role, status, credit_score) "
        "VALUES (:account, :password_hash, :password_salt, :name, :class_name, :email, :phone, "
        "'reader', 'active', 100)"));
    insertQuery.bindValue(QStringLiteral(":account"), normalizedAccount);
    insertQuery.bindValue(QStringLiteral(":password_hash"), passwordHash);
    insertQuery.bindValue(QStringLiteral(":password_salt"), salt);
    insertQuery.bindValue(QStringLiteral(":name"), normalizedName);
    insertQuery.bindValue(QStringLiteral(":class_name"), normalizedClassName);
    if (normalizedEmail.isEmpty()) {
        insertQuery.bindValue(QStringLiteral(":email"),
                              QVariant(QMetaType::fromType<QString>()));
    } else {
        insertQuery.bindValue(QStringLiteral(":email"), normalizedEmail);
    }
    insertQuery.bindValue(QStringLiteral(":phone"), normalizedPhone);

    if (!insertQuery.exec()) {
        const QString message = QStringLiteral("注册失败：%1").arg(insertQuery.lastError().text());
        setBusy(false);
        emit registrationFailed(message);
        return;
    }

    verificationService->verifyRegistrationCode(normalizedEmail,
                                                emailCode,
                                                true,
                                                nullptr);
    setBusy(false);
    emit registrationSucceeded();
}

void AuthService::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

QString AuthService::createSalt()
{
    QString salt = QUuid::createUuid().toString(QUuid::WithoutBraces);
    salt.remove(QLatin1Char('-'));
    return salt;
}

QString AuthService::hashPassword(const QString &password, const QString &salt)
{
    const QByteArray payload = salt.toUtf8() + password.toUtf8();
    return QString::fromLatin1(QCryptographicHash::hash(payload, QCryptographicHash::Sha256).toHex());
}

bool AuthService::isEmailValid(const QString &email)
{
    static const QRegularExpression expression(
        QStringLiteral("^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\\.[A-Za-z]{2,}$"));
    return expression.match(email).hasMatch();
}
