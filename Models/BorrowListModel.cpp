#include "BorrowListModel.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QDate>
#include <QDateTime>
#include <QFile>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringConverter>
#include <QTextStream>
#include <QUrl>
#include <QtGlobal>

#include <utility>

BorrowListModel::BorrowListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int BorrowListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_items.size();
}

QVariant BorrowListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size()) {
        return {};
    }

    const BorrowItem &item = m_items.at(index.row());
    switch (role) {
    case RecordIdRole: return item.recordId;
    case BookIdRole: return item.bookId;
    case UserIdRole: return item.userId;
    case UserNameRole: return item.userName;
    case UserAccountRole: return item.userAccount;
    case IsbnRole: return item.isbn;
    case TitleRole: return item.title;
    case AuthorRole: return item.author;
    case CoverPathRole: return item.coverPath;
    case LocationRole: return item.location;
    case RequestTimeRole: return item.requestTime;
    case ApproveTimeRole: return item.approveTime;
    case BorrowTimeRole: return item.borrowTime;
    case DueTimeRole: return item.dueTime;
    case ReturnTimeRole: return item.returnTime;
    case RawStatusRole: return item.rawStatus;
    case DisplayStatusRole: return item.displayStatus;
    case StatusTextRole: return item.statusText;
    case StatusToneRole: return item.statusTone;
    case RenewCountRole: return item.renewCount;
    case RejectReasonRole: return item.rejectReason;
    case DaysRemainingRole: return item.daysRemaining;
    case OverdueDaysRole: return item.overdueDays;
    case RequestTypeRole: return item.requestType;
    case RequestTypeTextRole: return item.requestTypeText;
    case AvailableCountRole: return item.availableCount;
    case TotalCountRole: return item.totalCount;
    case CanReturnRole: return item.canReturn;
    case CanRenewRole: return item.canRenew;
    case OperatorNameRole: return item.operatorName;
    case CanAdminReturnRole: return item.canAdminReturn;
    default: return {};
    }
}

QHash<int, QByteArray> BorrowListModel::roleNames() const
{
    return {
        {RecordIdRole, "recordId"},
        {BookIdRole, "bookId"},
        {UserIdRole, "userId"},
        {UserNameRole, "userName"},
        {UserAccountRole, "userAccount"},
        {IsbnRole, "isbn"},
        {TitleRole, "title"},
        {AuthorRole, "author"},
        {CoverPathRole, "coverPath"},
        {LocationRole, "location"},
        {RequestTimeRole, "requestTime"},
        {ApproveTimeRole, "approveTime"},
        {BorrowTimeRole, "borrowTime"},
        {DueTimeRole, "dueTime"},
        {ReturnTimeRole, "returnTime"},
        {RawStatusRole, "rawStatus"},
        {DisplayStatusRole, "displayStatus"},
        {StatusTextRole, "statusText"},
        {StatusToneRole, "statusTone"},
        {RenewCountRole, "renewCount"},
        {RejectReasonRole, "rejectReason"},
        {DaysRemainingRole, "daysRemaining"},
        {OverdueDaysRole, "overdueDays"},
        {RequestTypeRole, "requestType"},
        {RequestTypeTextRole, "requestTypeText"},
        {AvailableCountRole, "availableCount"},
        {TotalCountRole, "totalCount"},
        {CanReturnRole, "canReturn"},
        {CanRenewRole, "canRenew"},
        {OperatorNameRole, "operatorName"},
        {CanAdminReturnRole, "canAdminReturn"}
    };
}

bool BorrowListModel::busy() const
{
    return m_busy;
}

QString BorrowListModel::lastError() const
{
    return m_lastError;
}

int BorrowListModel::count() const
{
    return m_items.size();
}

QString BorrowListModel::mode() const
{
    return m_mode;
}

int BorrowListModel::pendingCount() const
{
    return m_pendingCount;
}

int BorrowListModel::activeCount() const
{
    return m_activeCount;
}

int BorrowListModel::overdueCount() const
{
    return m_overdueCount;
}

int BorrowListModel::finishedCount() const
{
    return m_finishedCount;
}

int BorrowListModel::borrowRequestCount() const
{
    return m_borrowRequestCount;
}

int BorrowListModel::returnRequestCount() const
{
    return m_returnRequestCount;
}

int BorrowListModel::renewRequestCount() const
{
    return m_renewRequestCount;
}

int BorrowListModel::recordTotalCount() const
{
    return m_recordTotalCount;
}

int BorrowListModel::recordActiveCount() const
{
    return m_recordActiveCount;
}

int BorrowListModel::recordOverdueCount() const
{
    return m_recordOverdueCount;
}

int BorrowListModel::recordReturnedCount() const
{
    return m_recordReturnedCount;
}

void BorrowListModel::loadMine(const QString &statusFilter, const QString &searchText)
{
    const QString normalizedFilter = statusFilter.trimmed().toLower();
    static const QStringList allowedFilters = {
        QStringLiteral("all"),
        QStringLiteral("pending"),
        QStringLiteral("active"),
        QStringLiteral("overdue"),
        QStringLiteral("finished")
    };

    const QString nextMode = QStringLiteral("mine");
    if (m_mode != nextMode) {
        m_mode = nextMode;
        emit modeChanged();
    }

    m_filter = allowedFilters.contains(normalizedFilter)
                   ? normalizedFilter
                   : QStringLiteral("all");
    m_searchText = searchText.trimmed();
    m_startDate.clear();
    m_endDate.clear();
    m_sortMode = QStringLiteral("latest");
    refresh();
}

void BorrowListModel::loadAudit(const QString &typeFilter, const QString &searchText)
{
    const QString normalizedFilter = typeFilter.trimmed().toLower();
    static const QStringList allowedFilters = {
        QStringLiteral("all"),
        QStringLiteral("borrow"),
        QStringLiteral("return"),
        QStringLiteral("renew")
    };

    const QString nextMode = QStringLiteral("audit");
    if (m_mode != nextMode) {
        m_mode = nextMode;
        emit modeChanged();
    }

    m_filter = allowedFilters.contains(normalizedFilter)
                   ? normalizedFilter
                   : QStringLiteral("all");
    m_searchText = searchText.trimmed();
    m_startDate.clear();
    m_endDate.clear();
    m_sortMode = QStringLiteral("latest");
    refresh();
}

void BorrowListModel::loadRecords(const QString &statusFilter,
                                  const QString &searchText,
                                  const QString &startDate,
                                  const QString &endDate,
                                  const QString &sortMode)
{
    const QString normalizedFilter = statusFilter.trimmed().toLower();
    static const QStringList allowedFilters = {
        QStringLiteral("all"),
        QStringLiteral("pending"),
        QStringLiteral("borrowed"),
        QStringLiteral("overdue"),
        QStringLiteral("return_pending"),
        QStringLiteral("renew_pending"),
        QStringLiteral("returned"),
        QStringLiteral("rejected")
    };
    static const QStringList allowedSortModes = {
        QStringLiteral("latest"),
        QStringLiteral("oldest"),
        QStringLiteral("due"),
        QStringLiteral("overdue")
    };

    const QString nextMode = QStringLiteral("records");
    if (m_mode != nextMode) {
        m_mode = nextMode;
        emit modeChanged();
    }

    m_filter = allowedFilters.contains(normalizedFilter)
                   ? normalizedFilter
                   : QStringLiteral("all");
    m_searchText = searchText.trimmed();
    m_startDate = startDate.trimmed();
    m_endDate = endDate.trimmed();
    const QString normalizedSort = sortMode.trimmed().toLower();
    m_sortMode = allowedSortModes.contains(normalizedSort)
                     ? normalizedSort
                     : QStringLiteral("latest");
    refresh();
}

void BorrowListModel::refresh()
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

    if (!loadCurrentRows()) {
        const QString message = m_lastError.isEmpty()
                                    ? QStringLiteral("借阅数据加载失败。")
                                    : m_lastError;
        setBusy(false);
        emit refreshFailed(message);
        return;
    }

    setBusy(false);
    emit refreshed();
}

QVariantMap BorrowListModel::get(int row) const
{
    if (row < 0 || row >= m_items.size()) {
        return {};
    }
    return toMap(m_items.at(row));
}

void BorrowListModel::exportCurrentRecords(const QString &fileUrl)
{
    if (m_mode != QStringLiteral("records")) {
        emit exportFailed(QStringLiteral("请先进入借阅记录页面并加载需要导出的记录。"));
        return;
    }

    QString filePath;
    const QUrl url(fileUrl);
    if (url.isLocalFile()) {
        filePath = url.toLocalFile();
    } else {
        filePath = fileUrl.trimmed();
        if (filePath.startsWith(QStringLiteral("file:"), Qt::CaseInsensitive)) {
            filePath = QUrl(filePath).toLocalFile();
        }
    }

    if (filePath.isEmpty()) {
        emit exportFailed(QStringLiteral("导出路径无效，请重新选择保存位置。"));
        return;
    }
    if (!filePath.endsWith(QStringLiteral(".csv"), Qt::CaseInsensitive)) {
        filePath += QStringLiteral(".csv");
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        emit exportFailed(QStringLiteral("无法写入导出文件：%1").arg(file.errorString()));
        return;
    }

    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    stream << QChar(0xFEFF);
    stream << QStringLiteral("记录编号,读者姓名,读者账号,ISBN,书名,作者,状态,申请时间,批准时间,借出时间,应还时间,归还时间,逾期天数,续借次数,处理管理员,处理说明\n");

    for (const BorrowItem &item : m_items) {
        const QStringList row = {
            QString::number(item.recordId),
            item.userName,
            item.userAccount,
            item.isbn,
            item.title,
            item.author,
            item.statusText,
            item.requestTime,
            item.approveTime,
            item.borrowTime,
            item.dueTime,
            item.returnTime,
            QString::number(item.overdueDays),
            QString::number(item.renewCount),
            item.operatorName,
            item.rejectReason
        };

        QStringList escaped;
        escaped.reserve(row.size());
        for (const QString &cell : row) {
            escaped.append(csvCell(cell));
        }
        stream << escaped.join(QLatin1Char(',')) << QLatin1Char('\n');
    }

    stream.flush();
    if (stream.status() != QTextStream::Ok) {
        file.close();
        emit exportFailed(QStringLiteral("导出文件写入不完整，请检查磁盘空间或目录权限。"));
        return;
    }

    file.close();
    emit exportSucceeded(filePath,
                         QStringLiteral("已导出 %1 条借阅记录。").arg(m_items.size()));
}

bool BorrowListModel::loadCurrentRows()
{
    resetSummary();
    if (m_mode == QStringLiteral("audit")) {
        return loadAuditSummary() && loadAuditRows();
    }
    if (m_mode == QStringLiteral("records")) {
        return validateRecordDates() && loadRecordSummary() && loadRecordRows();
    }
    return loadMineSummary() && loadMineRows();
}

bool BorrowListModel::loadMineSummary()
{
    SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn() || session->admin()) {
        setLastError(QStringLiteral("当前账号不是有效读者账号。"));
        return false;
    }

    DatabaseManager *databaseManager = DatabaseManager::instance();
    QSqlQuery query(databaseManager->database());
    query.prepare(QStringLiteral(
        "SELECT "
        "SUM(br.status = 'pending') AS pending_count, "
        "SUM((br.status = 'borrowed' AND (br.due_time IS NULL OR br.due_time >= NOW())) "
        "    OR br.status IN ('return_pending', 'renew_pending')) AS active_count, "
        "SUM(br.status = 'borrowed' AND br.due_time < NOW()) AS overdue_count, "
        "SUM(br.status IN ('returned', 'rejected')) AS finished_count "
        "FROM borrow_records br WHERE br.user_id = :user_id"));
    query.bindValue(QStringLiteral(":user_id"), session->userId());

    if (!query.exec() || !query.next()) {
        setLastError(QStringLiteral("借阅概况加载失败：%1").arg(query.lastError().text()));
        return false;
    }

    m_pendingCount = query.value(QStringLiteral("pending_count")).toInt();
    m_activeCount = query.value(QStringLiteral("active_count")).toInt();
    m_overdueCount = query.value(QStringLiteral("overdue_count")).toInt();
    m_finishedCount = query.value(QStringLiteral("finished_count")).toInt();
    emit summaryChanged();
    return true;
}

bool BorrowListModel::loadAuditSummary()
{
    SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn() || !session->admin()) {
        setLastError(QStringLiteral("当前账号没有借阅审核权限。"));
        return false;
    }

    DatabaseManager *databaseManager = DatabaseManager::instance();
    QSqlQuery query(databaseManager->database());
    if (!query.exec(QStringLiteral(
            "SELECT "
            "SUM(status = 'pending') AS borrow_count, "
            "SUM(status = 'return_pending') AS return_count, "
            "SUM(status = 'renew_pending') AS renew_count "
            "FROM borrow_records "
            "WHERE status IN ('pending', 'return_pending', 'renew_pending')"))
        || !query.next()) {
        setLastError(QStringLiteral("审核概况加载失败：%1").arg(query.lastError().text()));
        return false;
    }

    m_borrowRequestCount = query.value(QStringLiteral("borrow_count")).toInt();
    m_returnRequestCount = query.value(QStringLiteral("return_count")).toInt();
    m_renewRequestCount = query.value(QStringLiteral("renew_count")).toInt();
    emit summaryChanged();
    return true;
}

bool BorrowListModel::loadRecordSummary()
{
    SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn() || !session->admin()) {
        setLastError(QStringLiteral("当前账号没有查看全部借阅记录的权限。"));
        return false;
    }

    DatabaseManager *databaseManager = DatabaseManager::instance();
    QSqlQuery query(databaseManager->database());
    if (!query.exec(QStringLiteral(
            "SELECT "
            "COUNT(*) AS total_count, "
            "COALESCE(SUM(status IN ('borrowed', 'return_pending', 'renew_pending')), 0) AS active_count, "
            "COALESCE(SUM(status = 'borrowed' AND due_time < NOW()), 0) AS overdue_count, "
            "COALESCE(SUM(status = 'returned'), 0) AS returned_count "
            "FROM borrow_records"))
        || !query.next()) {
        setLastError(QStringLiteral("借阅记录概况加载失败：%1").arg(query.lastError().text()));
        return false;
    }

    m_recordTotalCount = query.value(QStringLiteral("total_count")).toInt();
    m_recordActiveCount = query.value(QStringLiteral("active_count")).toInt();
    m_recordOverdueCount = query.value(QStringLiteral("overdue_count")).toInt();
    m_recordReturnedCount = query.value(QStringLiteral("returned_count")).toInt();
    emit summaryChanged();
    return true;
}

bool BorrowListModel::validateRecordDates()
{
    QDate start;
    QDate end;

    if (!m_startDate.isEmpty()) {
        start = QDate::fromString(m_startDate, QStringLiteral("yyyy-MM-dd"));
        if (!start.isValid()) {
            setLastError(QStringLiteral("开始日期格式无效，请使用 yyyy-MM-dd。"));
            return false;
        }
    }
    if (!m_endDate.isEmpty()) {
        end = QDate::fromString(m_endDate, QStringLiteral("yyyy-MM-dd"));
        if (!end.isValid()) {
            setLastError(QStringLiteral("结束日期格式无效，请使用 yyyy-MM-dd。"));
            return false;
        }
    }
    if (start.isValid() && end.isValid() && start > end) {
        setLastError(QStringLiteral("开始日期不能晚于结束日期。"));
        return false;
    }
    return true;
}

bool BorrowListModel::loadMineRows()
{
    SessionManager *session = SessionManager::instance();
    DatabaseManager *databaseManager = DatabaseManager::instance();

    int maxRenewals = 1;
    QSqlQuery rulesQuery(databaseManager->database());
    rulesQuery.prepare(QStringLiteral("SELECT max_renewals FROM borrow_rules WHERE id = 1"));
    if (!rulesQuery.exec() || !rulesQuery.next()) {
        setLastError(rulesQuery.lastError().isValid()
                         ? QStringLiteral("借阅规则读取失败：%1。请检查预约与借阅规则数据库迁移。")
                               .arg(rulesQuery.lastError().text())
                         : QStringLiteral("借阅规则尚未初始化，请执行预约与借阅规则数据库迁移。"));
        return false;
    }
    maxRenewals = rulesQuery.value(QStringLiteral("max_renewals")).toInt();

    QStringList conditions;
    conditions << QStringLiteral("br.user_id = :user_id");

    if (m_filter == QStringLiteral("pending")) {
        conditions << QStringLiteral("br.status = 'pending'");
    } else if (m_filter == QStringLiteral("active")) {
        conditions << QStringLiteral(
            "((br.status = 'borrowed' AND (br.due_time IS NULL OR br.due_time >= NOW())) "
            "OR br.status IN ('return_pending', 'renew_pending'))");
    } else if (m_filter == QStringLiteral("overdue")) {
        conditions << QStringLiteral("br.status = 'borrowed' AND br.due_time < NOW()");
    } else if (m_filter == QStringLiteral("finished")) {
        conditions << QStringLiteral("br.status IN ('returned', 'rejected')");
    }

    if (!m_searchText.isEmpty()) {
        conditions << QStringLiteral("(b.title LIKE :search_title OR b.author LIKE :search_author)");
    }

    const QString statement = QStringLiteral(
        "SELECT br.id, br.user_id, br.book_id, br.request_time, br.approve_time, "
        "br.borrow_time, br.due_time, br.return_time, br.status, br.renew_count, "
        "br.reject_reason, b.isbn, b.title, b.author, b.cover_path, b.location, "
        "b.available_count, b.total_count, u.name AS user_name, u.account AS user_account, "
        "'' AS operator_name "
        "FROM borrow_records br "
        "INNER JOIN books b ON b.id = br.book_id "
        "INNER JOIN users u ON u.id = br.user_id "
        "WHERE %1 "
        "ORDER BY br.updated_at DESC, br.id DESC")
                                  .arg(conditions.join(QStringLiteral(" AND ")));

    QSqlQuery query(databaseManager->database());
    query.prepare(statement);
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!m_searchText.isEmpty()) {
        const QString pattern = QStringLiteral("%") + m_searchText + QStringLiteral("%");
        query.bindValue(QStringLiteral(":search_title"), pattern);
        query.bindValue(QStringLiteral(":search_author"), pattern);
    }

    if (!query.exec()) {
        setLastError(QStringLiteral("我的借阅加载失败：%1").arg(query.lastError().text()));
        return false;
    }

    QVector<BorrowItem> items;
    const QDateTime now = QDateTime::currentDateTime();
    while (query.next()) {
        BorrowItem item;
        item.recordId = query.value(QStringLiteral("id")).toInt();
        item.bookId = query.value(QStringLiteral("book_id")).toInt();
        item.userId = query.value(QStringLiteral("user_id")).toInt();
        item.userName = query.value(QStringLiteral("user_name")).toString();
        item.userAccount = query.value(QStringLiteral("user_account")).toString();
        item.isbn = query.value(QStringLiteral("isbn")).toString();
        item.title = query.value(QStringLiteral("title")).toString();
        item.author = query.value(QStringLiteral("author")).toString();
        item.coverPath = normalizeCoverPath(query.value(QStringLiteral("cover_path")).toString());
        item.location = query.value(QStringLiteral("location")).toString();
        item.requestTime = formatDateTime(query.value(QStringLiteral("request_time")));
        item.approveTime = formatDateTime(query.value(QStringLiteral("approve_time")));
        item.borrowTime = formatDateTime(query.value(QStringLiteral("borrow_time")));
        item.dueTime = formatDateTime(query.value(QStringLiteral("due_time")));
        item.returnTime = formatDateTime(query.value(QStringLiteral("return_time")));
        item.rawStatus = query.value(QStringLiteral("status")).toString();
        item.renewCount = query.value(QStringLiteral("renew_count")).toInt();
        item.rejectReason = query.value(QStringLiteral("reject_reason")).toString();
        item.availableCount = query.value(QStringLiteral("available_count")).toInt();
        item.totalCount = query.value(QStringLiteral("total_count")).toInt();
        item.operatorName = query.value(QStringLiteral("operator_name")).toString();

        const QDateTime dueDateTime = query.value(QStringLiteral("due_time")).toDateTime();
        const QDateTime returnDateTime = query.value(QStringLiteral("return_time")).toDateTime();
        item.displayStatus = displayStatusFor(item.rawStatus, dueDateTime);
        item.statusText = statusTextFor(item.displayStatus);
        item.statusTone = statusToneFor(item.displayStatus);
        item.daysRemaining = dueDateTime.isValid() && !returnDateTime.isValid()
                                 ? static_cast<int>(qMax<qint64>(0, now.daysTo(dueDateTime)))
                                 : 0;
        const QDateTime overdueEnd = returnDateTime.isValid() ? returnDateTime : now;
        item.overdueDays = dueDateTime.isValid() && dueDateTime < overdueEnd
                               ? static_cast<int>(qMax<qint64>(1, dueDateTime.daysTo(overdueEnd)))
                               : 0;
        item.requestType = requestTypeFor(item.rawStatus);
        item.requestTypeText = requestTypeTextFor(item.requestType);
        item.canReturn = item.rawStatus == QStringLiteral("borrowed");
        item.canRenew = item.rawStatus == QStringLiteral("borrowed")
                        && item.renewCount < maxRenewals
                        && dueDateTime.isValid()
                        && dueDateTime >= now;
        items.append(item);
    }

    replaceItems(std::move(items));
    return true;
}

bool BorrowListModel::loadAuditRows()
{
    DatabaseManager *databaseManager = DatabaseManager::instance();

    QStringList conditions;
    conditions << QStringLiteral("br.status IN ('pending', 'return_pending', 'renew_pending')");

    if (m_filter == QStringLiteral("borrow")) {
        conditions << QStringLiteral("br.status = 'pending'");
    } else if (m_filter == QStringLiteral("return")) {
        conditions << QStringLiteral("br.status = 'return_pending'");
    } else if (m_filter == QStringLiteral("renew")) {
        conditions << QStringLiteral("br.status = 'renew_pending'");
    }

    if (!m_searchText.isEmpty()) {
        conditions << QStringLiteral(
            "(b.title LIKE :search_title OR b.author LIKE :search_author "
            "OR u.name LIKE :search_user_name OR u.account LIKE :search_user_account)");
    }

    const QString statement = QStringLiteral(
        "SELECT br.id, br.user_id, br.book_id, br.updated_at AS request_time, br.approve_time, "
        "br.borrow_time, br.due_time, br.return_time, br.status, br.renew_count, "
        "br.reject_reason, b.isbn, b.title, b.author, b.cover_path, b.location, "
        "b.available_count, b.total_count, u.name AS user_name, u.account AS user_account, "
        "'' AS operator_name "
        "FROM borrow_records br "
        "INNER JOIN books b ON b.id = br.book_id "
        "INNER JOIN users u ON u.id = br.user_id "
        "WHERE %1 "
        "ORDER BY FIELD(br.status, 'pending', 'return_pending', 'renew_pending'), "
        "br.updated_at ASC, br.id ASC")
                                  .arg(conditions.join(QStringLiteral(" AND ")));

    QSqlQuery query(databaseManager->database());
    query.prepare(statement);
    if (!m_searchText.isEmpty()) {
        const QString pattern = QStringLiteral("%") + m_searchText + QStringLiteral("%");
        query.bindValue(QStringLiteral(":search_title"), pattern);
        query.bindValue(QStringLiteral(":search_author"), pattern);
        query.bindValue(QStringLiteral(":search_user_name"), pattern);
        query.bindValue(QStringLiteral(":search_user_account"), pattern);
    }

    if (!query.exec()) {
        setLastError(QStringLiteral("审核列表加载失败：%1").arg(query.lastError().text()));
        return false;
    }

    QVector<BorrowItem> items;
    const QDateTime now = QDateTime::currentDateTime();
    while (query.next()) {
        BorrowItem item;
        item.recordId = query.value(QStringLiteral("id")).toInt();
        item.bookId = query.value(QStringLiteral("book_id")).toInt();
        item.userId = query.value(QStringLiteral("user_id")).toInt();
        item.userName = query.value(QStringLiteral("user_name")).toString();
        item.userAccount = query.value(QStringLiteral("user_account")).toString();
        item.isbn = query.value(QStringLiteral("isbn")).toString();
        item.title = query.value(QStringLiteral("title")).toString();
        item.author = query.value(QStringLiteral("author")).toString();
        item.coverPath = normalizeCoverPath(query.value(QStringLiteral("cover_path")).toString());
        item.location = query.value(QStringLiteral("location")).toString();
        item.requestTime = formatDateTime(query.value(QStringLiteral("request_time")));
        item.approveTime = formatDateTime(query.value(QStringLiteral("approve_time")));
        item.borrowTime = formatDateTime(query.value(QStringLiteral("borrow_time")));
        item.dueTime = formatDateTime(query.value(QStringLiteral("due_time")));
        item.returnTime = formatDateTime(query.value(QStringLiteral("return_time")));
        item.rawStatus = query.value(QStringLiteral("status")).toString();
        item.renewCount = query.value(QStringLiteral("renew_count")).toInt();
        item.rejectReason = query.value(QStringLiteral("reject_reason")).toString();
        item.availableCount = query.value(QStringLiteral("available_count")).toInt();
        item.totalCount = query.value(QStringLiteral("total_count")).toInt();
        item.operatorName = query.value(QStringLiteral("operator_name")).toString();

        const QDateTime dueDateTime = query.value(QStringLiteral("due_time")).toDateTime();
        const QDateTime returnDateTime = query.value(QStringLiteral("return_time")).toDateTime();
        item.displayStatus = displayStatusFor(item.rawStatus, dueDateTime);
        item.statusText = statusTextFor(item.displayStatus);
        item.statusTone = statusToneFor(item.displayStatus);
        item.daysRemaining = dueDateTime.isValid() && !returnDateTime.isValid()
                                 ? static_cast<int>(qMax<qint64>(0, now.daysTo(dueDateTime)))
                                 : 0;
        const QDateTime overdueEnd = returnDateTime.isValid() ? returnDateTime : now;
        item.overdueDays = dueDateTime.isValid() && dueDateTime < overdueEnd
                               ? static_cast<int>(qMax<qint64>(1, dueDateTime.daysTo(overdueEnd)))
                               : 0;
        item.requestType = requestTypeFor(item.rawStatus);
        item.requestTypeText = requestTypeTextFor(item.requestType);
        items.append(item);
    }

    replaceItems(std::move(items));
    return true;
}

bool BorrowListModel::loadRecordRows()
{
    DatabaseManager *databaseManager = DatabaseManager::instance();

    QStringList conditions;
    conditions << QStringLiteral("1 = 1");

    if (m_filter == QStringLiteral("pending")) {
        conditions << QStringLiteral("br.status = 'pending'");
    } else if (m_filter == QStringLiteral("borrowed")) {
        conditions << QStringLiteral(
            "br.status = 'borrowed' AND (br.due_time IS NULL OR br.due_time >= NOW())");
    } else if (m_filter == QStringLiteral("overdue")) {
        conditions << QStringLiteral("br.status = 'borrowed' AND br.due_time < NOW()");
    } else if (m_filter == QStringLiteral("return_pending")) {
        conditions << QStringLiteral("br.status = 'return_pending'");
    } else if (m_filter == QStringLiteral("renew_pending")) {
        conditions << QStringLiteral("br.status = 'renew_pending'");
    } else if (m_filter == QStringLiteral("returned")) {
        conditions << QStringLiteral("br.status = 'returned'");
    } else if (m_filter == QStringLiteral("rejected")) {
        conditions << QStringLiteral("br.status = 'rejected'");
    }

    if (!m_searchText.isEmpty()) {
        conditions << QStringLiteral(
            "(b.title LIKE :search_title OR b.author LIKE :search_author "
            "OR b.isbn LIKE :search_isbn OR u.name LIKE :search_user_name "
            "OR u.account LIKE :search_user_account)");
    }
    if (!m_startDate.isEmpty()) {
        conditions << QStringLiteral("DATE(br.request_time) >= :start_date");
    }
    if (!m_endDate.isEmpty()) {
        conditions << QStringLiteral("DATE(br.request_time) <= :end_date");
    }

    QString orderBy = QStringLiteral("br.updated_at DESC, br.id DESC");
    if (m_sortMode == QStringLiteral("oldest")) {
        orderBy = QStringLiteral("br.request_time ASC, br.id ASC");
    } else if (m_sortMode == QStringLiteral("due")) {
        orderBy = QStringLiteral("br.due_time IS NULL, br.due_time ASC, br.id DESC");
    } else if (m_sortMode == QStringLiteral("overdue")) {
        orderBy = QStringLiteral(
            "CASE WHEN br.status = 'borrowed' AND br.due_time < NOW() THEN 0 ELSE 1 END, "
            "br.due_time ASC, br.updated_at DESC");
    }

    const QString statement = QStringLiteral(
        "SELECT br.id, br.user_id, br.book_id, br.request_time, br.approve_time, "
        "br.borrow_time, br.due_time, br.return_time, br.status, br.renew_count, "
        "br.reject_reason, b.isbn, b.title, b.author, b.cover_path, b.location, "
        "b.available_count, b.total_count, u.name AS user_name, u.account AS user_account, "
        "COALESCE(op.name, '') AS operator_name "
        "FROM borrow_records br "
        "INNER JOIN books b ON b.id = br.book_id "
        "INNER JOIN users u ON u.id = br.user_id "
        "LEFT JOIN users op ON op.id = br.operator_id "
        "WHERE %1 ORDER BY %2")
                                  .arg(conditions.join(QStringLiteral(" AND ")), orderBy);

    QSqlQuery query(databaseManager->database());
    query.prepare(statement);
    if (!m_searchText.isEmpty()) {
        const QString pattern = QStringLiteral("%") + m_searchText + QStringLiteral("%");
        query.bindValue(QStringLiteral(":search_title"), pattern);
        query.bindValue(QStringLiteral(":search_author"), pattern);
        query.bindValue(QStringLiteral(":search_isbn"), pattern);
        query.bindValue(QStringLiteral(":search_user_name"), pattern);
        query.bindValue(QStringLiteral(":search_user_account"), pattern);
    }
    if (!m_startDate.isEmpty()) {
        query.bindValue(QStringLiteral(":start_date"),
                        QDate::fromString(m_startDate, QStringLiteral("yyyy-MM-dd")));
    }
    if (!m_endDate.isEmpty()) {
        query.bindValue(QStringLiteral(":end_date"),
                        QDate::fromString(m_endDate, QStringLiteral("yyyy-MM-dd")));
    }

    if (!query.exec()) {
        setLastError(QStringLiteral("借阅记录加载失败：%1").arg(query.lastError().text()));
        return false;
    }

    QVector<BorrowItem> items;
    const QDateTime now = QDateTime::currentDateTime();
    while (query.next()) {
        BorrowItem item;
        item.recordId = query.value(QStringLiteral("id")).toInt();
        item.bookId = query.value(QStringLiteral("book_id")).toInt();
        item.userId = query.value(QStringLiteral("user_id")).toInt();
        item.userName = query.value(QStringLiteral("user_name")).toString();
        item.userAccount = query.value(QStringLiteral("user_account")).toString();
        item.isbn = query.value(QStringLiteral("isbn")).toString();
        item.title = query.value(QStringLiteral("title")).toString();
        item.author = query.value(QStringLiteral("author")).toString();
        item.coverPath = normalizeCoverPath(query.value(QStringLiteral("cover_path")).toString());
        item.location = query.value(QStringLiteral("location")).toString();
        item.requestTime = formatDateTime(query.value(QStringLiteral("request_time")));
        item.approveTime = formatDateTime(query.value(QStringLiteral("approve_time")));
        item.borrowTime = formatDateTime(query.value(QStringLiteral("borrow_time")));
        item.dueTime = formatDateTime(query.value(QStringLiteral("due_time")));
        item.returnTime = formatDateTime(query.value(QStringLiteral("return_time")));
        item.rawStatus = query.value(QStringLiteral("status")).toString();
        item.renewCount = query.value(QStringLiteral("renew_count")).toInt();
        item.rejectReason = query.value(QStringLiteral("reject_reason")).toString();
        item.availableCount = query.value(QStringLiteral("available_count")).toInt();
        item.totalCount = query.value(QStringLiteral("total_count")).toInt();
        item.operatorName = query.value(QStringLiteral("operator_name")).toString();

        const QDateTime dueDateTime = query.value(QStringLiteral("due_time")).toDateTime();
        const QDateTime returnDateTime = query.value(QStringLiteral("return_time")).toDateTime();
        item.displayStatus = displayStatusFor(item.rawStatus, dueDateTime);
        item.statusText = statusTextFor(item.displayStatus);
        item.statusTone = statusToneFor(item.displayStatus);
        item.daysRemaining = dueDateTime.isValid() && !returnDateTime.isValid()
                                 ? static_cast<int>(qMax<qint64>(0, now.daysTo(dueDateTime)))
                                 : 0;
        const QDateTime overdueEnd = returnDateTime.isValid() ? returnDateTime : now;
        item.overdueDays = dueDateTime.isValid() && dueDateTime < overdueEnd
                               ? static_cast<int>(qMax<qint64>(1, dueDateTime.daysTo(overdueEnd)))
                               : 0;
        item.requestType = requestTypeFor(item.rawStatus);
        item.requestTypeText = requestTypeTextFor(item.requestType);
        item.canReturn = item.rawStatus == QStringLiteral("borrowed");
        item.canRenew = item.rawStatus == QStringLiteral("borrowed")
                        && item.renewCount < 1
                        && dueDateTime.isValid()
                        && dueDateTime >= now;
        item.canAdminReturn = item.rawStatus == QStringLiteral("borrowed")
                              || item.rawStatus == QStringLiteral("return_pending");
        items.append(item);
    }

    replaceItems(std::move(items));
    return true;
}

void BorrowListModel::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void BorrowListModel::setLastError(const QString &message)
{
    if (m_lastError == message) {
        return;
    }
    m_lastError = message;
    emit lastErrorChanged();
}

void BorrowListModel::replaceItems(QVector<BorrowItem> items)
{
    beginResetModel();
    m_items = std::move(items);
    endResetModel();
    emit countChanged();
}

void BorrowListModel::resetSummary()
{
    m_pendingCount = 0;
    m_activeCount = 0;
    m_overdueCount = 0;
    m_finishedCount = 0;
    m_borrowRequestCount = 0;
    m_returnRequestCount = 0;
    m_renewRequestCount = 0;
    m_recordTotalCount = 0;
    m_recordActiveCount = 0;
    m_recordOverdueCount = 0;
    m_recordReturnedCount = 0;
    emit summaryChanged();
}

QString BorrowListModel::normalizeCoverPath(const QString &path)
{
    QString normalized = path.trimmed();
    if (normalized.isEmpty()) {
        return QStringLiteral("qrc:/Resource/Images/default_book_cover.png");
    }
    normalized.replace(QStringLiteral("qrc:/Resources/"), QStringLiteral("qrc:/Resource/"));
    return normalized;
}

QString BorrowListModel::formatDateTime(const QVariant &value)
{
    const QDateTime dateTime = value.toDateTime();
    return dateTime.isValid() ? dateTime.toString(QStringLiteral("yyyy-MM-dd HH:mm")) : QString();
}

QString BorrowListModel::displayStatusFor(const QString &rawStatus, const QDateTime &dueTime)
{
    if (rawStatus == QStringLiteral("borrowed")
        && dueTime.isValid()
        && dueTime < QDateTime::currentDateTime()) {
        return QStringLiteral("overdue");
    }
    return rawStatus;
}

QString BorrowListModel::statusTextFor(const QString &displayStatus)
{
    if (displayStatus == QStringLiteral("pending")) return QStringLiteral("待审核");
    if (displayStatus == QStringLiteral("borrowed")) return QStringLiteral("借阅中");
    if (displayStatus == QStringLiteral("overdue")) return QStringLiteral("已逾期");
    if (displayStatus == QStringLiteral("returned")) return QStringLiteral("已归还");
    if (displayStatus == QStringLiteral("rejected")) return QStringLiteral("已拒绝");
    if (displayStatus == QStringLiteral("return_pending")) return QStringLiteral("归还待确认");
    if (displayStatus == QStringLiteral("renew_pending")) return QStringLiteral("续借待审核");
    return QStringLiteral("未知状态");
}

QString BorrowListModel::statusToneFor(const QString &displayStatus)
{
    if (displayStatus == QStringLiteral("borrowed")) return QStringLiteral("success");
    if (displayStatus == QStringLiteral("returned")) return QStringLiteral("info");
    if (displayStatus == QStringLiteral("overdue") || displayStatus == QStringLiteral("rejected")) {
        return QStringLiteral("danger");
    }
    return QStringLiteral("warning");
}

QString BorrowListModel::requestTypeFor(const QString &rawStatus)
{
    if (rawStatus == QStringLiteral("return_pending")) return QStringLiteral("return");
    if (rawStatus == QStringLiteral("renew_pending")) return QStringLiteral("renew");
    return QStringLiteral("borrow");
}

QString BorrowListModel::requestTypeTextFor(const QString &requestType)
{
    if (requestType == QStringLiteral("return")) return QStringLiteral("归还确认");
    if (requestType == QStringLiteral("renew")) return QStringLiteral("续借审核");
    return QStringLiteral("借阅申请");
}

QString BorrowListModel::csvCell(const QString &value)
{
    QString escaped = value;
    escaped.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QLatin1Char('"') + escaped + QLatin1Char('"');
}

QVariantMap BorrowListModel::toMap(const BorrowItem &item)
{
    return {
        {QStringLiteral("recordId"), item.recordId},
        {QStringLiteral("bookId"), item.bookId},
        {QStringLiteral("userId"), item.userId},
        {QStringLiteral("userName"), item.userName},
        {QStringLiteral("userAccount"), item.userAccount},
        {QStringLiteral("isbn"), item.isbn},
        {QStringLiteral("title"), item.title},
        {QStringLiteral("author"), item.author},
        {QStringLiteral("coverPath"), item.coverPath},
        {QStringLiteral("location"), item.location},
        {QStringLiteral("requestTime"), item.requestTime},
        {QStringLiteral("approveTime"), item.approveTime},
        {QStringLiteral("borrowTime"), item.borrowTime},
        {QStringLiteral("dueTime"), item.dueTime},
        {QStringLiteral("returnTime"), item.returnTime},
        {QStringLiteral("rawStatus"), item.rawStatus},
        {QStringLiteral("displayStatus"), item.displayStatus},
        {QStringLiteral("statusText"), item.statusText},
        {QStringLiteral("statusTone"), item.statusTone},
        {QStringLiteral("renewCount"), item.renewCount},
        {QStringLiteral("rejectReason"), item.rejectReason},
        {QStringLiteral("daysRemaining"), item.daysRemaining},
        {QStringLiteral("overdueDays"), item.overdueDays},
        {QStringLiteral("requestType"), item.requestType},
        {QStringLiteral("requestTypeText"), item.requestTypeText},
        {QStringLiteral("availableCount"), item.availableCount},
        {QStringLiteral("totalCount"), item.totalCount},
        {QStringLiteral("canReturn"), item.canReturn},
        {QStringLiteral("canRenew"), item.canRenew},
        {QStringLiteral("operatorName"), item.operatorName},
        {QStringLiteral("canAdminReturn"), item.canAdminReturn}
    };
}
