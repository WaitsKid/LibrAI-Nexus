#pragma once

#include <QAbstractListModel>
#include <QVariantList>
#include <QVector>
#include <qqmlintegration.h>

class BookListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(BookListModel)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(QVariantList categories READ categories NOTIFY categoriesChanged)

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
        SalePriceRole,
        SaleEnabledRole,
        StatusRole,
        ActiveBorrowStatusRole,
        ActiveReservationStatusRole,
        CanBorrowRole,
        CanReserveRole,
        IsFavoriteRole
    };
    Q_ENUM(BookRole)

    explicit BookListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    QString lastError() const;
    int count() const;
    QVariantList categories() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void applyFilters(const QString &searchText,
                                  int categoryId,
                                  const QString &availabilityMode,
                                  const QString &sortMode);
    Q_INVOKABLE QVariantMap get(int row) const;

signals:
    void busyChanged();
    void lastErrorChanged();
    void countChanged();
    void categoriesChanged();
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
        double salePrice = 0.0;
        bool saleEnabled = false;
        QString status;
        QString activeBorrowStatus;
        QString activeReservationStatus;
        bool canBorrow = false;
        bool canReserve = false;
        bool isFavorite = false;
    };

    bool loadCategories();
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
    QString m_availabilityMode = QStringLiteral("all");
    QString m_sortMode = QStringLiteral("popular");
};
