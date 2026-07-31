#include "EmailVerificationService.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QAbstractSocket>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QMetaObject>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QSslSocket>
#include <QStandardPaths>
#include <QThread>
#include <QUrl>
#include <QUuid>

namespace {
constexpr int kCodeValidityMinutes = 10;
constexpr int kResendIntervalSeconds = 60;
constexpr int kSocketTimeoutMs = 12000;

bool readSmtpResponse(QSslSocket &socket,
                      const QList<int> &expectedCodes,
                      QByteArray &response,
                      QString &errorMessage)
{
    response.clear();
    QElapsedTimer timer;
    timer.start();

    while (timer.elapsed() < kSocketTimeoutMs) {
        if (socket.bytesAvailable() == 0
            && !socket.waitForReadyRead(qMax(1, kSocketTimeoutMs - int(timer.elapsed())))) {
            if (socket.state() == QAbstractSocket::UnconnectedState) {
                errorMessage = QStringLiteral("SMTP 连接已断开：%1").arg(socket.errorString());
                return false;
            }
            continue;
        }

        response += socket.readAll();
        const QList<QByteArray> lines = response.split('\n');
        for (auto iterator = lines.crbegin(); iterator != lines.crend(); ++iterator) {
            const QByteArray line = iterator->trimmed();
            if (line.size() < 4) {
                continue;
            }
            bool codeOk = false;
            const int code = line.left(3).toInt(&codeOk);
            if (!codeOk || line.at(3) != ' ') {
                continue;
            }
            if (expectedCodes.contains(code)) {
                return true;
            }
            errorMessage = QStringLiteral("SMTP 服务器返回 %1：%2")
                               .arg(code)
                               .arg(QString::fromUtf8(response).trimmed());
            return false;
        }
    }

    errorMessage = QStringLiteral("等待 SMTP 服务器响应超时。");
    return false;
}

bool sendSmtpCommand(QSslSocket &socket,
                     const QByteArray &command,
                     const QList<int> &expectedCodes,
                     QString &errorMessage)
{
    if (!command.isEmpty()) {
        if (socket.write(command) < 0 || !socket.waitForBytesWritten(kSocketTimeoutMs)) {
            errorMessage = QStringLiteral("SMTP 命令发送失败：%1").arg(socket.errorString());
            return false;
        }
    }

    QByteArray response;
    return readSmtpResponse(socket, expectedCodes, response, errorMessage);
}

QByteArray encodedHeader(const QString &value)
{
    return QByteArray("=?UTF-8?B?") + value.toUtf8().toBase64() + QByteArray("?=");
}

QString localFilePath(const QString &urlOrPath)
{
    const QUrl url(urlOrPath);
    if (url.isLocalFile()) {
        return url.toLocalFile();
    }
    return urlOrPath;
}
}

EmailVerificationService *EmailVerificationService::s_instance = nullptr;

EmailVerificationService::EmailVerificationService(QObject *parent)
    : QObject(parent)
{
    s_instance = this;
}

EmailVerificationService::~EmailVerificationService()
{
    if (s_instance == this) {
        s_instance = nullptr;
    }
}

EmailVerificationService *EmailVerificationService::instance()
{
    return s_instance;
}

bool EmailVerificationService::busy() const
{
    return m_busy;
}

bool EmailVerificationService::configured() const
{
    SmtpConfiguration configuration;
    QString errorMessage;
    return loadConfiguration(configuration, errorMessage);
}

QString EmailVerificationService::configurationFilePath() const
{
#ifdef LIBRAI_PROJECT_DIR
    const QString projectPath = QDir(QString::fromUtf8(LIBRAI_PROJECT_DIR))
                                    .filePath(QStringLiteral("Config/email.json"));
    if (QFileInfo::exists(projectPath)) {
        return QDir::cleanPath(projectPath);
    }
#endif

    const QString executablePath = QDir(QCoreApplication::applicationDirPath())
                                       .filePath(QStringLiteral("Config/email.json"));
    if (QFileInfo::exists(executablePath)) {
        return QDir::cleanPath(executablePath);
    }

#ifdef LIBRAI_PROJECT_DIR
    return QDir(QString::fromUtf8(LIBRAI_PROJECT_DIR))
        .filePath(QStringLiteral("Config/email.json"));
#else
    const QString userDirectory = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    return QDir(userDirectory).filePath(QStringLiteral("email.json"));
#endif
}

void EmailVerificationService::requestRegistrationCode(const QString &account,
                                                       const QString &email)
{
    if (m_busy) {
        return;
    }

    const QString normalizedAccount = account.trimmed();
    const QString normalizedEmail = email.trimmed().toLower();
    if (normalizedAccount.size() < 4 || normalizedAccount.size() > 32) {
        emit sendFailed(QStringLiteral("请先填写 4 到 32 个字符的账号。"));
        return;
    }
    if (!isEmailValid(normalizedEmail)) {
        emit sendFailed(QStringLiteral("请先填写有效的邮箱地址。"));
        return;
    }

    DatabaseManager *manager = DatabaseManager::instance();
    if (!manager || !manager->connectToDatabase()) {
        emit sendFailed(manager
                            ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                            : QStringLiteral("数据库服务尚未初始化。"));
        return;
    }

    QSqlQuery duplicateQuery(manager->database());
    duplicateQuery.prepare(QStringLiteral(
        "SELECT account, email FROM users "
        "WHERE account = :account OR LOWER(email) = :email LIMIT 1"));
    duplicateQuery.bindValue(QStringLiteral(":account"), normalizedAccount);
    duplicateQuery.bindValue(QStringLiteral(":email"), normalizedEmail);
    if (!duplicateQuery.exec()) {
        emit sendFailed(QStringLiteral("账号与邮箱检查失败：%1")
                            .arg(duplicateQuery.lastError().text()));
        return;
    }
    if (duplicateQuery.next()) {
        const QString existingAccount = duplicateQuery.value(QStringLiteral("account")).toString();
        emit sendFailed(existingAccount == normalizedAccount
                            ? QStringLiteral("该账号已经注册，请直接登录。")
                            : QStringLiteral("该邮箱已经绑定其他账号。"));
        return;
    }

    const QString key = makeChallengeKey(QStringLiteral("register"), normalizedEmail);
    int remainingSeconds = 0;
    if (!canSendAgain(key, remainingSeconds)) {
        emit sendFailed(QStringLiteral("验证码发送过于频繁，请 %1 秒后再试。")
                            .arg(remainingSeconds));
        return;
    }

    beginSend(normalizedEmail,
              normalizedAccount,
              QStringLiteral("register"),
              key,
              false);
}

void EmailVerificationService::requestPasswordChangeCode()
{
    if (m_busy) {
        return;
    }

    const SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn() || session->userId() <= 0) {
        emit sendFailed(QStringLiteral("登录状态已失效，请重新登录。"));
        return;
    }

    DatabaseManager *manager = DatabaseManager::instance();
    if (!manager || !manager->connectToDatabase()) {
        emit sendFailed(manager
                            ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                            : QStringLiteral("数据库服务尚未初始化。"));
        return;
    }

    QSqlQuery query(manager->database());
    query.prepare(QStringLiteral(
        "SELECT name, email FROM users WHERE id = :user_id LIMIT 1"));
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!query.exec() || !query.next()) {
        emit sendFailed(query.lastError().isValid()
                            ? QStringLiteral("账号邮箱读取失败：%1").arg(query.lastError().text())
                            : QStringLiteral("当前账号不存在。"));
        return;
    }

    const QString email = query.value(QStringLiteral("email")).toString().trimmed().toLower();
    const QString name = query.value(QStringLiteral("name")).toString().trimmed();
    if (!isEmailValid(email)) {
        emit sendFailed(QStringLiteral("当前账号没有可用邮箱，请先为账号配置有效邮箱。"));
        return;
    }

    const QString key = makeChallengeKey(QStringLiteral("password"), email, session->userId());
    int remainingSeconds = 0;
    if (!canSendAgain(key, remainingSeconds)) {
        emit sendFailed(QStringLiteral("验证码发送过于频繁，请 %1 秒后再试。")
                            .arg(remainingSeconds));
        return;
    }

    beginSend(email,
              name,
              QStringLiteral("password"),
              key,
              true);
}

bool EmailVerificationService::verifyRegistrationCode(const QString &email,
                                                       const QString &code,
                                                       bool consume,
                                                       QString *errorMessage)
{
    return verifyChallenge(makeChallengeKey(QStringLiteral("register"),
                                            email.trimmed().toLower()),
                           code,
                           consume,
                           errorMessage);
}

bool EmailVerificationService::verifyPasswordChangeCode(int userId,
                                                         const QString &email,
                                                         const QString &code,
                                                         bool consume,
                                                         QString *errorMessage)
{
    return verifyChallenge(makeChallengeKey(QStringLiteral("password"),
                                            email.trimmed().toLower(),
                                            userId),
                           code,
                           consume,
                           errorMessage);
}

void EmailVerificationService::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

bool EmailVerificationService::loadConfiguration(SmtpConfiguration &configuration,
                                                 QString &errorMessage) const
{
    const QString path = configurationFilePath();
    QFile file(localFilePath(path));
    if (!file.exists()) {
        errorMessage = QStringLiteral("邮箱服务尚未配置。请复制 Config/email.example.json 为 "
                                      "Config/email.json，并填写 SMTP 授权信息。");
        return false;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        errorMessage = QStringLiteral("无法读取邮箱配置：%1").arg(file.errorString());
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        errorMessage = QStringLiteral("邮箱配置 JSON 格式错误：%1").arg(parseError.errorString());
        return false;
    }

    const QJsonObject object = document.object();
    configuration.enabled = object.value(QStringLiteral("enabled")).toBool(true);
    configuration.host = object.value(QStringLiteral("host")).toString().trimmed();
    configuration.port = quint16(object.value(QStringLiteral("port")).toInt(465));
    configuration.security = object.value(QStringLiteral("security"))
                                 .toString(QStringLiteral("ssl"))
                                 .trimmed()
                                 .toLower();
    configuration.userName = object.value(QStringLiteral("username")).toString().trimmed();
    configuration.password = object.value(QStringLiteral("password")).toString();
    configuration.senderName = object.value(QStringLiteral("senderName"))
                                   .toString(QStringLiteral("LibrAI Nexus"))
                                   .trimmed();
    configuration.senderEmail = object.value(QStringLiteral("senderEmail"))
                                    .toString(configuration.userName)
                                    .trimmed();

    if (!configuration.enabled) {
        errorMessage = QStringLiteral("邮箱验证码服务在 Config/email.json 中处于禁用状态。");
        return false;
    }
    if (configuration.host.isEmpty() || configuration.port == 0
        || configuration.userName.isEmpty() || configuration.password.isEmpty()
        || !isEmailValid(configuration.senderEmail)) {
        errorMessage = QStringLiteral("邮箱配置不完整，请检查 SMTP 主机、端口、账号、授权码和发件地址。");
        return false;
    }
    if (configuration.security != QStringLiteral("ssl")
        && configuration.security != QStringLiteral("starttls")
        && configuration.security != QStringLiteral("none")) {
        errorMessage = QStringLiteral("security 只能填写 ssl、starttls 或 none。");
        return false;
    }
    return true;
}

bool EmailVerificationService::canSendAgain(const QString &key, int &remainingSeconds) const
{
    const auto iterator = m_challenges.constFind(key);
    if (iterator == m_challenges.constEnd() || !iterator->sentAt.isValid()) {
        remainingSeconds = 0;
        return true;
    }

    const qint64 elapsed = iterator->sentAt.secsTo(QDateTime::currentDateTimeUtc());
    if (elapsed >= kResendIntervalSeconds) {
        remainingSeconds = 0;
        return true;
    }

    remainingSeconds = qMax(1, kResendIntervalSeconds - int(elapsed));
    return false;
}

void EmailVerificationService::beginSend(const QString &recipient,
                                         const QString &recipientName,
                                         const QString &purpose,
                                         const QString &challengeKey,
                                         bool passwordPurpose)
{
    SmtpConfiguration configuration;
    QString configurationError;
    if (!loadConfiguration(configuration, configurationError)) {
        emit sendFailed(configurationError);
        return;
    }

    const QString code = generateCode();
    const QString safeName = recipientName.trimmed().isEmpty()
                                 ? QStringLiteral("读者")
                                 : recipientName.trimmed();
    const QString purposeText = passwordPurpose
                                    ? QStringLiteral("修改登录密码")
                                    : QStringLiteral("注册读者账号");
    const QString subject = QStringLiteral("LibrAI Nexus %1验证码").arg(purposeText);
    const QString htmlBody = QStringLiteral(
        "<div style=\"font-family:'Microsoft YaHei',Arial,sans-serif;color:#384238;line-height:1.7\">"
        "<h2 style=\"color:#526947\">LibrAI Nexus 邮箱验证</h2>"
        "<p>%1，你正在进行<strong>%2</strong>。</p>"
        "<div style=\"display:inline-block;padding:14px 24px;margin:12px 0;"
        "font-size:30px;font-weight:700;letter-spacing:8px;color:#526947;"
        "background:#EEF3E6;border:1px solid #A6B89A;border-radius:12px\">%3</div>"
        "<p>验证码在 %4 分钟内有效，请勿转发给他人。</p>"
        "<p style=\"color:#8A9386;font-size:12px\">如果不是你本人操作，可以忽略本邮件。</p>"
        "</div>")
                                 .arg(htmlEscape(safeName),
                                      htmlEscape(purposeText),
                                      code,
                                      QString::number(kCodeValidityMinutes));

    setBusy(true);

    QThread *worker = QThread::create([this,
                                       configuration,
                                       recipient,
                                       purpose,
                                       challengeKey,
                                       passwordPurpose,
                                       code,
                                       subject,
                                       htmlBody]() {
        QString errorMessage;
        const bool sent = sendEmail(configuration,
                                    recipient,
                                    subject,
                                    htmlBody,
                                    errorMessage);

        QMetaObject::invokeMethod(this,
                                  [this,
                                   sent,
                                   errorMessage,
                                   recipient,
                                   purpose,
                                   challengeKey,
                                   passwordPurpose,
                                   code]() {
            setBusy(false);
            if (!sent) {
                emit sendFailed(errorMessage);
                return;
            }

            Challenge challenge;
            challenge.digest = digestCode(challengeKey, code);
            challenge.sentAt = QDateTime::currentDateTimeUtc();
            challenge.expiresAt = challenge.sentAt.addSecs(kCodeValidityMinutes * 60);
            challenge.attemptsLeft = 5;
            m_challenges.insert(challengeKey, challenge);

            if (passwordPurpose) {
                emit passwordCodeSent(maskEmail(recipient),
                                      kCodeValidityMinutes,
                                      QStringLiteral("验证码已发送到 %1。")
                                          .arg(maskEmail(recipient)));
            } else {
                emit registrationCodeSent(recipient,
                                          kCodeValidityMinutes,
                                          QStringLiteral("验证码已发送，请在 %1 分钟内完成注册。")
                                              .arg(kCodeValidityMinutes));
            }
        },
                                  Qt::QueuedConnection);
    });
    connect(worker, &QThread::finished, worker, &QObject::deleteLater);
    worker->start();
}

bool EmailVerificationService::verifyChallenge(const QString &key,
                                                const QString &code,
                                                bool consume,
                                                QString *errorMessage)
{
    const QString normalizedCode = code.trimmed();
    static const QRegularExpression codeExpression(QStringLiteral("^[0-9]{6}$"));
    if (!codeExpression.match(normalizedCode).hasMatch()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("请输入 6 位数字邮箱验证码。");
        }
        return false;
    }

    auto iterator = m_challenges.find(key);
    if (iterator == m_challenges.end()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("请先获取邮箱验证码。");
        }
        return false;
    }

    if (QDateTime::currentDateTimeUtc() > iterator->expiresAt) {
        m_challenges.erase(iterator);
        if (errorMessage) {
            *errorMessage = QStringLiteral("邮箱验证码已过期，请重新获取。");
        }
        return false;
    }

    if (iterator->attemptsLeft <= 0) {
        m_challenges.erase(iterator);
        if (errorMessage) {
            *errorMessage = QStringLiteral("验证码错误次数过多，请重新获取。");
        }
        return false;
    }

    if (digestCode(key, normalizedCode) != iterator->digest) {
        iterator->attemptsLeft -= 1;
        if (errorMessage) {
            *errorMessage = iterator->attemptsLeft > 0
                                ? QStringLiteral("邮箱验证码不正确，还可尝试 %1 次。")
                                      .arg(iterator->attemptsLeft)
                                : QStringLiteral("验证码错误次数过多，请重新获取。");
        }
        if (iterator->attemptsLeft <= 0) {
            m_challenges.erase(iterator);
        }
        return false;
    }

    if (consume) {
        m_challenges.erase(iterator);
    }
    if (errorMessage) {
        errorMessage->clear();
    }
    return true;
}

bool EmailVerificationService::sendEmail(const SmtpConfiguration &configuration,
                                         const QString &recipient,
                                         const QString &subject,
                                         const QString &htmlBody,
                                         QString &errorMessage)
{
    if (!QSslSocket::supportsSsl() && configuration.security != QStringLiteral("none")) {
        errorMessage = QStringLiteral("当前 Qt 运行环境缺少可用的 SSL 后端，无法建立安全 SMTP 连接。");
        return false;
    }

    QSslSocket socket;
    if (configuration.security == QStringLiteral("ssl")) {
        socket.connectToHostEncrypted(configuration.host, configuration.port);
        if (!socket.waitForEncrypted(kSocketTimeoutMs)) {
            errorMessage = QStringLiteral("SMTP SSL 连接失败：%1").arg(socket.errorString());
            return false;
        }
    } else {
        socket.connectToHost(configuration.host, configuration.port);
        if (!socket.waitForConnected(kSocketTimeoutMs)) {
            errorMessage = QStringLiteral("SMTP 连接失败：%1").arg(socket.errorString());
            return false;
        }
    }

    QByteArray greeting;
    if (!readSmtpResponse(socket, {220}, greeting, errorMessage)) {
        return false;
    }

    const QByteArray clientName = QByteArray("LibrAI-Nexus");
    if (!sendSmtpCommand(socket,
                         QByteArray("EHLO ") + clientName + QByteArray("\r\n"),
                         {250},
                         errorMessage)) {
        return false;
    }

    if (configuration.security == QStringLiteral("starttls")) {
        if (!sendSmtpCommand(socket, QByteArray("STARTTLS\r\n"), {220}, errorMessage)) {
            return false;
        }
        socket.startClientEncryption();
        if (!socket.waitForEncrypted(kSocketTimeoutMs)) {
            errorMessage = QStringLiteral("SMTP STARTTLS 握手失败：%1").arg(socket.errorString());
            return false;
        }
        if (!sendSmtpCommand(socket,
                             QByteArray("EHLO ") + clientName + QByteArray("\r\n"),
                             {250},
                             errorMessage)) {
            return false;
        }
    }

    if (!sendSmtpCommand(socket, QByteArray("AUTH LOGIN\r\n"), {334}, errorMessage)
        || !sendSmtpCommand(socket,
                            configuration.userName.toUtf8().toBase64() + QByteArray("\r\n"),
                            {334},
                            errorMessage)
        || !sendSmtpCommand(socket,
                            configuration.password.toUtf8().toBase64() + QByteArray("\r\n"),
                            {235},
                            errorMessage)) {
        return false;
    }

    if (!sendSmtpCommand(socket,
                         QByteArray("MAIL FROM:<") + configuration.senderEmail.toUtf8()
                             + QByteArray(">\r\n"),
                         {250},
                         errorMessage)
        || !sendSmtpCommand(socket,
                            QByteArray("RCPT TO:<") + recipient.toUtf8() + QByteArray(">\r\n"),
                            {250, 251},
                            errorMessage)
        || !sendSmtpCommand(socket, QByteArray("DATA\r\n"), {354}, errorMessage)) {
        return false;
    }

    QByteArray message;
    message += QByteArray("Date: ")
               + QLocale::c()
                     .toString(QDateTime::currentDateTimeUtc(),
                               QStringLiteral("ddd, dd MMM yyyy HH:mm:ss '+0000'"))
                     .toLatin1()
               + QByteArray("\r\n");
    message += QByteArray("From: ") + encodedHeader(configuration.senderName)
               + QByteArray(" <") + configuration.senderEmail.toUtf8() + QByteArray(">\r\n");
    message += QByteArray("To: <") + recipient.toUtf8() + QByteArray(">\r\n");
    message += QByteArray("Subject: ") + encodedHeader(subject) + QByteArray("\r\n");
    message += QByteArray("Message-ID: <")
               + QUuid::createUuid().toString(QUuid::WithoutBraces).toUtf8()
               + QByteArray("@librai-nexus.local>\r\n");
    message += QByteArray("MIME-Version: 1.0\r\n");
    message += QByteArray("Content-Type: text/html; charset=UTF-8\r\n");
    message += QByteArray("Content-Transfer-Encoding: 8bit\r\n\r\n");

    QByteArray body = htmlBody.toUtf8();
    body.replace("\r\n", "\n");
    body.replace('\r', '\n');
    QList<QByteArray> lines = body.split('\n');
    for (QByteArray &line : lines) {
        if (line.startsWith('.')) {
            line.prepend('.');
        }
    }
    message += lines.join("\r\n");
    message += QByteArray("\r\n.\r\n");

    if (!sendSmtpCommand(socket, message, {250}, errorMessage)) {
        return false;
    }

    QString ignoredError;
    sendSmtpCommand(socket, QByteArray("QUIT\r\n"), {221}, ignoredError);
    socket.disconnectFromHost();
    return true;
}

QString EmailVerificationService::makeChallengeKey(const QString &purpose,
                                                   const QString &email,
                                                   int userId)
{
    return QStringLiteral("%1|%2|%3")
        .arg(purpose.trimmed().toLower())
        .arg(QString::number(qMax(0, userId)))
        .arg(email.trimmed().toLower());
}

QString EmailVerificationService::generateCode()
{
    const quint32 number = QRandomGenerator::system()->bounded(100000u, 1000000u);
    return QString::number(number).rightJustified(6, QLatin1Char('0'));
}

QString EmailVerificationService::digestCode(const QString &key, const QString &code)
{
    return QString::fromLatin1(
        QCryptographicHash::hash((key + QLatin1Char('|') + code).toUtf8(),
                                 QCryptographicHash::Sha256)
            .toHex());
}

QString EmailVerificationService::maskEmail(const QString &email)
{
    const int atIndex = email.indexOf(QLatin1Char('@'));
    if (atIndex <= 0) {
        return email;
    }

    const QString local = email.left(atIndex);
    const QString domain = email.mid(atIndex);
    if (local.size() <= 2) {
        return local.left(1) + QStringLiteral("***") + domain;
    }
    return local.left(2) + QStringLiteral("***") + local.right(1) + domain;
}

bool EmailVerificationService::isEmailValid(const QString &email)
{
    static const QRegularExpression expression(
        QStringLiteral("^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\\.[A-Za-z]{2,}$"));
    return expression.match(email.trimmed()).hasMatch();
}

QString EmailVerificationService::htmlEscape(const QString &value)
{
    return value.toHtmlEscaped();
}
