#pragma once

#include <QAbstractListModel>
#include <QVector>
#include <qqmlintegration.h>

class CategoryListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(CategoryListModel)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int totalCategories READ totalCategories NOTIFY statisticsChanged)
    Q_PROPERTY(int totalBooks READ totalBooks NOTIFY statisticsChanged)
    Q_PROPERTY(int emptyCategories READ emptyCategories NOTIFY statisticsChanged)

public:
    enum CategoryRole {
        IdRole = Qt::UserRole + 1,
        NameRole,
        DescriptionRole,
        BookCountRole,
        CreatedAtRole
    };
    Q_ENUM(CategoryRole)

    explicit CategoryListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    QString lastError() const;
    int count() const;
    int totalCategories() const;
    int totalBooks() const;
    int emptyCategories() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void applyFilter(const QString &searchText);
    Q_INVOKABLE QVariantMap get(int row) const;

signals:
    void busyChanged();
    void lastErrorChanged();
    void countChanged();
    void statisticsChanged();
    void refreshed();
    void refreshFailed(const QString &message);

private:
    struct CategoryItem {
        int id = 0;
        QString name;
        QString description;
        int bookCount = 0;
        QString createdAt;
    };

    bool ensureAdminDatabase();
    bool loadStatistics();
    bool loadCategories();
    void setBusy(bool busy);
    void setLastError(const QString &message);
    static QVariantMap toMap(const CategoryItem &category);

    QVector<CategoryItem> m_categories;
    bool m_busy = false;
    QString m_lastError;
    QString m_searchText;
    int m_totalCategories = 0;
    int m_totalBooks = 0;
    int m_emptyCategories = 0;
};
