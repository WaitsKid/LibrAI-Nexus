#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <qqmlintegration.h>

class CommunityService : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(CommunityService)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
    explicit CommunityService(QObject *parent = nullptr);

    bool busy() const;
    QString lastError() const;

    Q_INVOKABLE void publishPost(int bookId,
                                 const QString &postType,
                                 const QString &title,
                                 const QString &content,
                                 int rating);
    Q_INVOKABLE void togglePostLike(int postId);
    Q_INVOKABLE void addComment(int postId,
                                int parentCommentId,
                                int replyToUserId,
                                const QString &content);
    Q_INVOKABLE void deleteOwnPost(int postId);
    Q_INVOKABLE void deleteOwnComment(int commentId);
    Q_INVOKABLE void moderatePost(int postId, const QString &reason);
    Q_INVOKABLE void moderateComment(int commentId, const QString &reason);

signals:
    void busyChanged();
    void lastErrorChanged();
    void actionSucceeded(const QString &message);
    void actionFailed(const QString &message);
    void postPublished();
    void postLikeChanged(int postId);
    void commentAdded(int postId);
    void contentChanged();

private:
    bool prepareDatabase(QSqlDatabase &database);
    bool ensureLoggedIn() const;
    bool ensureReader() const;
    bool ensureAdmin() const;
    bool writeNotification(QSqlDatabase &database,
                           int userId,
                           int actorUserId,
                           const QString &type,
                           const QString &title,
                           const QString &content,
                           int relatedId,
                           const QString &relatedType,
                           int relatedSubId = 0);
    void setBusy(bool busy);
    void setLastError(const QString &message);
    void fail(const QString &message);
    void succeed(const QString &message);

    bool m_busy = false;
    QString m_lastError;
};
