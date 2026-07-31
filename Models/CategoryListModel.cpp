#include "CategoryListModel.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariantMap>

CategoryListModel::CategoryListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int CategoryListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_categories.size();
}

QVariant CategoryListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_categories.size()) {
        return {};
    }

    const CategoryItem &category = m_categories.at(index.row());
    switch (role) {
    case IdRole: return category.id;
    case NameRole: return category.name;
    case DescriptionRole: return category.description;
    case BookCountRole: return category.bookCount;
    case CreatedAtRole: return category.createdAt;
    default: return {};
    }
}

QHash<int, QByteArray> CategoryListModel::roleNames() const
{
    return {
        {IdRole, "categoryId"},
        {NameRole, "name"},
        {DescriptionRole, "description"},
        {BookCountRole, "bookCount"},
        {CreatedAtRole, "createdAt"}
    };
}

bool CategoryListModel::busy() const
{
    return m_busy;
}

QString CategoryListModel::lastError() const
{
    return m_lastError;
}

int CategoryListModel::count() const
{
    return m_categories.size();
}

int CategoryListModel::totalCategories() const
{
    return m_totalCategories;
}

int CategoryListModel::totalBooks() const
{
    return m_totalBooks;
}

int CategoryListModel::emptyCategories() const
{
    return m_emptyCategories;
}

void CategoryListModel::refresh()
{
    if (m_busy) {
        return;
    }

    setBusy(true);
    setLastError(QString());
    if (!ensureAdminDatabase() || !loadStatistics() || !loadCategories()) {
        setBusy(false);
        emit refreshFailed(m_lastError);
        return;
    }

    setBusy(false);
    emit refreshed();
}

void CategoryListModel::applyFilter(const QString &searchText)
{
    m_searchText = searchText.trimmed();
    refresh();
}

QVariantMap CategoryListModel::get(int row) const
{
    if (row < 0 || row >= m_categories.size()) {
        return {};
    }
    return toMap(m_categories.at(row));
}

bool CategoryListModel::ensureAdminDatabase()
{
    const SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn() || !session->admin()) {
        setLastError(QStringLiteral("当前账号没有分类管理权限。"));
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

bool CategoryListModel::loadStatistics()
{
    DatabaseManager *databaseManager = DatabaseManager::instance();
    QSqlQuery query(databaseManager->database());
    if (!query.exec(QStringLiteral(
            "SELECT COUNT(*) AS total_categories, "
            "COALESCE(SUM(book_count), 0) AS total_books, "
            "SUM(book_count = 0) AS empty_categories "
            "FROM ("
            "  SELECT c.id, COUNT(b.id) AS book_count "
            "  FROM categories c "
            "  LEFT JOIN books b ON b.category_id = c.id AND b.is_deleted = 0 "
            "  GROUP BY c.id"
            ") category_stats"))
        || !query.next()) {
        setLastError(QStringLiteral("分类统计加载失败：%1").arg(query.lastError().text()));
        return false;
    }

    const int totalCategories = query.value(QStringLiteral("total_categories")).toInt();
    const int totalBooks = query.value(QStringLiteral("total_books")).toInt();
    const int emptyCategories = query.value(QStringLiteral("empty_categories")).toInt();
    if (m_totalCategories != totalCategories
        || m_totalBooks != totalBooks
        || m_emptyCategories != emptyCategories) {
        m_totalCategories = totalCategories;
        m_totalBooks = totalBooks;
        m_emptyCategories = emptyCategories;
        emit statisticsChanged();
    }
    return true;
}

bool CategoryListModel::loadCategories()
{
    DatabaseManager *databaseManager = DatabaseManager::instance();
    const QString statement = m_searchText.isEmpty()
                                  ? QStringLiteral(
                                        "SELECT c.id, c.name, c.description, c.created_at, "
                                        "COUNT(b.id) AS book_count "
                                        "FROM categories c "
                                        "LEFT JOIN books b ON b.category_id = c.id AND b.is_deleted = 0 "
                                        "GROUP BY c.id, c.name, c.description, c.created_at "
                                        "ORDER BY book_count DESC, c.name ASC")
                                  : QStringLiteral(
                                        "SELECT c.id, c.name, c.description, c.created_at, "
                                        "COUNT(b.id) AS book_count "
                                        "FROM categories c "
                                        "LEFT JOIN books b ON b.category_id = c.id AND b.is_deleted = 0 "
                                        "WHERE c.name LIKE :search_name OR c.description LIKE :search_description "
                                        "GROUP BY c.id, c.name, c.description, c.created_at "
                                        "ORDER BY book_count DESC, c.name ASC");

    QSqlQuery query(databaseManager->database());
    query.prepare(statement);
    if (!m_searchText.isEmpty()) {
        const QString pattern = QStringLiteral("%") + m_searchText + QStringLiteral("%");
        query.bindValue(QStringLiteral(":search_name"), pattern);
        query.bindValue(QStringLiteral(":search_description"), pattern);
    }

    if (!query.exec()) {
        setLastError(QStringLiteral("分类列表查询失败：%1").arg(query.lastError().text()));
        return false;
    }

    QVector<CategoryItem> loadedCategories;
    while (query.next()) {
        CategoryItem category;
        category.id = query.value(QStringLiteral("id")).toInt();
        category.name = query.value(QStringLiteral("name")).toString();
        category.description = query.value(QStringLiteral("description")).toString();
        category.bookCount = query.value(QStringLiteral("book_count")).toInt();
        category.createdAt = query.value(QStringLiteral("created_at"))
                                 .toDateTime()
                                 .toString(QStringLiteral("yyyy-MM-dd HH:mm"));
        loadedCategories.append(category);
    }

    beginResetModel();
    m_categories = loadedCategories;
    endResetModel();
    emit countChanged();
    return true;
}

void CategoryListModel::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void CategoryListModel::setLastError(const QString &message)
{
    if (m_lastError == message) {
        return;
    }
    m_lastError = message;
    emit lastErrorChanged();
}

QVariantMap CategoryListModel::toMap(const CategoryItem &category)
{
    return {
        {QStringLiteral("categoryId"), category.id},
        {QStringLiteral("name"), category.name},
        {QStringLiteral("description"), category.description},
        {QStringLiteral("bookCount"), category.bookCount},
        {QStringLiteral("createdAt"), category.createdAt}
    };
}
