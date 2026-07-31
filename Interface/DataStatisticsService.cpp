#include "DataStatisticsService.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QDate>
#include <QDateTime>
#include <QMap>
#include <QSqlError>
#include <QSqlQuery>
#include <QTime>
#include <QVariant>

namespace {

int normalizedDays(int days)
{
    return days == 30 ? 30 : 7;
}

QVariantMap statusItem(const QString &name, int count, const QString &key)
{
    QVariantMap item;
    item.insert(QStringLiteral("name"), name);
    item.insert(QStringLiteral("count"), count);
    item.insert(QStringLiteral("key"), key);
    return item;
}

} // namespace

DataStatisticsService::DataStatisticsService(QObject *parent)
    : QObject(parent)
{
}

bool DataStatisticsService::busy() const
{
    return m_busy;
}

QString DataStatisticsService::lastError() const
{
    return m_lastError;
}

QString DataStatisticsService::lastUpdatedText() const
{
    return m_lastUpdatedText;
}

int DataStatisticsService::selectedDays() const
{
    return m_selectedDays;
}

QVariantMap DataStatisticsService::summary() const
{
    return m_summary;
}

QVariantList DataStatisticsService::categoryInventory() const
{
    return m_categoryInventory;
}

QVariantList DataStatisticsService::bookRanking() const
{
    return m_bookRanking;
}

QVariantList DataStatisticsService::userRanking() const
{
    return m_userRanking;
}

QVariantList DataStatisticsService::borrowStatusDistribution() const
{
    return m_borrowStatusDistribution;
}

QVariantList DataStatisticsService::borrowTrend() const
{
    return m_borrowTrend;
}

QVariantList DataStatisticsService::communityTrend() const
{
    return m_communityTrend;
}

void DataStatisticsService::refresh(int days)
{
    if (m_busy) {
        return;
    }

    const SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn() || !session->admin()) {
        fail(QStringLiteral("当前账号没有数据统计权限。"));
        return;
    }

    setBusy(true);
    setLastError(QString());

    QSqlDatabase database;
    if (!prepareDatabase(database)) {
        return;
    }

    const int selectedDays = normalizedDays(days);
    const QDate startDate = QDate::currentDate().addDays(-(selectedDays - 1));
    const QDateTime startDateTime(startDate, QTime(0, 0));

    QVariantMap summary;
    QVariantList categoryInventory;
    QVariantList bookRanking;
    QVariantList userRanking;
    QVariantList borrowStatusDistribution;
    QVariantList borrowTrend;
    QVariantList communityTrend;

    QSqlQuery summaryQuery(database);
    summaryQuery.prepare(QStringLiteral(
        "SELECT "
        "(SELECT COUNT(*) FROM books WHERE is_deleted=0) AS book_types, "
        "(SELECT COALESCE(SUM(total_count),0) FROM books WHERE is_deleted=0) AS total_inventory, "
        "(SELECT COALESCE(SUM(available_count),0) FROM books WHERE is_deleted=0) AS available_inventory, "
        "(SELECT COUNT(*) FROM users WHERE role='reader') AS reader_count, "
        "(SELECT COUNT(*) FROM borrow_records) AS total_borrow_records, "
        "(SELECT COUNT(*) FROM borrow_records WHERE status IN ('borrowed','return_pending','renew_pending')) AS active_borrows, "
        "(SELECT COUNT(*) FROM borrow_records WHERE status IN ('borrowed','return_pending','renew_pending') AND due_time<NOW()) AS overdue_borrows, "
        "(SELECT COUNT(*) FROM community_posts WHERE status='published') AS published_posts, "
        "(SELECT COUNT(*) FROM community_comments cc JOIN community_posts cp ON cp.id=cc.post_id "
        " WHERE cc.status='published' AND cp.status='published') AS published_comments, "
        "(SELECT COUNT(*) FROM post_likes pl JOIN community_posts cp ON cp.id=pl.post_id "
        " WHERE cp.status='published') AS total_likes"));
    if (!summaryQuery.exec() || !summaryQuery.next()) {
        fail(QStringLiteral("数据统计概览读取失败：%1").arg(summaryQuery.lastError().text()));
        return;
    }

    const int activeBorrows = summaryQuery.value(QStringLiteral("active_borrows")).toInt();
    const int overdueBorrows = summaryQuery.value(QStringLiteral("overdue_borrows")).toInt();
    summary.insert(QStringLiteral("bookTypes"), summaryQuery.value(QStringLiteral("book_types")).toInt());
    summary.insert(QStringLiteral("totalInventory"), summaryQuery.value(QStringLiteral("total_inventory")).toInt());
    summary.insert(QStringLiteral("availableInventory"), summaryQuery.value(QStringLiteral("available_inventory")).toInt());
    summary.insert(QStringLiteral("readerCount"), summaryQuery.value(QStringLiteral("reader_count")).toInt());
    summary.insert(QStringLiteral("totalBorrowRecords"), summaryQuery.value(QStringLiteral("total_borrow_records")).toInt());
    summary.insert(QStringLiteral("activeBorrows"), activeBorrows);
    summary.insert(QStringLiteral("overdueBorrows"), overdueBorrows);
    summary.insert(QStringLiteral("overdueRatio"), activeBorrows > 0
                                                        ? static_cast<double>(overdueBorrows) * 100.0 / activeBorrows
                                                        : 0.0);
    summary.insert(QStringLiteral("publishedPosts"), summaryQuery.value(QStringLiteral("published_posts")).toInt());
    summary.insert(QStringLiteral("publishedComments"), summaryQuery.value(QStringLiteral("published_comments")).toInt());
    summary.insert(QStringLiteral("totalLikes"), summaryQuery.value(QStringLiteral("total_likes")).toInt());

    QSqlQuery periodSummaryQuery(database);
    periodSummaryQuery.prepare(QStringLiteral(
        "SELECT "
        "(SELECT COUNT(*) FROM borrow_records WHERE borrow_time IS NOT NULL AND borrow_time>=:borrow_start) AS period_borrows, "
        "(SELECT COUNT(*) FROM community_posts WHERE status='published' AND created_at>=:post_start) AS period_posts, "
        "(SELECT COUNT(*) FROM community_comments cc JOIN community_posts cp ON cp.id=cc.post_id "
        " WHERE cc.status='published' AND cp.status='published' AND cc.created_at>=:comment_start) AS period_comments, "
        "(SELECT COUNT(*) FROM post_likes pl JOIN community_posts cp ON cp.id=pl.post_id "
        " WHERE cp.status='published' AND pl.created_at>=:like_start) AS period_likes"));
    periodSummaryQuery.bindValue(QStringLiteral(":borrow_start"), startDateTime);
    periodSummaryQuery.bindValue(QStringLiteral(":post_start"), startDateTime);
    periodSummaryQuery.bindValue(QStringLiteral(":comment_start"), startDateTime);
    periodSummaryQuery.bindValue(QStringLiteral(":like_start"), startDateTime);
    if (!periodSummaryQuery.exec() || !periodSummaryQuery.next()) {
        fail(QStringLiteral("时间范围统计读取失败：%1").arg(periodSummaryQuery.lastError().text()));
        return;
    }

    const int periodPosts = periodSummaryQuery.value(QStringLiteral("period_posts")).toInt();
    const int periodComments = periodSummaryQuery.value(QStringLiteral("period_comments")).toInt();
    const int periodLikes = periodSummaryQuery.value(QStringLiteral("period_likes")).toInt();
    summary.insert(QStringLiteral("periodBorrowCount"), periodSummaryQuery.value(QStringLiteral("period_borrows")).toInt());
    summary.insert(QStringLiteral("periodPosts"), periodPosts);
    summary.insert(QStringLiteral("periodComments"), periodComments);
    summary.insert(QStringLiteral("periodLikes"), periodLikes);
    summary.insert(QStringLiteral("periodCommunityActivity"), periodPosts + periodComments + periodLikes);

    QSqlQuery categoryQuery(database);
    categoryQuery.prepare(QStringLiteral(
        "SELECT c.id, c.name, COUNT(b.id) AS book_types, "
        "COALESCE(SUM(b.total_count),0) AS total_count, "
        "COALESCE(SUM(b.available_count),0) AS available_count, "
        "COALESCE(SUM(b.total_count-b.available_count),0) AS lent_count "
        "FROM categories c "
        "LEFT JOIN books b ON b.category_id=c.id AND b.is_deleted=0 "
        "GROUP BY c.id, c.name "
        "ORDER BY total_count DESC, book_types DESC, c.name ASC LIMIT 10"));
    if (!categoryQuery.exec()) {
        fail(QStringLiteral("分类馆藏统计读取失败：%1").arg(categoryQuery.lastError().text()));
        return;
    }

    while (categoryQuery.next()) {
        QVariantMap item;
        item.insert(QStringLiteral("categoryId"), categoryQuery.value(QStringLiteral("id")).toInt());
        item.insert(QStringLiteral("name"), categoryQuery.value(QStringLiteral("name")).toString());
        item.insert(QStringLiteral("bookTypes"), categoryQuery.value(QStringLiteral("book_types")).toInt());
        item.insert(QStringLiteral("totalCount"), categoryQuery.value(QStringLiteral("total_count")).toInt());
        item.insert(QStringLiteral("availableCount"), categoryQuery.value(QStringLiteral("available_count")).toInt());
        item.insert(QStringLiteral("lentCount"), categoryQuery.value(QStringLiteral("lent_count")).toInt());
        categoryInventory.append(item);
    }

    QSqlQuery bookRankingQuery(database);
    bookRankingQuery.prepare(QStringLiteral(
        "SELECT b.id, b.title, b.author, COALESCE(c.name,'未分类') AS category_name, "
        "b.borrow_count, b.total_count, b.available_count "
        "FROM books b LEFT JOIN categories c ON c.id=b.category_id "
        "WHERE b.is_deleted=0 "
        "ORDER BY b.borrow_count DESC, b.updated_at DESC, b.id DESC LIMIT 8"));
    if (!bookRankingQuery.exec()) {
        fail(QStringLiteral("图书借阅排行读取失败：%1").arg(bookRankingQuery.lastError().text()));
        return;
    }

    int bookRank = 1;
    while (bookRankingQuery.next()) {
        QVariantMap item;
        item.insert(QStringLiteral("rank"), bookRank++);
        item.insert(QStringLiteral("bookId"), bookRankingQuery.value(QStringLiteral("id")).toInt());
        item.insert(QStringLiteral("title"), bookRankingQuery.value(QStringLiteral("title")).toString());
        item.insert(QStringLiteral("author"), bookRankingQuery.value(QStringLiteral("author")).toString());
        item.insert(QStringLiteral("category"), bookRankingQuery.value(QStringLiteral("category_name")).toString());
        item.insert(QStringLiteral("borrowCount"), bookRankingQuery.value(QStringLiteral("borrow_count")).toInt());
        item.insert(QStringLiteral("totalCount"), bookRankingQuery.value(QStringLiteral("total_count")).toInt());
        item.insert(QStringLiteral("availableCount"), bookRankingQuery.value(QStringLiteral("available_count")).toInt());
        bookRanking.append(item);
    }

    QSqlQuery userRankingQuery(database);
    userRankingQuery.prepare(QStringLiteral(
        "SELECT u.id, u.name, u.account, u.class_name, "
        "COALESCE(SUM(CASE WHEN br.status IN ('borrowed','return_pending','renew_pending','returned') THEN 1 ELSE 0 END),0) AS borrow_count, "
        "COALESCE(SUM(CASE WHEN br.status='returned' THEN 1 ELSE 0 END),0) AS returned_count, "
        "COALESCE(SUM(CASE WHEN br.status IN ('borrowed','return_pending','renew_pending') AND br.due_time<NOW() THEN 1 ELSE 0 END),0) AS overdue_count "
        "FROM users u "
        "LEFT JOIN borrow_records br ON br.user_id=u.id "
        "WHERE u.role='reader' "
        "GROUP BY u.id, u.name, u.account, u.class_name "
        "ORDER BY borrow_count DESC, returned_count DESC, u.created_at ASC LIMIT 8"));
    if (!userRankingQuery.exec()) {
        fail(QStringLiteral("用户借阅排行读取失败：%1").arg(userRankingQuery.lastError().text()));
        return;
    }

    int userRank = 1;
    while (userRankingQuery.next()) {
        QVariantMap item;
        item.insert(QStringLiteral("rank"), userRank++);
        item.insert(QStringLiteral("userId"), userRankingQuery.value(QStringLiteral("id")).toInt());
        item.insert(QStringLiteral("name"), userRankingQuery.value(QStringLiteral("name")).toString());
        item.insert(QStringLiteral("account"), userRankingQuery.value(QStringLiteral("account")).toString());
        item.insert(QStringLiteral("className"), userRankingQuery.value(QStringLiteral("class_name")).toString());
        item.insert(QStringLiteral("borrowCount"), userRankingQuery.value(QStringLiteral("borrow_count")).toInt());
        item.insert(QStringLiteral("returnedCount"), userRankingQuery.value(QStringLiteral("returned_count")).toInt());
        item.insert(QStringLiteral("overdueCount"), userRankingQuery.value(QStringLiteral("overdue_count")).toInt());
        userRanking.append(item);
    }

    QSqlQuery statusQuery(database);
    statusQuery.prepare(QStringLiteral(
        "SELECT "
        "COALESCE(SUM(CASE WHEN status='pending' THEN 1 ELSE 0 END),0) AS pending_count, "
        "COALESCE(SUM(CASE WHEN status IN ('borrowed','return_pending','renew_pending') "
        "AND (due_time IS NULL OR due_time>=NOW()) THEN 1 ELSE 0 END),0) AS normal_count, "
        "COALESCE(SUM(CASE WHEN status IN ('borrowed','return_pending','renew_pending') "
        "AND due_time<NOW() THEN 1 ELSE 0 END),0) AS overdue_count, "
        "COALESCE(SUM(CASE WHEN status='returned' THEN 1 ELSE 0 END),0) AS returned_count, "
        "COALESCE(SUM(CASE WHEN status='rejected' THEN 1 ELSE 0 END),0) AS rejected_count "
        "FROM borrow_records"));
    if (!statusQuery.exec() || !statusQuery.next()) {
        fail(QStringLiteral("借阅状态分布读取失败：%1").arg(statusQuery.lastError().text()));
        return;
    }

    borrowStatusDistribution.append(statusItem(QStringLiteral("待审核"),
                                                statusQuery.value(QStringLiteral("pending_count")).toInt(),
                                                QStringLiteral("pending")));
    borrowStatusDistribution.append(statusItem(QStringLiteral("正常借阅"),
                                                statusQuery.value(QStringLiteral("normal_count")).toInt(),
                                                QStringLiteral("normal")));
    borrowStatusDistribution.append(statusItem(QStringLiteral("当前逾期"),
                                                statusQuery.value(QStringLiteral("overdue_count")).toInt(),
                                                QStringLiteral("overdue")));
    borrowStatusDistribution.append(statusItem(QStringLiteral("已归还"),
                                                statusQuery.value(QStringLiteral("returned_count")).toInt(),
                                                QStringLiteral("returned")));
    borrowStatusDistribution.append(statusItem(QStringLiteral("已拒绝"),
                                                statusQuery.value(QStringLiteral("rejected_count")).toInt(),
                                                QStringLiteral("rejected")));

    QMap<QDate, int> borrowCountByDate;
    QMap<QDate, int> postCountByDate;
    QMap<QDate, int> commentCountByDate;
    QMap<QDate, int> likeCountByDate;
    for (int index = 0; index < selectedDays; ++index) {
        const QDate date = startDate.addDays(index);
        borrowCountByDate.insert(date, 0);
        postCountByDate.insert(date, 0);
        commentCountByDate.insert(date, 0);
        likeCountByDate.insert(date, 0);
    }

    QSqlQuery borrowTrendQuery(database);
    borrowTrendQuery.prepare(QStringLiteral(
        "SELECT DATE(borrow_time) AS stat_date, COUNT(*) AS total "
        "FROM borrow_records "
        "WHERE borrow_time IS NOT NULL AND borrow_time>=:start_time "
        "GROUP BY DATE(borrow_time) ORDER BY stat_date ASC"));
    borrowTrendQuery.bindValue(QStringLiteral(":start_time"), startDateTime);
    if (!borrowTrendQuery.exec()) {
        fail(QStringLiteral("借阅趋势读取失败：%1").arg(borrowTrendQuery.lastError().text()));
        return;
    }
    while (borrowTrendQuery.next()) {
        const QDate date = borrowTrendQuery.value(QStringLiteral("stat_date")).toDate();
        if (borrowCountByDate.contains(date)) {
            borrowCountByDate[date] = borrowTrendQuery.value(QStringLiteral("total")).toInt();
        }
    }

    QSqlQuery postTrendQuery(database);
    postTrendQuery.prepare(QStringLiteral(
        "SELECT DATE(created_at) AS stat_date, COUNT(*) AS total "
        "FROM community_posts "
        "WHERE status='published' AND created_at>=:start_time "
        "GROUP BY DATE(created_at) ORDER BY stat_date ASC"));
    postTrendQuery.bindValue(QStringLiteral(":start_time"), startDateTime);
    if (!postTrendQuery.exec()) {
        fail(QStringLiteral("社区动态趋势读取失败：%1").arg(postTrendQuery.lastError().text()));
        return;
    }
    while (postTrendQuery.next()) {
        const QDate date = postTrendQuery.value(QStringLiteral("stat_date")).toDate();
        if (postCountByDate.contains(date)) {
            postCountByDate[date] = postTrendQuery.value(QStringLiteral("total")).toInt();
        }
    }

    QSqlQuery commentTrendQuery(database);
    commentTrendQuery.prepare(QStringLiteral(
        "SELECT DATE(cc.created_at) AS stat_date, COUNT(*) AS total "
        "FROM community_comments cc "
        "JOIN community_posts cp ON cp.id=cc.post_id AND cp.status='published' "
        "WHERE cc.status='published' AND cc.created_at>=:start_time "
        "GROUP BY DATE(cc.created_at) ORDER BY stat_date ASC"));
    commentTrendQuery.bindValue(QStringLiteral(":start_time"), startDateTime);
    if (!commentTrendQuery.exec()) {
        fail(QStringLiteral("社区评论趋势读取失败：%1").arg(commentTrendQuery.lastError().text()));
        return;
    }
    while (commentTrendQuery.next()) {
        const QDate date = commentTrendQuery.value(QStringLiteral("stat_date")).toDate();
        if (commentCountByDate.contains(date)) {
            commentCountByDate[date] = commentTrendQuery.value(QStringLiteral("total")).toInt();
        }
    }

    QSqlQuery likeTrendQuery(database);
    likeTrendQuery.prepare(QStringLiteral(
        "SELECT DATE(pl.created_at) AS stat_date, COUNT(*) AS total "
        "FROM post_likes pl "
        "JOIN community_posts cp ON cp.id=pl.post_id AND cp.status='published' "
        "WHERE pl.created_at>=:start_time "
        "GROUP BY DATE(pl.created_at) ORDER BY stat_date ASC"));
    likeTrendQuery.bindValue(QStringLiteral(":start_time"), startDateTime);
    if (!likeTrendQuery.exec()) {
        fail(QStringLiteral("社区点赞趋势读取失败：%1").arg(likeTrendQuery.lastError().text()));
        return;
    }
    while (likeTrendQuery.next()) {
        const QDate date = likeTrendQuery.value(QStringLiteral("stat_date")).toDate();
        if (likeCountByDate.contains(date)) {
            likeCountByDate[date] = likeTrendQuery.value(QStringLiteral("total")).toInt();
        }
    }

    for (int index = 0; index < selectedDays; ++index) {
        const QDate date = startDate.addDays(index);
        QVariantMap borrowItem;
        borrowItem.insert(QStringLiteral("date"), date.toString(QStringLiteral("yyyy-MM-dd")));
        borrowItem.insert(QStringLiteral("label"), date.toString(QStringLiteral("MM-dd")));
        borrowItem.insert(QStringLiteral("count"), borrowCountByDate.value(date));
        borrowTrend.append(borrowItem);

        QVariantMap communityItem;
        communityItem.insert(QStringLiteral("date"), date.toString(QStringLiteral("yyyy-MM-dd")));
        communityItem.insert(QStringLiteral("label"), date.toString(QStringLiteral("MM-dd")));
        communityItem.insert(QStringLiteral("posts"), postCountByDate.value(date));
        communityItem.insert(QStringLiteral("comments"), commentCountByDate.value(date));
        communityItem.insert(QStringLiteral("likes"), likeCountByDate.value(date));
        communityItem.insert(QStringLiteral("total"), postCountByDate.value(date)
                                                         + commentCountByDate.value(date)
                                                         + likeCountByDate.value(date));
        communityTrend.append(communityItem);
    }

    m_selectedDays = selectedDays;
    m_summary = summary;
    m_categoryInventory = categoryInventory;
    m_bookRanking = bookRanking;
    m_userRanking = userRanking;
    m_borrowStatusDistribution = borrowStatusDistribution;
    m_borrowTrend = borrowTrend;
    m_communityTrend = communityTrend;
    m_lastUpdatedText = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));

    setBusy(false);
    emit statisticsChanged();
}

bool DataStatisticsService::prepareDatabase(QSqlDatabase &database)
{
    const SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn()) {
        fail(QStringLiteral("登录会话已经失效，请重新登录。"));
        return false;
    }
    if (!session->admin()) {
        fail(QStringLiteral("当前账号没有数据统计权限。"));
        return false;
    }

    DatabaseManager *manager = DatabaseManager::instance();
    if (!manager || !manager->connectToDatabase()) {
        fail(manager
                 ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                 : QStringLiteral("数据库服务尚未初始化。"));
        return false;
    }

    database = manager->database();
    if (!database.isValid() || !database.isOpen()) {
        fail(QStringLiteral("数据库连接无效，请检查 MySQL 配置后重试。"));
        return false;
    }
    return true;
}

void DataStatisticsService::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void DataStatisticsService::setLastError(const QString &message)
{
    if (m_lastError == message) {
        return;
    }
    m_lastError = message;
    emit lastErrorChanged();
}

void DataStatisticsService::fail(const QString &message)
{
    setLastError(message);
    setBusy(false);
    emit loadFailed(message);
}
