#include "SessionManager.h"

SessionManager *SessionManager::s_instance = nullptr;

SessionManager::SessionManager(QObject *parent)
    : QObject(parent)
{
    s_instance = this;
}

SessionManager *SessionManager::instance()
{
    return s_instance;
}

bool SessionManager::loggedIn() const
{
    return m_loggedIn;
}

bool SessionManager::admin() const
{
    return m_role.compare(QStringLiteral("admin"), Qt::CaseInsensitive) == 0;
}

int SessionManager::userId() const
{
    return m_userId;
}

QString SessionManager::account() const
{
    return m_account;
}

QString SessionManager::name() const
{
    return m_name;
}

QString SessionManager::role() const
{
    return m_role;
}

QString SessionManager::avatar() const
{
    return m_avatar;
}

void SessionManager::beginSession(const QVariantMap &userData)
{
    m_userId = userData.value(QStringLiteral("id")).toInt();
    m_account = userData.value(QStringLiteral("account")).toString();
    m_name = userData.value(QStringLiteral("name")).toString();
    m_role = userData.value(QStringLiteral("role")).toString();
    m_avatar = userData.value(QStringLiteral("avatar")).toString();
    m_loggedIn = true;
    emit sessionChanged();
}

void SessionManager::updateIdentity(const QString &name, const QString &avatar)
{
    const QString normalizedName = name.trimmed();
    if (!normalizedName.isEmpty()) {
        m_name = normalizedName;
    }
    m_avatar = avatar.trimmed();
    emit sessionChanged();
}

void SessionManager::logout()
{
    m_loggedIn = false;
    m_userId = 0;
    m_account.clear();
    m_name.clear();
    m_role.clear();
    m_avatar.clear();
    emit sessionChanged();
    emit loggedOut();
}
