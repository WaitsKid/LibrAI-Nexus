#include "AdminUserListModel.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariantMap>
#include <utility>

AdminUserListModel::AdminUserListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int AdminUserListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_users.size();
}

QVariant AdminUserListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_users.size()) {
        return {};
    }

    const UserItem &user = m_users.at(index.row());
    switch (role) {
    case UserIdRole: return user.id;
    case AccountRole: return user.account;
    case NameRole: return user.name;
    case ClassNameRole: return user.className;
    case EmailRole: return user.email;
    case PhoneRole: return user.phone;
    case AvatarRole: return user.avatar;
    case UserStatusRole: return user.status;
    case CreditScoreRole: return user.creditScore;
    case MemberLevelRole: return user.memberLevel;
    case CreatedAtRole: return user.createdAt;
    case LastLoginAtRole: return user.lastLoginAt;
    case BlacklistReasonRole: return user.blacklistReason;
    case CurrentBorrowCountRole: return user.currentBorrowCount;
    case PendingCountRole: return user.pendingCount;
    case OverdueCountRole: return user.overdueCount;
    case TotalBorrowCountRole: return user.totalBorrowCount;
    default: return {};
    }
}

QHash<int, QByteArray> AdminUserListModel::roleNames() const
{
    return {
        {UserIdRole, "userId"}, {AccountRole, "account"}, {NameRole, "name"},
        {ClassNameRole, "className"}, {EmailRole, "email"}, {PhoneRole, "phone"},
        {AvatarRole, "avatar"}, {UserStatusRole, "userStatus"},
        {CreditScoreRole, "creditScore"}, {MemberLevelRole, "memberLevel"},
        {CreatedAtRole, "createdAt"},
        {LastLoginAtRole, "lastLoginAt"}, {BlacklistReasonRole, "blacklistReason"},
        {CurrentBorrowCountRole, "currentBorrowCount"}, {PendingCountRole, "pendingCount"},
        {OverdueCountRole, "overdueCount"}, {TotalBorrowCountRole, "totalBorrowCount"}
    };
}

bool AdminUserListModel::busy() const { return m_busy; }
QString AdminUserListModel::lastError() const { return m_lastError; }
int AdminUserListModel::count() const { return m_users.size(); }
int AdminUserListModel::totalReaders() const { return m_totalReaders; }
int AdminUserListModel::activeReaders() const { return m_activeReaders; }
int AdminUserListModel::disabledReaders() const { return m_disabledReaders; }
int AdminUserListModel::blacklistedReaders() const { return m_blacklistedReaders; }

void AdminUserListModel::refresh()
{
    if (m_busy) return;
    setBusy(true);
    setLastError(QString());

    if (!ensureAdminDatabase() || !loadStatistics() || !loadUsers()) {
        setBusy(false);
        emit refreshFailed(m_lastError);
        return;
    }

    setBusy(false);
    emit refreshed();
}

void AdminUserListModel::applyFilters(const QString &searchText,
                                      const QString &statusMode,
                                      const QString &borrowMode,
                                      const QString &sortMode)
{
    m_searchText = searchText.trimmed();
    m_statusMode = statusMode == QStringLiteral("active")
                           || statusMode == QStringLiteral("disabled")
                           || statusMode == QStringLiteral("blacklisted")
                       ? statusMode : QStringLiteral("all");
    m_borrowMode = borrowMode == QStringLiteral("borrowing")
                           || borrowMode == QStringLiteral("overdue")
                           || borrowMode == QStringLiteral("none")
                       ? borrowMode : QStringLiteral("all");
    m_sortMode = sortMode == QStringLiteral("name")
                         || sortMode == QStringLiteral("creditLow")
                         || sortMode == QStringLiteral("borrowCount")
                     ? sortMode : QStringLiteral("latest");
    refresh();
}

QVariantMap AdminUserListModel::get(int row) const
{
    return row >= 0 && row < m_users.size() ? toMap(m_users.at(row)) : QVariantMap{};
}

bool AdminUserListModel::ensureAdminDatabase()
{
    const SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn() || !session->admin()) {
        setLastError(QStringLiteral("当前账号没有读者管理权限。"));
        return false;
    }
    DatabaseManager *manager = DatabaseManager::instance();
    if (!manager || !manager->connectToDatabase()) {
        setLastError(manager ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                             : QStringLiteral("数据库服务尚未初始化。"));
        return false;
    }
    return true;
}

bool AdminUserListModel::loadStatistics()
{
    QSqlQuery query(DatabaseManager::instance()->database());
    if (!query.exec(QStringLiteral(
            "SELECT COUNT(*) AS total_count, "
            "SUM(status = 'active') AS active_count, "
            "SUM(status = 'disabled') AS disabled_count, "
            "SUM(status = 'blacklisted') AS blacklisted_count "
            "FROM users WHERE role = 'reader'")) || !query.next()) {
        setLastError(QStringLiteral("读者统计加载失败：%1").arg(query.lastError().text()));
        return false;
    }
    m_totalReaders = query.value(QStringLiteral("total_count")).toInt();
    m_activeReaders = query.value(QStringLiteral("active_count")).toInt();
    m_disabledReaders = query.value(QStringLiteral("disabled_count")).toInt();
    m_blacklistedReaders = query.value(QStringLiteral("blacklisted_count")).toInt();
    emit statisticsChanged();
    return true;
}

bool AdminUserListModel::loadUsers()
{
    QStringList conditions{QStringLiteral("u.role = 'reader'")};
    if (m_statusMode != QStringLiteral("all")) {
        conditions << QStringLiteral("u.status = :status");
    }
    if (!m_searchText.isEmpty()) {
        conditions << QStringLiteral("(u.account LIKE :search_account OR u.name LIKE :search_name OR "
                                     "u.class_name LIKE :search_class OR u.email LIKE :search_email OR "
                                     "u.phone LIKE :search_phone)");
    }
    if (m_borrowMode == QStringLiteral("borrowing")) {
        conditions << QStringLiteral("COALESCE(bs.current_borrow_count, 0) > 0");
    } else if (m_borrowMode == QStringLiteral("overdue")) {
        conditions << QStringLiteral("COALESCE(bs.overdue_count, 0) > 0");
    } else if (m_borrowMode == QStringLiteral("none")) {
        conditions << QStringLiteral("COALESCE(bs.current_borrow_count, 0) = 0");
    }

    QString orderBy = QStringLiteral("u.created_at DESC, u.id DESC");
    if (m_sortMode == QStringLiteral("name")) orderBy = QStringLiteral("u.name ASC, u.id ASC");
    else if (m_sortMode == QStringLiteral("creditLow")) orderBy = QStringLiteral("u.credit_score ASC, u.id DESC");
    else if (m_sortMode == QStringLiteral("borrowCount")) orderBy = QStringLiteral("COALESCE(bs.total_borrow_count, 0) DESC, u.id DESC");

    const QString statement = QStringLiteral(
        "SELECT u.id, u.account, u.name, u.class_name, u.email, u.phone, u.avatar, "
        "u.status, u.credit_score, COALESCE(u.member_level, 'normal') AS member_level, "
        "u.created_at, u.last_login_at, u.blacklist_reason, "
        "COALESCE(bs.current_borrow_count, 0) AS current_borrow_count, "
        "COALESCE(bs.pending_count, 0) AS pending_count, "
        "COALESCE(bs.overdue_count, 0) AS overdue_count, "
        "COALESCE(bs.total_borrow_count, 0) AS total_borrow_count "
        "FROM users u LEFT JOIN ("
        "  SELECT user_id, "
        "  SUM(status IN ('borrowed','return_pending','renew_pending')) AS current_borrow_count, "
        "  SUM(status = 'pending') AS pending_count, "
        "  SUM(status IN ('borrowed','return_pending','renew_pending') AND due_time < NOW()) AS overdue_count, "
        "  COUNT(*) AS total_borrow_count "
        "  FROM borrow_records GROUP BY user_id"
        ") bs ON bs.user_id = u.id WHERE %1 ORDER BY %2")
                                  .arg(conditions.join(QStringLiteral(" AND ")), orderBy);

    QSqlQuery query(DatabaseManager::instance()->database());
    query.prepare(statement);
    if (m_statusMode != QStringLiteral("all")) query.bindValue(QStringLiteral(":status"), m_statusMode);
    if (!m_searchText.isEmpty()) {
        const QString pattern = QStringLiteral("%") + m_searchText + QStringLiteral("%");
        query.bindValue(QStringLiteral(":search_account"), pattern);
        query.bindValue(QStringLiteral(":search_name"), pattern);
        query.bindValue(QStringLiteral(":search_class"), pattern);
        query.bindValue(QStringLiteral(":search_email"), pattern);
        query.bindValue(QStringLiteral(":search_phone"), pattern);
    }
    if (!query.exec()) {
        setLastError(QStringLiteral("读者列表加载失败：%1").arg(query.lastError().text()));
        return false;
    }

    QVector<UserItem> users;
    while (query.next()) {
        UserItem user;
        user.id = query.value(QStringLiteral("id")).toInt();
        user.account = query.value(QStringLiteral("account")).toString();
        user.name = query.value(QStringLiteral("name")).toString();
        user.className = query.value(QStringLiteral("class_name")).toString();
        user.email = query.value(QStringLiteral("email")).toString();
        user.phone = query.value(QStringLiteral("phone")).toString();
        user.avatar = query.value(QStringLiteral("avatar")).toString();
        user.status = query.value(QStringLiteral("status")).toString();
        user.creditScore = query.value(QStringLiteral("credit_score")).toInt();
        user.memberLevel = query.value(QStringLiteral("member_level")).toString();
        user.createdAt = query.value(QStringLiteral("created_at")).toDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm"));
        const QDateTime lastLogin = query.value(QStringLiteral("last_login_at")).toDateTime();
        user.lastLoginAt = lastLogin.isValid() ? lastLogin.toString(QStringLiteral("yyyy-MM-dd HH:mm")) : QStringLiteral("从未登录");
        user.blacklistReason = query.value(QStringLiteral("blacklist_reason")).toString();
        user.currentBorrowCount = query.value(QStringLiteral("current_borrow_count")).toInt();
        user.pendingCount = query.value(QStringLiteral("pending_count")).toInt();
        user.overdueCount = query.value(QStringLiteral("overdue_count")).toInt();
        user.totalBorrowCount = query.value(QStringLiteral("total_borrow_count")).toInt();
        users.append(user);
    }

    beginResetModel();
    m_users = std::move(users);
    endResetModel();
    emit countChanged();
    return true;
}

void AdminUserListModel::setBusy(bool busy)
{
    if (m_busy == busy) return;
    m_busy = busy;
    emit busyChanged();
}

void AdminUserListModel::setLastError(const QString &message)
{
    if (m_lastError == message) return;
    m_lastError = message;
    emit lastErrorChanged();
}

QVariantMap AdminUserListModel::toMap(const UserItem &user)
{
    return {{QStringLiteral("userId"), user.id}, {QStringLiteral("account"), user.account},
            {QStringLiteral("name"), user.name}, {QStringLiteral("className"), user.className},
            {QStringLiteral("email"), user.email}, {QStringLiteral("phone"), user.phone},
            {QStringLiteral("avatar"), user.avatar}, {QStringLiteral("userStatus"), user.status},
            {QStringLiteral("creditScore"), user.creditScore}, {QStringLiteral("memberLevel"), user.memberLevel},
            {QStringLiteral("createdAt"), user.createdAt},
            {QStringLiteral("lastLoginAt"), user.lastLoginAt}, {QStringLiteral("blacklistReason"), user.blacklistReason},
            {QStringLiteral("currentBorrowCount"), user.currentBorrowCount},
            {QStringLiteral("pendingCount"), user.pendingCount}, {QStringLiteral("overdueCount"), user.overdueCount},
            {QStringLiteral("totalBorrowCount"), user.totalBorrowCount}};
}
