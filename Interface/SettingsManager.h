#pragma once

#include <QObject>
#include <qqmlintegration.h>

class SettingsManager : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(SettingsManager)

    Q_PROPERTY(bool rememberAccount READ rememberAccount NOTIFY loginPreferenceChanged)
    Q_PROPERTY(QString rememberedAccount READ rememberedAccount NOTIFY loginPreferenceChanged)
    Q_PROPERTY(double interfaceScale READ interfaceScale NOTIFY interfaceScaleChanged)
    Q_PROPERTY(bool animationsEnabled READ animationsEnabled NOTIFY animationsEnabledChanged)
    Q_PROPERTY(QString defaultReaderPage READ defaultReaderPage NOTIFY defaultPageChanged)
    Q_PROPERTY(QString defaultAdminPage READ defaultAdminPage NOTIFY defaultPageChanged)
    Q_PROPERTY(QString cachePath READ cachePath CONSTANT)

public:
    explicit SettingsManager(QObject *parent = nullptr);

    static SettingsManager *instance();

    bool rememberAccount() const;
    QString rememberedAccount() const;
    double interfaceScale() const;
    bool animationsEnabled() const;
    QString defaultReaderPage() const;
    QString defaultAdminPage() const;
    QString cachePath() const;

    Q_INVOKABLE void saveLoginPreference(const QString &account, bool remember);
    Q_INVOKABLE void clearLoginPreference();
    Q_INVOKABLE void setInterfaceScale(double scale);
    Q_INVOKABLE void setAnimationsEnabled(bool enabled);
    Q_INVOKABLE void setDefaultPage(const QString &pageKey, bool adminRole);
    Q_INVOKABLE void clearLocalCache();

signals:
    void loginPreferenceChanged();
    void interfaceScaleChanged();
    void animationsEnabledChanged();
    void defaultPageChanged();
    void actionSucceeded(const QString &message);
    void actionFailed(const QString &message);

private:
    static bool isAllowedDefaultPage(const QString &pageKey, bool adminRole);
    static double normalizedScale(double scale);

    static SettingsManager *s_instance;

    bool m_rememberAccount = false;
    QString m_rememberedAccount;
    double m_interfaceScale = 1.0;
    bool m_animationsEnabled = true;
    QString m_defaultReaderPage = QStringLiteral("home");
    QString m_defaultAdminPage = QStringLiteral("overview");
};
