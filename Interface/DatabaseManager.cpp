#include "DatabaseManager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>

DatabaseManager *DatabaseManager::s_instance = nullptr;

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent)
{
    s_instance = this;
    m_driverAvailable = QSqlDatabase::isDriverAvailable(QStringLiteral("QMYSQL"));
    loadConfiguration();
}

DatabaseManager::~DatabaseManager()
{
    disconnectFromDatabase();
    if (s_instance == this) {
        s_instance = nullptr;
    }
}

DatabaseManager *DatabaseManager::instance()
{
    return s_instance;
}

bool DatabaseManager::connected() const
{
    return m_connected;
}

bool DatabaseManager::busy() const
{
    return m_busy;
}

bool DatabaseManager::driverAvailable() const
{
    return m_driverAvailable;
}

QString DatabaseManager::lastError() const
{
    return m_lastError;
}

QString DatabaseManager::host() const
{
    return m_host;
}

int DatabaseManager::port() const
{
    return m_port;
}

QString DatabaseManager::databaseName() const
{
    return m_databaseName;
}

QString DatabaseManager::userName() const
{
    return m_userName;
}

QString DatabaseManager::configurationFilePath() const
{
#ifdef LIBRAI_PROJECT_DIR
    const QString projectConfig = QDir(QString::fromUtf8(LIBRAI_PROJECT_DIR))
                                      .filePath(QStringLiteral("Config/database.json"));
    if (QFileInfo::exists(projectConfig)) {
        return QDir::cleanPath(projectConfig);
    }
#endif

    const QString executableConfig = QDir(QCoreApplication::applicationDirPath())
                                         .filePath(QStringLiteral("Config/database.json"));
    if (QFileInfo::exists(executableConfig)) {
        return QDir::cleanPath(executableConfig);
    }

    const QString userDirectory = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    return QDir(userDirectory).filePath(QStringLiteral("database.json"));
}

QSqlDatabase DatabaseManager::database() const
{
    return m_database;
}

bool DatabaseManager::connectToDatabase()
{
    if (m_busy) {
        return false;
    }

    if (m_database.isValid() && m_database.isOpen()) {
        setConnected(true);
        return true;
    }

    setBusy(true);
    setLastError(QString());

    m_driverAvailable = QSqlDatabase::isDriverAvailable(QStringLiteral("QMYSQL"));
    emit driverAvailableChanged();

    if (!m_driverAvailable) {
        const QString message = QStringLiteral(
            "当前 Qt 环境缺少 QMYSQL 驱动。请确认 sqldrivers 目录中存在 qsqlmysql.dll，"
            "并且 MySQL 客户端动态库可被程序找到。可用驱动：%1")
                                    .arg(QSqlDatabase::drivers().join(QStringLiteral(", ")));
        setLastError(message);
        setConnected(false);
        setBusy(false);
        emit connectionFailed(message);
        return false;
    }

    disconnectFromDatabase();

    m_database = QSqlDatabase::addDatabase(QStringLiteral("QMYSQL"), connectionName());
    m_database.setHostName(m_host);
    m_database.setPort(m_port);
    m_database.setDatabaseName(m_databaseName);
    m_database.setUserName(m_userName);
    m_database.setPassword(m_password);
    m_database.setConnectOptions(QStringLiteral("MYSQL_OPT_CONNECT_TIMEOUT=5"));

    if (!m_database.open()) {
        const QString message = m_database.lastError().text();
        setLastError(message);
        setConnected(false);
        setBusy(false);
        emit connectionFailed(message);
        return false;
    }

    QSqlQuery pingQuery(m_database);
    if (!pingQuery.exec(QStringLiteral("SELECT 1"))) {
        const QString message = pingQuery.lastError().text();
        setLastError(message);
        disconnectFromDatabase();
        setBusy(false);
        emit connectionFailed(message);
        return false;
    }

    setConnected(true);
    setBusy(false);
    emit connectionSucceeded();
    return true;
}

void DatabaseManager::disconnectFromDatabase()
{
    if (m_database.isValid()) {
        m_database.close();
        m_database = QSqlDatabase();
    }

    if (QSqlDatabase::contains(connectionName())) {
        QSqlDatabase::removeDatabase(connectionName());
    }

    setConnected(false);
}

bool DatabaseManager::saveConfiguration(const QString &host,
                                        int port,
                                        const QString &databaseName,
                                        const QString &userName,
                                        const QString &password)
{
    const QString normalizedHost = host.trimmed();
    const QString normalizedDatabase = databaseName.trimmed();
    const QString normalizedUser = userName.trimmed();

    if (normalizedHost.isEmpty() || normalizedDatabase.isEmpty() || normalizedUser.isEmpty()) {
        setLastError(QStringLiteral("主机、数据库名称和用户名不能为空。"));
        return false;
    }

    if (port <= 0 || port > 65535) {
        setLastError(QStringLiteral("数据库端口必须位于 1 到 65535 之间。"));
        return false;
    }

    m_host = normalizedHost;
    m_port = port;
    m_databaseName = normalizedDatabase;
    m_userName = normalizedUser;
    if (!password.isEmpty()) {
        m_password = password;
    }

    const QString filePath = configurationFilePath();
    QDir().mkpath(QFileInfo(filePath).absolutePath());

    QJsonObject object;
    object.insert(QStringLiteral("host"), m_host);
    object.insert(QStringLiteral("port"), m_port);
    object.insert(QStringLiteral("database"), m_databaseName);
    object.insert(QStringLiteral("username"), m_userName);
    object.insert(QStringLiteral("password"), m_password);

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        setLastError(QStringLiteral("无法写入数据库配置文件：%1").arg(file.errorString()));
        return false;
    }

    file.write(QJsonDocument(object).toJson(QJsonDocument::Indented));
    file.close();

    emit configurationChanged();
    disconnectFromDatabase();
    setLastError(QString());
    return true;
}

QString DatabaseManager::connectionDescription() const
{
    return QStringLiteral("%1:%2 / %3 / %4")
        .arg(m_host)
        .arg(m_port)
        .arg(m_databaseName)
        .arg(m_userName);
}

QStringList DatabaseManager::availableSqlDrivers() const
{
    return QSqlDatabase::drivers();
}

void DatabaseManager::loadConfiguration()
{
    const QString primaryConfig = configurationFilePath();
    if (QFile::exists(primaryConfig) && readConfigurationFile(primaryConfig)) {
        emit configurationChanged();
        return;
    }

#ifdef LIBRAI_PROJECT_DIR
    const QString projectExample = QDir(QString::fromUtf8(LIBRAI_PROJECT_DIR))
                                       .filePath(QStringLiteral("Config/database.example.json"));
    if (QFile::exists(projectExample) && readConfigurationFile(projectExample)) {
        emit configurationChanged();
        return;
    }
#endif

    const QString executableExample = QDir(QCoreApplication::applicationDirPath())
                                          .filePath(QStringLiteral("Config/database.example.json"));
    if (QFile::exists(executableExample)) {
        readConfigurationFile(executableExample);
    }

    emit configurationChanged();
}

bool DatabaseManager::readConfigurationFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        return false;
    }

    const QJsonObject object = document.object();
    m_host = object.value(QStringLiteral("host")).toString(m_host);
    m_port = object.value(QStringLiteral("port")).toInt(m_port);
    m_databaseName = object.value(QStringLiteral("database")).toString(m_databaseName);
    m_userName = object.value(QStringLiteral("username")).toString(m_userName);
    m_password = object.value(QStringLiteral("password")).toString(m_password);
    return true;
}

void DatabaseManager::setConnected(bool connected)
{
    if (m_connected == connected) {
        return;
    }
    m_connected = connected;
    emit connectedChanged();
}

void DatabaseManager::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void DatabaseManager::setLastError(const QString &error)
{
    if (m_lastError == error) {
        return;
    }
    m_lastError = error;
    emit lastErrorChanged();
}

QString DatabaseManager::connectionName()
{
    return QStringLiteral("librai_nexus_main_connection");
}
