#pragma once

#include <QObject>
#include <qqmlintegration.h>

class AuthService : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(AuthService)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit AuthService(QObject *parent = nullptr);

    bool busy() const;

    Q_INVOKABLE void login(const QString &account,
                           const QString &password,
                           bool rememberAccount);
    Q_INVOKABLE void registerReader(const QString &account,
                                    const QString &name,
                                    const QString &className,
                                    const QString &email,
                                    const QString &phone,
                                    const QString &password,
                                    const QString &emailCode);

signals:
    void busyChanged();
    void loginSucceeded(const QString &displayName, const QString &role);
    void loginFailed(const QString &message);
    void registrationSucceeded();
    void registrationFailed(const QString &message);

private:
    void setBusy(bool busy);
    static QString createSalt();
    static QString hashPassword(const QString &password, const QString &salt);
    static bool isEmailValid(const QString &email);

    bool m_busy = false;
};
