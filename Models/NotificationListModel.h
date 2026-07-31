#pragma once

#include <QAbstractListModel>
#include <QVector>
#include <qqmlintegration.h>

class NotificationListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(NotificationListModel)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int unreadCount READ unreadCount NOTIFY unreadCountChanged)

public:
    enum NotificationRole {
        NotificationIdRole = Qt::UserRole + 1,
        TypeRole,
        CategoryRole,
        CategoryTextRole,
        TitleRole,
        ContentRole,
        RelatedIdRole,
        RelatedTypeRole,
        RelatedSubIdRole,
        ActorUserIdRole,
        ActorNameRole,
        IsReadRole,
        CreatedAtRole,
        CreatedTextRole,
        IconSourceRole,
        ToneRole
    };
    Q_ENUM(NotificationRole)

    explicit NotificationListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    QString lastError() const;
    int count() const;
    int unreadCount() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void applyFilters(const QString &category, const QString &readMode);

signals:
    void busyChanged();
    void lastErrorChanged();
    void countChanged();
    void unreadCountChanged();
    void refreshed();
    void refreshFailed(const QString &message);

private:
    struct NotificationItem {
        int notificationId = 0;
        QString type;
        QString category;
        QString categoryText;
        QString title;
        QString content;
        int relatedId = 0;
        QString relatedType;
        int relatedSubId = 0;
        int actorUserId = 0;
        QString actorName;
        bool isRead = false;
        QString createdAt;
        QString createdText;
        QString iconSource;
        QString tone;
    };

    bool loadUnreadCount();
    bool loadNotifications();
    void setBusy(bool busy);
    void setLastError(const QString &message);
    static QString categoryForType(const QString &type);
    static QString categoryText(const QString &category);
    static QString iconForCategory(const QString &category);
    static QString toneForCategory(const QString &category);

    QVector<NotificationItem> m_notifications;
    bool m_busy = false;
    QString m_lastError;
    int m_unreadCount = 0;
    QString m_category = QStringLiteral("all");
    QString m_readMode = QStringLiteral("all");
};
