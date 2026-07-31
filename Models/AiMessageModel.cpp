#include "AiMessageModel.h"

#include <QDateTime>

AiMessageModel::AiMessageModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int AiMessageModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_items.size();
}

QVariant AiMessageModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size()) {
        return {};
    }

    const MessageItem &item = m_items.at(index.row());
    switch (role) {
    case KindRole: return item.kind;
    case TitleRole: return item.title;
    case ContentRole: return item.content;
    case StateRole: return item.state;
    case TimeRole: return item.time;
    default: return {};
    }
}

QHash<int, QByteArray> AiMessageModel::roleNames() const
{
    return {
        {KindRole, "kind"},
        {TitleRole, "title"},
        {ContentRole, "content"},
        {StateRole, "state"},
        {TimeRole, "time"}
    };
}

int AiMessageModel::appendMessage(const QString &kind,
                                  const QString &title,
                                  const QString &content,
                                  const QString &state)
{
    const int row = m_items.size();
    beginInsertRows(QModelIndex(), row, row);
    m_items.append({kind,
                    title,
                    content,
                    state,
                    QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"))});
    endInsertRows();
    return row;
}

void AiMessageModel::appendContent(int row, const QString &delta)
{
    if (row < 0 || row >= m_items.size() || delta.isEmpty()) {
        return;
    }
    m_items[row].content += delta;
    const QModelIndex changedIndex = index(row, 0);
    emit dataChanged(changedIndex, changedIndex, {ContentRole});
}

void AiMessageModel::setContent(int row, const QString &content)
{
    if (row < 0 || row >= m_items.size() || m_items[row].content == content) {
        return;
    }
    m_items[row].content = content;
    const QModelIndex changedIndex = index(row, 0);
    emit dataChanged(changedIndex, changedIndex, {ContentRole});
}

void AiMessageModel::setState(int row, const QString &state)
{
    if (row < 0 || row >= m_items.size() || m_items[row].state == state) {
        return;
    }
    m_items[row].state = state;
    const QModelIndex changedIndex = index(row, 0);
    emit dataChanged(changedIndex, changedIndex, {StateRole});
}

void AiMessageModel::clear()
{
    if (m_items.isEmpty()) {
        return;
    }
    beginResetModel();
    m_items.clear();
    endResetModel();
}
