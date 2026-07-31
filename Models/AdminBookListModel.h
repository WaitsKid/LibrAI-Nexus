#pragma once

#include <QAbstractListModel>
#include <QVariantList>
#include <QVector>
#include <qqmlintegration.h>

class AdminBookListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(AdminBookListModel)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(QVariantList categories READ categories NOTIFY categoriesChanged)
    Q_PROPERTY(int totalTitles READ totalTitles NOTIFY statisticsChanged)
    Q_PROPERTY(int onlineCount READ onlineCount NOTIFY statisticsChanged)
    Q_PROPERTY(int offlineCount READ offlineCount NOTIFY statisticsChanged)
    Q_PROPERTY(int totalCopies READ totalCopies NOTIFY statisticsChanged)

public:
    enum BookRole {
        IdRole = Qt::UserRole + 1,
        IsbnRole,
        TitleRole,
        AuthorRole,
        PublisherRole,
        PublishDateRole,
        CategoryIdRole,
        CategoryNameRole,
        DescriptionRole,
        CoverPathRole,
        LocationRole,
        TotalCountRole,
        AvailableCountRole,
        BorrowCountRole,
        StatusRole,
        CheckedOutCountRole
    };
    Q_ENUM(BookRole)

    explicit AdminBookListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    QString lastError() const;
    int count() const;
    QVariantList categories() const;
    int totalTitles() const;
    int onlineCount() const;
    int offlineCount() const;
    int totalCopies() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void applyFilters(const QString &searchText,
                                  int categoryId,
                                  const QString &statusMode,
                                  const QString &sortMode);
    Q_INVOKABLE QVariantMap get(int row) const;
    Q_INVOKABLE QVariantList exportRows() const;

signals:
    void busyChanged();
    void lastErrorChanged();
    void countChanged();
    void categoriesChanged();
    void statisticsChanged();
    void refreshed();
    void refreshFailed(const QString &message);

private:
    struct BookItem {
        int id = 0;
        QString isbn;
        QString title;
        QString author;
        QString publisher;
        QString publishDate;
        int categoryId = 0;
        QString categoryName;
        QString description;
        QString coverPath;
        QString location;
        int totalCount = 0;
        int availableCount = 0;
        int borrowCount = 0;
        QString status;
        int checkedOutCount = 0;
    };

    bool ensureAdminDatabase();
    bool loadCategories();
    bool loadStatistics();
    bool loadBooks();
    void setBusy(bool busy);
    void setLastError(const QString &message);
    static QString normalizeCoverPath(const QString &path);
    static QVariantMap toMap(const BookItem &book);

    QVector<BookItem> m_books;
    QVariantList m_categories;
    bool m_busy = false;
    QString m_lastError;
    QString m_searchText;
    int m_categoryId = 0;
    QString m_statusMode = QStringLiteral("all");
    QString m_sortMode = QStringLiteral("latest");
    int m_totalTitles = 0;
    int m_onlineCount = 0;
    int m_offlineCount = 0;
    int m_totalCopies = 0;
};
