#pragma once

#include <QAbstractListModel>
#include <QVector>
#include <qqmlintegration.h>

class CommunityCommentListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(CommunityCommentListModel)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int postId READ postId NOTIFY postIdChanged)

public:
    enum CommentRole {
        CommentIdRole = Qt::UserRole + 1,
        PostIdRole,
        UserIdRole,
        UserNameRole,
        UserAvatarRole,
        ParentIdRole,
        RootCommentIdRole,
        ReplyToUserIdRole,
        ReplyToUserNameRole,
        ContentRole,
        CreatedAtRole,
        CreatedTextRole,
        LevelRole,
        ReplyCountRole,
        IsMineRole,
        CanDeleteRole,
        StatusRole,
        StatusTextRole,
        DeleteReasonRole
    };
    Q_ENUM(CommentRole)

    explicit CommunityCommentListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    QString lastError() const;
    int count() const;
    int postId() const;

    Q_INVOKABLE void refreshForPost(int postId, bool includeHidden = false);
    Q_INVOKABLE void refresh();

signals:
    void busyChanged();
    void lastErrorChanged();
    void countChanged();
    void postIdChanged();
    void refreshed();
    void refreshFailed(const QString &message);

private:
    struct CommentItem {
        int commentId = 0;
        int postId = 0;
        int userId = 0;
        QString userName;
        QString userAvatar;
        int parentId = 0;
        int rootCommentId = 0;
        int replyToUserId = 0;
        QString replyToUserName;
        QString content;
        QString createdAt;
        QString createdText;
        int level = 0;
        int replyCount = 0;
        bool isMine = false;
        bool canDelete = false;
        QString status;
        QString statusText;
        QString deleteReason;
    };

    bool loadComments();
    void setBusy(bool busy);
    void setLastError(const QString &message);
    static QString displayContent(const QString &content, const QString &status);
    static QString statusText(const QString &status);

    QVector<CommentItem> m_comments;
    bool m_busy = false;
    QString m_lastError;
    int m_postId = 0;
    bool m_includeHidden = false;
};
