#pragma once

#include <QObject>
#include <QVariantMap>
#include <qqmlintegration.h>

class SessionManager : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(SessionManager)

    Q_PROPERTY(bool loggedIn READ loggedIn NOTIFY sessionChanged)
    Q_PROPERTY(bool admin READ admin NOTIFY sessionChanged)
    Q_PROPERTY(int userId READ userId NOTIFY sessionChanged)
    Q_PROPERTY(QString account READ account NOTIFY sessionChanged)
    Q_PROPERTY(QString name READ name NOTIFY sessionChanged)
    Q_PROPERTY(QString role READ role NOTIFY sessionChanged)
    Q_PROPERTY(QString avatar READ avatar NOTIFY sessionChanged)

public:
    explicit SessionManager(QObject *parent = nullptr);

    static SessionManager *instance();

    bool loggedIn() const;
    bool admin() const;
    int userId() const;
    QString account() const;
    QString name() const;
    QString role() const;
    QString avatar() const;

    void beginSession(const QVariantMap &userData);
    void updateIdentity(const QString &name, const QString &avatar);
    Q_INVOKABLE void logout();

signals:
    void sessionChanged();
    void loggedOut();

private:
    static SessionManager *s_instance;

    bool m_loggedIn = false;
    int m_userId = 0;
    QString m_account;
    QString m_name;
    QString m_role;
    QString m_avatar;
};
