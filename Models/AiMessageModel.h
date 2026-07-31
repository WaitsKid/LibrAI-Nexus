#pragma once

#include <QAbstractListModel>
#include <QVector>

class AiMessageModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum MessageRole {
        KindRole = Qt::UserRole + 1,
        TitleRole,
        ContentRole,
        StateRole,
        TimeRole
    };
    Q_ENUM(MessageRole)

    explicit AiMessageModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int appendMessage(const QString &kind,
                      const QString &title,
                      const QString &content,
                      const QString &state = QStringLiteral("done"));
    void appendContent(int row, const QString &delta);
    void setContent(int row, const QString &content);
    void setState(int row, const QString &state);
    void clear();

private:
    struct MessageItem {
        QString kind;
        QString title;
        QString content;
        QString state;
        QString time;
    };

    QVector<MessageItem> m_items;
};
