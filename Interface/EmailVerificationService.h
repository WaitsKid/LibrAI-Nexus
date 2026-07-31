#pragma once

#include <QDateTime>
#include <QHash>
#include <QObject>
#include <QString>
#include <qqmlintegration.h>

class EmailVerificationService : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(EmailVerificationService)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool configured READ configured NOTIFY configurationChanged)
    Q_PROPERTY(QString configurationFilePath READ configurationFilePath CONSTANT)

public:
    explicit EmailVerificationService(QObject *parent = nullptr);
    ~EmailVerificationService() override;

    static EmailVerificationService *instance();

    bool busy() const;
    bool configured() const;
    QString configurationFilePath() const;

    Q_INVOKABLE void requestRegistrationCode(const QString &account, const QString &email);
    Q_INVOKABLE void requestPasswordChangeCode();

    bool verifyRegistrationCode(const QString &email,
                                const QString &code,
                                bool consume,
                                QString *errorMessage = nullptr);
    bool verifyPasswordChangeCode(int userId,
                                  const QString &email,
                                  const QString &code,
                                  bool consume,
                                  QString *errorMessage = nullptr);

signals:
    void busyChanged();
    void configurationChanged();
    void registrationCodeSent(const QString &email, int expiresMinutes, const QString &message);
    void passwordCodeSent(const QString &maskedEmail, int expiresMinutes, const QString &message);
    void sendFailed(const QString &message);

private:
    struct SmtpConfiguration {
        bool enabled = false;
        QString host;
        quint16 port = 465;
        QString security = QStringLiteral("ssl");
        QString userName;
        QString password;
        QString senderName = QStringLiteral("LibrAI Nexus");
        QString senderEmail;
    };

    struct Challenge {
        QString digest;
        QDateTime expiresAt;
        QDateTime sentAt;
        int attemptsLeft = 5;
    };

    static EmailVerificationService *s_instance;

    void setBusy(bool busy);
    bool loadConfiguration(SmtpConfiguration &configuration, QString &errorMessage) const;
    bool canSendAgain(const QString &key, int &remainingSeconds) const;
    void beginSend(const QString &recipient,
                   const QString &recipientName,
                   const QString &purpose,
                   const QString &challengeKey,
                   bool passwordPurpose);

    bool verifyChallenge(const QString &key,
                         const QString &code,
                         bool consume,
                         QString *errorMessage);

    static bool sendEmail(const SmtpConfiguration &configuration,
                          const QString &recipient,
                          const QString &subject,
                          const QString &htmlBody,
                          QString &errorMessage);
    static QString makeChallengeKey(const QString &purpose,
                                    const QString &email,
                                    int userId = 0);
    static QString generateCode();
    static QString digestCode(const QString &key, const QString &code);
    static QString maskEmail(const QString &email);
    static bool isEmailValid(const QString &email);
    static QString htmlEscape(const QString &value);

    bool m_busy = false;
    QHash<QString, Challenge> m_challenges;
};
