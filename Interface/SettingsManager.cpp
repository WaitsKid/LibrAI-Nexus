#include "SettingsManager.h"

#include <QDir>
#include <QList>
#include <QSettings>
#include <QStandardPaths>
#include <QStringList>
#include <QtGlobal>

SettingsManager *SettingsManager::s_instance = nullptr;

SettingsManager::SettingsManager(QObject *parent)
    : QObject(parent)
{
    s_instance = this;

    QSettings settings;
    m_rememberAccount = settings.value(QStringLiteral("login/rememberAccount"), false).toBool();
    m_rememberedAccount = settings.value(QStringLiteral("login/account")).toString();
    m_interfaceScale = normalizedScale(
        settings.value(QStringLiteral("appearance/interfaceScale"), 1.0).toDouble());
    m_animationsEnabled = settings.value(QStringLiteral("appearance/animationsEnabled"), true).toBool();

    const QString readerPage = settings.value(QStringLiteral("navigation/defaultReaderPage"),
                                              QStringLiteral("home")).toString();
    const QString adminPage = settings.value(QStringLiteral("navigation/defaultAdminPage"),
                                             QStringLiteral("overview")).toString();
    m_defaultReaderPage = isAllowedDefaultPage(readerPage, false)
                              ? readerPage
                              : QStringLiteral("home");
    m_defaultAdminPage = isAllowedDefaultPage(adminPage, true)
                             ? adminPage
                             : QStringLiteral("overview");
}

SettingsManager *SettingsManager::instance()
{
    return s_instance;
}

bool SettingsManager::rememberAccount() const
{
    return m_rememberAccount;
}

QString SettingsManager::rememberedAccount() const
{
    return m_rememberedAccount;
}

double SettingsManager::interfaceScale() const
{
    return m_interfaceScale;
}

bool SettingsManager::animationsEnabled() const
{
    return m_animationsEnabled;
}

QString SettingsManager::defaultReaderPage() const
{
    return m_defaultReaderPage;
}

QString SettingsManager::defaultAdminPage() const
{
    return m_defaultAdminPage;
}

QString SettingsManager::cachePath() const
{
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
}

void SettingsManager::saveLoginPreference(const QString &account, bool remember)
{
    m_rememberAccount = remember;
    m_rememberedAccount = remember ? account.trimmed() : QString();

    QSettings settings;
    settings.setValue(QStringLiteral("login/rememberAccount"), m_rememberAccount);
    settings.setValue(QStringLiteral("login/account"), m_rememberedAccount);
    emit loginPreferenceChanged();
}

void SettingsManager::clearLoginPreference()
{
    saveLoginPreference(QString(), false);
}

void SettingsManager::setInterfaceScale(double scale)
{
    const double value = normalizedScale(scale);
    if (qFuzzyCompare(m_interfaceScale, value)) {
        return;
    }

    m_interfaceScale = value;
    QSettings settings;
    settings.setValue(QStringLiteral("appearance/interfaceScale"), m_interfaceScale);
    emit interfaceScaleChanged();
}

void SettingsManager::setAnimationsEnabled(bool enabled)
{
    if (m_animationsEnabled == enabled) {
        return;
    }

    m_animationsEnabled = enabled;
    QSettings settings;
    settings.setValue(QStringLiteral("appearance/animationsEnabled"), m_animationsEnabled);
    emit animationsEnabledChanged();
}

void SettingsManager::setDefaultPage(const QString &pageKey, bool adminRole)
{
    const QString normalized = pageKey.trimmed();
    if (!isAllowedDefaultPage(normalized, adminRole)) {
        emit actionFailed(QStringLiteral("默认页面设置无效。"));
        return;
    }

    QSettings settings;
    if (adminRole) {
        if (m_defaultAdminPage == normalized) {
            return;
        }
        m_defaultAdminPage = normalized;
        settings.setValue(QStringLiteral("navigation/defaultAdminPage"), m_defaultAdminPage);
    } else {
        if (m_defaultReaderPage == normalized) {
            return;
        }
        m_defaultReaderPage = normalized;
        settings.setValue(QStringLiteral("navigation/defaultReaderPage"), m_defaultReaderPage);
    }

    emit defaultPageChanged();
}

void SettingsManager::clearLocalCache()
{
    const QString path = cachePath();
    if (path.isEmpty()) {
        emit actionFailed(QStringLiteral("无法获取本地缓存目录。"));
        return;
    }

    QDir directory(path);
    if (directory.exists() && !directory.removeRecursively()) {
        emit actionFailed(QStringLiteral("本地缓存清理失败，请关闭占用缓存的程序后重试。"));
        return;
    }

    if (!QDir().mkpath(path)) {
        emit actionFailed(QStringLiteral("缓存目录重新创建失败。"));
        return;
    }

    emit actionSucceeded(QStringLiteral("本地缓存已清理，账号偏好和数据库配置未被删除。"));
}

bool SettingsManager::isAllowedDefaultPage(const QString &pageKey, bool adminRole)
{
    static const QStringList readerPages = {
        QStringLiteral("home"),
        QStringLiteral("books"),
        QStringLiteral("myBorrows"),
        QStringLiteral("community"),
        QStringLiteral("notifications"),
        QStringLiteral("profile"),
        QStringLiteral("settings")
    };
    static const QStringList adminPages = {
        QStringLiteral("overview"),
        QStringLiteral("bookManage"),
        QStringLiteral("borrowAudit"),
        QStringLiteral("borrowRecords"),
        QStringLiteral("userManage"),
        QStringLiteral("categoryManage"),
        QStringLiteral("communityManage"),
        QStringLiteral("statistics"),
        QStringLiteral("settings")
    };
    return adminRole ? adminPages.contains(pageKey) : readerPages.contains(pageKey);
}

double SettingsManager::normalizedScale(double scale)
{
    const QList<double> allowed = {0.9, 1.0, 1.1, 1.2};
    double selected = 1.0;
    double distance = qAbs(scale - selected);
    for (double value : allowed) {
        const double currentDistance = qAbs(scale - value);
        if (currentDistance < distance) {
            distance = currentDistance;
            selected = value;
        }
    }
    return selected;
}
