#include "BookListModel.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QDate>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariantMap>

BookListModel::BookListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int BookListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_books.size();
}

QVariant BookListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_books.size()) {
        return {};
    }

    const BookItem &book = m_books.at(index.row());
    switch (role) {
    case IdRole: return book.id;
    case IsbnRole: return book.isbn;
    case TitleRole: return book.title;
    case AuthorRole: return book.author;
    case PublisherRole: return book.publisher;
    case PublishDateRole: return book.publishDate;
    case CategoryIdRole: return book.categoryId;
    case CategoryNameRole: return book.categoryName;
    case DescriptionRole: return book.description;
    case CoverPathRole: return book.coverPath;
    case LocationRole: return book.location;
    case TotalCountRole: return book.totalCount;
    case AvailableCountRole: return book.availableCount;
    case BorrowCountRole: return book.borrowCount;
    case SalePriceRole: return book.salePrice;
    case SaleEnabledRole: return book.saleEnabled;
    case StatusRole: return book.status;
    case ActiveBorrowStatusRole: return book.activeBorrowStatus;
    case ActiveReservationStatusRole: return book.activeReservationStatus;
    case CanBorrowRole: return book.canBorrow;
    case CanReserveRole: return book.canReserve;
    case IsFavoriteRole: return book.isFavorite;
    default: return {};
    }
}

QHash<int, QByteArray> BookListModel::roleNames() const
{
    return {
        {IdRole, "bookId"},
        {IsbnRole, "isbn"},
        {TitleRole, "title"},
        {AuthorRole, "author"},
        {PublisherRole, "publisher"},
        {PublishDateRole, "publishDate"},
        {CategoryIdRole, "categoryId"},
        {CategoryNameRole, "categoryName"},
        {DescriptionRole, "description"},
        {CoverPathRole, "coverPath"},
        {LocationRole, "location"},
        {TotalCountRole, "totalCount"},
        {AvailableCountRole, "availableCount"},
        {BorrowCountRole, "borrowCount"},
        {SalePriceRole, "salePrice"},
        {SaleEnabledRole, "saleEnabled"},
        {StatusRole, "bookStatus"},
        {ActiveBorrowStatusRole, "activeBorrowStatus"},
        {ActiveReservationStatusRole, "activeReservationStatus"},
        {CanBorrowRole, "canBorrow"},
        {CanReserveRole, "canReserve"},
        {IsFavoriteRole, "isFavorite"}
    };
}

bool BookListModel::busy() const
{
    return m_busy;
}

QString BookListModel::lastError() const
{
    return m_lastError;
}

int BookListModel::count() const
{
    return m_books.size();
}

QVariantList BookListModel::categories() const
{
    return m_categories;
}

void BookListModel::refresh()
{
    if (m_busy) {
        return;
    }

    setBusy(true);
    setLastError(QString());

    DatabaseManager *databaseManager = DatabaseManager::instance();
    if (!databaseManager || !databaseManager->connectToDatabase()) {
        const QString message = databaseManager
                                    ? QStringLiteral("数据库连接失败：%1").arg(databaseManager->lastError())
                                    : QStringLiteral("数据库服务尚未初始化。");
        setLastError(message);
        setBusy(false);
        emit refreshFailed(message);
        return;
    }

    if ((m_categories.isEmpty() && !loadCategories()) || !loadBooks()) {
        const QString message = m_lastError.isEmpty()
                                    ? QStringLiteral("图书数据加载失败。")
                                    : m_lastError;
        setBusy(false);
        emit refreshFailed(message);
        return;
    }

    setBusy(false);
    emit refreshed();
}

void BookListModel::applyFilters(const QString &searchText,
                                 int categoryId,
                                 const QString &availabilityMode,
                                 const QString &sortMode)
{
    m_searchText = searchText.trimmed();
    m_categoryId = qMax(0, categoryId);

    static const QStringList availabilityModes = {
        QStringLiteral("all"),
        QStringLiteral("available"),
        QStringLiteral("unavailable")
    };
    m_availabilityMode = availabilityModes.contains(availabilityMode)
                             ? availabilityMode
                             : QStringLiteral("all");

    static const QStringList sortModes = {
        QStringLiteral("popular"),
        QStringLiteral("latest"),
        QStringLiteral("title")
    };
    m_sortMode = sortModes.contains(sortMode)
                     ? sortMode
                     : QStringLiteral("popular");

    refresh();
}

QVariantMap BookListModel::get(int row) const
{
    if (row < 0 || row >= m_books.size()) {
        return {};
    }
    return toMap(m_books.at(row));
}

bool BookListModel::loadCategories()
{
    DatabaseManager *databaseManager = DatabaseManager::instance();
    if (!databaseManager) {
        setLastError(QStringLiteral("数据库服务尚未初始化。"));
        return false;
    }

    QSqlQuery query(databaseManager->database());
    if (!query.exec(QStringLiteral("SELECT id, name FROM categories ORDER BY name ASC"))) {
        setLastError(QStringLiteral("分类加载失败：%1").arg(query.lastError().text()));
        return false;
    }

    QVariantList categories;
    categories.append(QVariantMap{
        {QStringLiteral("id"), 0},
        {QStringLiteral("name"), QStringLiteral("全部分类")}
    });

    while (query.next()) {
        categories.append(QVariantMap{
            {QStringLiteral("id"), query.value(QStringLiteral("id")).toInt()},
            {QStringLiteral("name"), query.value(QStringLiteral("name")).toString()}
        });
    }

    m_categories = categories;
    emit categoriesChanged();
    return true;
}

bool BookListModel::loadBooks()
{
    DatabaseManager *databaseManager = DatabaseManager::instance();
    if (!databaseManager) {
        setLastError(QStringLiteral("数据库服务尚未初始化。"));
        return false;
    }

    const SessionManager *session = SessionManager::instance();
    const int userId = session ? session->userId() : 0;
    const bool readerSession = session && session->loggedIn() && !session->admin();

    QStringList conditions;
    conditions << QStringLiteral("b.status = 'available'");
    conditions << QStringLiteral("b.is_deleted = 0");

    if (!m_searchText.isEmpty()) {
        conditions << QStringLiteral(
            "(b.title LIKE :search_title "
            "OR b.author LIKE :search_author "
            "OR b.isbn LIKE :search_isbn "
            "OR b.publisher LIKE :search_publisher)");
    }
    if (m_categoryId > 0) {
        conditions << QStringLiteral("b.category_id = :category_id");
    }
    if (m_availabilityMode == QStringLiteral("available")) {
        conditions << QStringLiteral("b.available_count > 0");
    } else if (m_availabilityMode == QStringLiteral("unavailable")) {
        conditions << QStringLiteral("b.available_count = 0");
    }

    QString orderBy;
    if (m_sortMode == QStringLiteral("latest")) {
        orderBy = QStringLiteral("b.created_at DESC, b.id DESC");
    } else if (m_sortMode == QStringLiteral("title")) {
        orderBy = QStringLiteral("b.title ASC, b.id ASC");
    } else {
        orderBy = QStringLiteral("b.borrow_count DESC, b.available_count DESC, b.id ASC");
    }

    const QString statement = QStringLiteral(
        "SELECT b.id, b.isbn, b.title, b.author, b.publisher, b.publish_date, "
        "b.category_id, COALESCE(c.name, '未分类') AS category_name, "
        "b.description, b.cover_path, b.location, b.total_count, "
        "b.available_count, b.borrow_count, b.sale_price, b.sale_enabled, b.status, "
        "COALESCE(("
        "    SELECT br.status FROM borrow_records br "
        "    WHERE br.book_id = b.id AND br.user_id = :session_user_id "
        "      AND br.status IN ('pending', 'borrowed', 'return_pending', 'renew_pending') "
        "    ORDER BY br.id DESC LIMIT 1"
        "), '') AS active_borrow_status, "
        "COALESCE(("
        "    SELECT r.status FROM book_reservations r "
        "    WHERE r.book_id = b.id AND r.user_id = :reservation_user_id "
        "      AND (r.status = 'waiting' OR (r.status = 'notified' "
        "           AND (r.expires_at IS NULL OR r.expires_at >= NOW()))) "
        "    ORDER BY r.id DESC LIMIT 1"
        "), '') AS active_reservation_status, "
        "EXISTS(SELECT 1 FROM book_favorites bf "
        "       WHERE bf.user_id = :favorite_user_id AND bf.book_id = b.id) AS is_favorite "
        "FROM books b "
        "LEFT JOIN categories c ON c.id = b.category_id "
        "WHERE %1 "
        "ORDER BY %2")
                                  .arg(conditions.join(QStringLiteral(" AND ")), orderBy);

    QSqlQuery query(databaseManager->database());
    query.prepare(statement);
    query.bindValue(QStringLiteral(":session_user_id"), userId);
    query.bindValue(QStringLiteral(":favorite_user_id"), userId);
    query.bindValue(QStringLiteral(":reservation_user_id"), userId);

    if (!m_searchText.isEmpty()) {
        const QString pattern = QStringLiteral("%") + m_searchText + QStringLiteral("%");
        query.bindValue(QStringLiteral(":search_title"), pattern);
        query.bindValue(QStringLiteral(":search_author"), pattern);
        query.bindValue(QStringLiteral(":search_isbn"), pattern);
        query.bindValue(QStringLiteral(":search_publisher"), pattern);
    }
    if (m_categoryId > 0) {
        query.bindValue(QStringLiteral(":category_id"), m_categoryId);
    }

    if (!query.exec()) {
        setLastError(QStringLiteral("图书查询失败：%1").arg(query.lastError().text()));
        return false;
    }

    QVector<BookItem> loadedBooks;
    while (query.next()) {
        BookItem book;
        book.id = query.value(QStringLiteral("id")).toInt();
        book.isbn = query.value(QStringLiteral("isbn")).toString();
        book.title = query.value(QStringLiteral("title")).toString();
        book.author = query.value(QStringLiteral("author")).toString();
        book.publisher = query.value(QStringLiteral("publisher")).toString();
        book.publishDate = query.value(QStringLiteral("publish_date")).toDate().toString(QStringLiteral("yyyy-MM-dd"));
        book.categoryId = query.value(QStringLiteral("category_id")).toInt();
        book.categoryName = query.value(QStringLiteral("category_name")).toString();
        book.description = query.value(QStringLiteral("description")).toString();
        book.coverPath = normalizeCoverPath(query.value(QStringLiteral("cover_path")).toString());
        book.location = query.value(QStringLiteral("location")).toString();
        book.totalCount = query.value(QStringLiteral("total_count")).toInt();
        book.availableCount = query.value(QStringLiteral("available_count")).toInt();
        book.borrowCount = query.value(QStringLiteral("borrow_count")).toInt();
        book.salePrice = query.value(QStringLiteral("sale_price")).toDouble();
        book.saleEnabled = query.value(QStringLiteral("sale_enabled")).toBool();
        book.status = query.value(QStringLiteral("status")).toString();
        book.activeBorrowStatus = query.value(QStringLiteral("active_borrow_status")).toString();
        book.activeReservationStatus = query.value(QStringLiteral("active_reservation_status")).toString();
        book.canBorrow = readerSession
                         && book.status == QStringLiteral("available")
                         && book.availableCount > 0
                         && book.activeBorrowStatus.isEmpty()
                         && book.activeReservationStatus.isEmpty();
        book.canReserve = readerSession
                          && book.status == QStringLiteral("available")
                          && book.availableCount <= 0
                          && book.activeBorrowStatus.isEmpty()
                          && book.activeReservationStatus.isEmpty();
        book.isFavorite = query.value(QStringLiteral("is_favorite")).toBool();
        loadedBooks.append(book);
    }

    beginResetModel();
    m_books = loadedBooks;
    endResetModel();
    emit countChanged();
    return true;
}

void BookListModel::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void BookListModel::setLastError(const QString &message)
{
    if (m_lastError == message) {
        return;
    }
    m_lastError = message;
    emit lastErrorChanged();
}

QString BookListModel::normalizeCoverPath(const QString &path)
{
    QString normalized = path.trimmed();
    if (normalized.isEmpty()) {
        return QStringLiteral("qrc:/Resource/Images/default_book_cover.png");
    }
    normalized.replace(QStringLiteral("qrc:/Resources/"), QStringLiteral("qrc:/Resource/"));
    return normalized;
}

QVariantMap BookListModel::toMap(const BookItem &book)
{
    return {
        {QStringLiteral("bookId"), book.id},
        {QStringLiteral("isbn"), book.isbn},
        {QStringLiteral("title"), book.title},
        {QStringLiteral("author"), book.author},
        {QStringLiteral("publisher"), book.publisher},
        {QStringLiteral("publishDate"), book.publishDate},
        {QStringLiteral("categoryId"), book.categoryId},
        {QStringLiteral("categoryName"), book.categoryName},
        {QStringLiteral("description"), book.description},
        {QStringLiteral("coverPath"), book.coverPath},
        {QStringLiteral("location"), book.location},
        {QStringLiteral("totalCount"), book.totalCount},
        {QStringLiteral("availableCount"), book.availableCount},
        {QStringLiteral("borrowCount"), book.borrowCount},
        {QStringLiteral("salePrice"), book.salePrice},
        {QStringLiteral("saleEnabled"), book.saleEnabled},
        {QStringLiteral("bookStatus"), book.status},
        {QStringLiteral("activeBorrowStatus"), book.activeBorrowStatus},
        {QStringLiteral("activeReservationStatus"), book.activeReservationStatus},
        {QStringLiteral("canBorrow"), book.canBorrow},
        {QStringLiteral("canReserve"), book.canReserve},
        {QStringLiteral("isFavorite"), book.isFavorite}
    };
}
