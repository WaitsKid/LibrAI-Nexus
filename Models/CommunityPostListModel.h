#pragma once

#include <QAbstractListModel>
#include <QVariantList>
#include <QVector>
#include <qqmlintegration.h>

class CommunityPostListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(CommunityPostListModel)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(QVariantList bookOptions READ bookOptions NOTIFY bookOptionsChanged)

public:
    enum PostRole {
        PostIdRole = Qt::UserRole + 1,
        UserIdRole,
        UserNameRole,
        UserAvatarRole,
        BookIdRole,
        BookTitleRole,
        BookAuthorRole,
        BookCoverPathRole,
        PostTypeRole,
        PostTypeTextRole,
        TitleRole,
        ContentRole,
        RatingRole,
        LikeCountRole,
        CommentCountRole,
        LikedByMeRole,
        CreatedAtRole,
        CreatedTextRole,
        IsMineRole,
        CanDeleteRole,
        StatusRole,
        StatusTextRole,
        DeleteReasonRole
    };
    Q_ENUM(PostRole)

    explicit CommunityPostListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    QString lastError() const;
    int count() const;
    QVariantList bookOptions() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void applyFilters(const QString &searchText,
                                  const QString &sortMode,
                                  const QString &postType,
                                  bool includeInactive = false);
    Q_INVOKABLE QVariantMap get(int row) const;

signals:
    void busyChanged();
    void lastErrorChanged();
    void countChanged();
    void bookOptionsChanged();
    void refreshed();
    void refreshFailed(const QString &message);

private:
    struct PostItem {
        int postId = 0;
        int userId = 0;
        QString userName;
        QString userAvatar;
        int bookId = 0;
        QString bookTitle;
        QString bookAuthor;
        QString bookCoverPath;
        QString postType;
        QString postTypeText;
        QString title;
        QString content;
        int rating = 5;
        int likeCount = 0;
        int commentCount = 0;
        bool likedByMe = false;
        QString createdAt;
        QString createdText;
        bool isMine = false;
        bool canDelete = false;
        QString status;
        QString statusText;
        QString deleteReason;
    };

    bool loadBooks();
    bool loadPosts();
    void setBusy(bool busy);
    void setLastError(const QString &message);
    static QString normalizeCoverPath(const QString &path);
    static QString postTypeText(const QString &type);
    static QString statusText(const QString &status);
    static QVariantMap toMap(const PostItem &item);

    QVector<PostItem> m_posts;
    QVariantList m_bookOptions;
    bool m_busy = false;
    QString m_lastError;
    QString m_searchText;
    QString m_sortMode = QStringLiteral("latest");
    QString m_postType = QStringLiteral("all");
    bool m_includeInactive = false;
};
