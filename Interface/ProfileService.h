#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <qqmlintegration.h>

class ProfileService : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(ProfileService)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(QVariantMap profile READ profile NOTIFY profileChanged)
    Q_PROPERTY(QVariantMap readingSummary READ readingSummary NOTIFY profileChanged)
    Q_PROPERTY(QVariantList monthlyTrend READ monthlyTrend NOTIFY profileChanged)
    Q_PROPERTY(QVariantList recentBorrows READ recentBorrows NOTIFY profileChanged)

public:
    explicit ProfileService(QObject *parent = nullptr);

    bool busy() const;
    QString lastError() const;
    QVariantMap profile() const;
    QVariantMap readingSummary() const;
    QVariantList monthlyTrend() const;
    QVariantList recentBorrows() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void updateProfile(const QString &name,
                                   const QString &className,
                                   const QString &email,
                                   const QString &phone,
                                   const QString &avatar);
    Q_INVOKABLE void changePassword(const QString &currentPassword,
                                    const QString &newPassword,
                                    const QString &confirmPassword,
                                    const QString &emailCode);

signals:
    void busyChanged();
    void lastErrorChanged();
    void profileChanged();
    void actionSucceeded(const QString &message);
    void actionFailed(const QString &message);

private:
    void setBusy(bool busy);
    void setLastError(const QString &message);
    void fail(const QString &message);
    void succeed(const QString &message);

    static QString createSalt();
    static QString hashPassword(const QString &password, const QString &salt);
    static bool isEmailValid(const QString &email);
    static bool isPhoneValid(const QString &phone);

    bool m_busy = false;
    QString m_lastError;
    QVariantMap m_profile;
    QVariantMap m_readingSummary;
    QVariantList m_monthlyTrend;
    QVariantList m_recentBorrows;
};
