#pragma once

#include <QAbstractListModel>
#include <QVariantMap>
#include <QVector>
#include <qqmlintegration.h>

class AdminUserListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(AdminUserListModel)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int totalReaders READ totalReaders NOTIFY statisticsChanged)
    Q_PROPERTY(int activeReaders READ activeReaders NOTIFY statisticsChanged)
    Q_PROPERTY(int disabledReaders READ disabledReaders NOTIFY statisticsChanged)
    Q_PROPERTY(int blacklistedReaders READ blacklistedReaders NOTIFY statisticsChanged)

public:
    enum UserRole {
        UserIdRole = Qt::UserRole + 1,
        AccountRole,
        NameRole,
        ClassNameRole,
        EmailRole,
        PhoneRole,
        AvatarRole,
        UserStatusRole,
        CreditScoreRole,
        MemberLevelRole,
        CreatedAtRole,
        LastLoginAtRole,
        BlacklistReasonRole,
        CurrentBorrowCountRole,
        PendingCountRole,
        OverdueCountRole,
        TotalBorrowCountRole
    };
    Q_ENUM(UserRole)

    explicit AdminUserListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    QString lastError() const;
    int count() const;
    int totalReaders() const;
    int activeReaders() const;
    int disabledReaders() const;
    int blacklistedReaders() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void applyFilters(const QString &searchText,
                                  const QString &statusMode,
                                  const QString &borrowMode,
                                  const QString &sortMode);
    Q_INVOKABLE QVariantMap get(int row) const;

signals:
    void busyChanged();
    void lastErrorChanged();
    void countChanged();
    void statisticsChanged();
    void refreshed();
    void refreshFailed(const QString &message);

private:
    struct UserItem {
        int id = 0;
        QString account;
        QString name;
        QString className;
        QString email;
        QString phone;
        QString avatar;
        QString status;
        int creditScore = 100;
        QString memberLevel = QStringLiteral("normal");
        QString createdAt;
        QString lastLoginAt;
        QString blacklistReason;
        int currentBorrowCount = 0;
        int pendingCount = 0;
        int overdueCount = 0;
        int totalBorrowCount = 0;
    };

    bool ensureAdminDatabase();
    bool loadStatistics();
    bool loadUsers();
    void setBusy(bool busy);
    void setLastError(const QString &message);
    static QVariantMap toMap(const UserItem &user);

    QVector<UserItem> m_users;
    bool m_busy = false;
    QString m_lastError;
    QString m_searchText;
    QString m_statusMode = QStringLiteral("all");
    QString m_borrowMode = QStringLiteral("all");
    QString m_sortMode = QStringLiteral("latest");
    int m_totalReaders = 0;
    int m_activeReaders = 0;
    int m_disabledReaders = 0;
    int m_blacklistedReaders = 0;
};
