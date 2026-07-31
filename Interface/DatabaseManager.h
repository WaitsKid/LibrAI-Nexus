#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <qqmlintegration.h>

class DatabaseManager : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(DatabaseManager)

    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool driverAvailable READ driverAvailable NOTIFY driverAvailableChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(QString host READ host NOTIFY configurationChanged)
    Q_PROPERTY(int port READ port NOTIFY configurationChanged)
    Q_PROPERTY(QString databaseName READ databaseName NOTIFY configurationChanged)
    Q_PROPERTY(QString userName READ userName NOTIFY configurationChanged)
    Q_PROPERTY(QString configurationFilePath READ configurationFilePath CONSTANT)

public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager() override;

    static DatabaseManager *instance();

    bool connected() const;
    bool busy() const;
    bool driverAvailable() const;
    QString lastError() const;
    QString host() const;
    int port() const;
    QString databaseName() const;
    QString userName() const;
    QString configurationFilePath() const;

    QSqlDatabase database() const;

    Q_INVOKABLE bool connectToDatabase();
    Q_INVOKABLE void disconnectFromDatabase();
    Q_INVOKABLE bool saveConfiguration(const QString &host,
                                       int port,
                                       const QString &databaseName,
                                       const QString &userName,
                                       const QString &password);
    Q_INVOKABLE QString connectionDescription() const;
    Q_INVOKABLE QStringList availableSqlDrivers() const;

signals:
    void connectedChanged();
    void busyChanged();
    void driverAvailableChanged();
    void lastErrorChanged();
    void configurationChanged();
    void connectionSucceeded();
    void connectionFailed(const QString &message);

private:
    void loadConfiguration();
    bool readConfigurationFile(const QString &path);
    void setConnected(bool connected);
    void setBusy(bool busy);
    void setLastError(const QString &error);
    static QString connectionName();

    static DatabaseManager *s_instance;

    QSqlDatabase m_database;
    bool m_connected = false;
    bool m_busy = false;
    bool m_driverAvailable = false;
    QString m_lastError;
    QString m_host = QStringLiteral("127.0.0.1");
    int m_port = 3306;
    QString m_databaseName = QStringLiteral("librai_nexus");
    QString m_userName = QStringLiteral("root");
    QString m_password;
};
