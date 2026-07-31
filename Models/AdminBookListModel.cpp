#include "AdminBookListModel.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QDate>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariantMap>

AdminBookListModel::AdminBookListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int AdminBookListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_books.size();
}

QVariant AdminBookListModel::data(const QModelIndex &index, int role) const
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
    case StatusRole: return book.status;
    case CheckedOutCountRole: return book.checkedOutCount;
    default: return {};
    }
}

QHash<int, QByteArray> AdminBookListModel::roleNames() const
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
        {StatusRole, "bookStatus"},
        {CheckedOutCountRole, "checkedOutCount"}
    };
}

bool AdminBookListModel::busy() const
{
    return m_busy;
}

QString AdminBookListModel::lastError() const
{
    return m_lastError;
}

int AdminBookListModel::count() const
{
    return m_books.size();
}

QVariantList AdminBookListModel::categories() const
{
    return m_categories;
}

int AdminBookListModel::totalTitles() const
{
    return m_totalTitles;
}

int AdminBookListModel::onlineCount() const
{
    return m_onlineCount;
}

int AdminBookListModel::offlineCount() const
{
    return m_offlineCount;
}

int AdminBookListModel::totalCopies() const
{
    return m_totalCopies;
}

void AdminBookListModel::refresh()
{
    if (m_busy) {
        return;
    }

    setBusy(true);
    setLastError(QString());

    if (!ensureAdminDatabase()
        || !loadStatistics()
        || !loadCategories()
        || !loadBooks()) {
        setBusy(false);
        emit refreshFailed(m_lastError);
        return;
    }

    setBusy(false);
    emit refreshed();
}

void AdminBookListModel::applyFilters(const QString &searchText,
                                      int categoryId,
                                      const QString &statusMode,
                                      const QString &sortMode)
{
    m_searchText = searchText.trimmed();
    m_categoryId = qMax(0, categoryId);
    m_statusMode = statusMode == QStringLiteral("available")
                       || statusMode == QStringLiteral("offline")
                   ? statusMode
                   : QStringLiteral("all");
    m_sortMode = sortMode == QStringLiteral("title")
                         || sortMode == QStringLiteral("stock")
                         || sortMode == QStringLiteral("borrow")
                     ? sortMode
                     : QStringLiteral("latest");
    refresh();
}

QVariantMap AdminBookListModel::get(int row) const
{
    if (row < 0 || row >= m_books.size()) {
        return {};
    }
    return toMap(m_books.at(row));
}

QVariantList AdminBookListModel::exportRows() const
{
    QVariantList rows;
    rows.reserve(m_books.size());
    for (const BookItem &book : m_books) {
        rows.append(toMap(book));
    }
    return rows;
}

bool AdminBookListModel::ensureAdminDatabase()
{
    const SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn() || !session->admin()) {
        setLastError(QStringLiteral("当前账号没有管理员馆藏查看权限。"));
        return false;
    }

    DatabaseManager *databaseManager = DatabaseManager::instance();
    if (!databaseManager || !databaseManager->connectToDatabase()) {
        setLastError(databaseManager
                         ? QStringLiteral("数据库连接失败：%1").arg(databaseManager->lastError())
                         : QStringLiteral("数据库服务尚未初始化。"));
        return false;
    }
    return true;
}

bool AdminBookListModel::loadCategories()
{
    DatabaseManager *databaseManager = DatabaseManager::instance();
    QSqlQuery query(databaseManager->database());
    if (!query.exec(QStringLiteral(
            "SELECT c.id, c.name, COUNT(b.id) AS book_count "
            "FROM categories c "
            "LEFT JOIN books b ON b.category_id = c.id AND b.is_deleted = 0 "
            "GROUP BY c.id, c.name ORDER BY c.name ASC"))) {
        setLastError(QStringLiteral("分类筛选项加载失败：%1").arg(query.lastError().text()));
        return false;
    }

    QVariantList categories;
    categories.append(QVariantMap{
        {QStringLiteral("id"), 0},
        {QStringLiteral("name"), QStringLiteral("全部分类")},
        {QStringLiteral("bookCount"), m_totalTitles}
    });
    while (query.next()) {
        categories.append(QVariantMap{
            {QStringLiteral("id"), query.value(QStringLiteral("id")).toInt()},
            {QStringLiteral("name"), query.value(QStringLiteral("name")).toString()},
            {QStringLiteral("bookCount"), query.value(QStringLiteral("book_count")).toInt()}
        });
    }

    m_categories = categories;
    emit categoriesChanged();
    return true;
}

bool AdminBookListModel::loadStatistics()
{
    DatabaseManager *databaseManager = DatabaseManager::instance();
    QSqlQuery query(databaseManager->database());
    if (!query.exec(QStringLiteral(
            "SELECT COUNT(*) AS total_titles, "
            "SUM(status = 'available') AS online_count, "
            "SUM(status = 'offline') AS offline_count, "
            "COALESCE(SUM(total_count), 0) AS total_copies "
            "FROM books WHERE is_deleted = 0"))
        || !query.next()) {
        setLastError(QStringLiteral("馆藏统计加载失败：%1").arg(query.lastError().text()));
        return false;
    }

    const int totalTitles = query.value(QStringLiteral("total_titles")).toInt();
    const int onlineCount = query.value(QStringLiteral("online_count")).toInt();
    const int offlineCount = query.value(QStringLiteral("offline_count")).toInt();
    const int totalCopies = query.value(QStringLiteral("total_copies")).toInt();
    if (m_totalTitles != totalTitles
        || m_onlineCount != onlineCount
        || m_offlineCount != offlineCount
        || m_totalCopies != totalCopies) {
        m_totalTitles = totalTitles;
        m_onlineCount = onlineCount;
        m_offlineCount = offlineCount;
        m_totalCopies = totalCopies;
        emit statisticsChanged();
    }
    return true;
}

bool AdminBookListModel::loadBooks()
{
    DatabaseManager *databaseManager = DatabaseManager::instance();

    QStringList conditions;
    conditions << QStringLiteral("b.is_deleted = 0");
    if (!m_searchText.isEmpty()) {
        conditions << QStringLiteral(
            "(b.title LIKE :search_title OR b.author LIKE :search_author "
            "OR b.isbn LIKE :search_isbn OR b.publisher LIKE :search_publisher "
            "OR b.location LIKE :search_location)");
    }
    if (m_categoryId > 0) {
        conditions << QStringLiteral("b.category_id = :category_id");
    }
    if (m_statusMode == QStringLiteral("available")
        || m_statusMode == QStringLiteral("offline")) {
        conditions << QStringLiteral("b.status = :status");
    }

    QString orderBy;
    if (m_sortMode == QStringLiteral("title")) {
        orderBy = QStringLiteral("b.title ASC, b.id ASC");
    } else if (m_sortMode == QStringLiteral("stock")) {
        orderBy = QStringLiteral("b.available_count ASC, b.total_count ASC, b.id DESC");
    } else if (m_sortMode == QStringLiteral("borrow")) {
        orderBy = QStringLiteral("b.borrow_count DESC, b.id DESC");
    } else {
        orderBy = QStringLiteral("b.updated_at DESC, b.id DESC");
    }

    const QString statement = QStringLiteral(
        "SELECT b.id, b.isbn, b.title, b.author, b.publisher, b.publish_date, "
        "b.category_id, COALESCE(c.name, '未分类') AS category_name, "
        "b.description, b.cover_path, b.location, b.total_count, b.available_count, "
        "b.borrow_count, b.status, "
        "(SELECT COUNT(*) FROM borrow_records br WHERE br.book_id = b.id "
        " AND br.status IN ('borrowed', 'return_pending', 'renew_pending')) AS checked_out_count "
        "FROM books b LEFT JOIN categories c ON c.id = b.category_id "
        "WHERE %1 ORDER BY %2")
                                  .arg(conditions.join(QStringLiteral(" AND ")), orderBy);

    QSqlQuery query(databaseManager->database());
    query.prepare(statement);
    if (!m_searchText.isEmpty()) {
        const QString pattern = QStringLiteral("%") + m_searchText + QStringLiteral("%");
        query.bindValue(QStringLiteral(":search_title"), pattern);
        query.bindValue(QStringLiteral(":search_author"), pattern);
        query.bindValue(QStringLiteral(":search_isbn"), pattern);
        query.bindValue(QStringLiteral(":search_publisher"), pattern);
        query.bindValue(QStringLiteral(":search_location"), pattern);
    }
    if (m_categoryId > 0) {
        query.bindValue(QStringLiteral(":category_id"), m_categoryId);
    }
    if (m_statusMode == QStringLiteral("available")
        || m_statusMode == QStringLiteral("offline")) {
        query.bindValue(QStringLiteral(":status"), m_statusMode);
    }

    if (!query.exec()) {
        setLastError(QStringLiteral("管理员图书列表查询失败：%1").arg(query.lastError().text()));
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
        book.publishDate = query.value(QStringLiteral("publish_date"))
                               .toDate()
                               .toString(QStringLiteral("yyyy-MM-dd"));
        book.categoryId = query.value(QStringLiteral("category_id")).toInt();
        book.categoryName = query.value(QStringLiteral("category_name")).toString();
        book.description = query.value(QStringLiteral("description")).toString();
        book.coverPath = normalizeCoverPath(query.value(QStringLiteral("cover_path")).toString());
        book.location = query.value(QStringLiteral("location")).toString();
        book.totalCount = query.value(QStringLiteral("total_count")).toInt();
        book.availableCount = query.value(QStringLiteral("available_count")).toInt();
        book.borrowCount = query.value(QStringLiteral("borrow_count")).toInt();
        book.status = query.value(QStringLiteral("status")).toString();
        book.checkedOutCount = query.value(QStringLiteral("checked_out_count")).toInt();
        loadedBooks.append(book);
    }

    beginResetModel();
    m_books = loadedBooks;
    endResetModel();
    emit countChanged();
    return true;
}

void AdminBookListModel::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void AdminBookListModel::setLastError(const QString &message)
{
    if (m_lastError == message) {
        return;
    }
    m_lastError = message;
    emit lastErrorChanged();
}

QString AdminBookListModel::normalizeCoverPath(const QString &path)
{
    QString normalized = path.trimmed();
    if (normalized.isEmpty()) {
        return QStringLiteral("qrc:/Resource/Images/default_book_cover.png");
    }
    normalized.replace(QStringLiteral("qrc:/Resources/"), QStringLiteral("qrc:/Resource/"));
    return normalized;
}

QVariantMap AdminBookListModel::toMap(const BookItem &book)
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
        {QStringLiteral("bookStatus"), book.status},
        {QStringLiteral("checkedOutCount"), book.checkedOutCount}
    };
}
