#include "ShopService.h"

#include "DatabaseManager.h"
#include "SessionManager.h"

#include <QDateTime>
#include <QRandomGenerator>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariantMap>
#include <QtGlobal>

namespace {
QString orderStatusText(const QString &status)
{
    if (status == QStringLiteral("pending")) return QStringLiteral("待支付");
    if (status == QStringLiteral("paid")) return QStringLiteral("已支付");
    if (status == QStringLiteral("completed")) return QStringLiteral("已完成");
    if (status == QStringLiteral("cancelled")) return QStringLiteral("已取消");
    return QStringLiteral("未知状态");
}

QString orderStatusTone(const QString &status)
{
    if (status == QStringLiteral("pending")) return QStringLiteral("warning");
    if (status == QStringLiteral("paid")) return QStringLiteral("info");
    if (status == QStringLiteral("completed")) return QStringLiteral("success");
    return QStringLiteral("danger");
}
}

ShopService::ShopService(QObject *parent)
    : QObject(parent)
{
}

bool ShopService::busy() const { return m_busy; }
QString ShopService::lastError() const { return m_lastError; }
QVariantList ShopService::cartItems() const { return m_cartItems; }
QVariantList ShopService::orders() const { return m_orders; }
int ShopService::cartCount() const
{
    int total = 0;
    for (const QVariant &itemValue : m_cartItems) {
        total += itemValue.toMap().value(QStringLiteral("quantity")).toInt();
    }
    return total;
}
double ShopService::cartOriginalTotal() const { return m_cartOriginalTotal; }
double ShopService::cartPayTotal() const { return m_cartPayTotal; }
QString ShopService::memberLevel() const { return m_memberLevel; }
QString ShopService::memberLabel() const
{
    return m_memberLevel == QStringLiteral("vip") ? QStringLiteral("VIP 会员") : QStringLiteral("普通读者");
}
double ShopService::discountRate() const { return m_discountRate; }
int ShopService::pendingOrderCount() const
{
    int count = 0;
    for (const QVariant &orderValue : m_orders) {
        if (orderValue.toMap().value(QStringLiteral("status")).toString() == QStringLiteral("pending")) {
            ++count;
        }
    }
    return count;
}

void ShopService::refreshAll()
{
    if (m_busy) return;
    if (!ensureReaderSession()) return;

    setBusy(true);
    setLastError(QString());
    if (!ensureDatabase()) return;
    if (!loadMember() || !loadCart() || !loadOrders()) {
        fail(m_lastError.isEmpty() ? QStringLiteral("商城数据加载失败。") : m_lastError);
        return;
    }
    setBusy(false);
}

void ShopService::refreshCart()
{
    if (m_busy) return;
    if (!ensureReaderSession()) return;

    setBusy(true);
    setLastError(QString());
    if (!ensureDatabase()) return;
    if (!loadMember() || !loadCart()) {
        fail(m_lastError.isEmpty() ? QStringLiteral("购物车加载失败。") : m_lastError);
        return;
    }
    setBusy(false);
}

void ShopService::refreshOrders()
{
    if (m_busy) return;
    if (!ensureReaderSession()) return;

    setBusy(true);
    setLastError(QString());
    if (!ensureDatabase()) return;
    if (!loadMember() || !loadOrders()) {
        fail(m_lastError.isEmpty() ? QStringLiteral("订单加载失败。") : m_lastError);
        return;
    }
    setBusy(false);
}

void ShopService::addToCart(int bookId)
{
    if (m_busy || bookId <= 0) return;
    if (!ensureReaderSession()) return;

    setBusy(true);
    setLastError(QString());
    if (!ensureDatabase()) return;

    DatabaseManager *manager = DatabaseManager::instance();
    SessionManager *session = SessionManager::instance();
    QSqlQuery verify(manager->database());
    verify.prepare(QStringLiteral(
        "SELECT title, sale_enabled FROM books "
        "WHERE id = :book_id AND status = 'available' AND is_deleted = 0"));
    verify.bindValue(QStringLiteral(":book_id"), bookId);
    if (!verify.exec() || !verify.next()) {
        fail(QStringLiteral("图书不存在或当前不可购买。"));
        return;
    }
    if (!verify.value(QStringLiteral("sale_enabled")).toBool()) {
        fail(QStringLiteral("该图书暂未开放购买。"));
        return;
    }
    const QString title = verify.value(QStringLiteral("title")).toString();

    QSqlQuery query(manager->database());
    query.prepare(QStringLiteral(
        "INSERT INTO shopping_cart (user_id, book_id, quantity) "
        "VALUES (:user_id, :book_id, 1) "
        "ON DUPLICATE KEY UPDATE quantity = LEAST(quantity + 1, 99), updated_at = NOW()"));
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    query.bindValue(QStringLiteral(":book_id"), bookId);
    if (!query.exec()) {
        fail(QStringLiteral("加入购物车失败：%1").arg(query.lastError().text()));
        return;
    }

    if (!loadMember() || !loadCart()) {
        fail(m_lastError);
        return;
    }
    setBusy(false);
    succeed(QStringLiteral("《%1》已加入购物车。").arg(title));
}

void ShopService::updateQuantity(int cartId, int quantity)
{
    if (m_busy || cartId <= 0) return;
    if (!ensureReaderSession()) return;
    if (quantity <= 0) {
        removeCartItem(cartId);
        return;
    }

    setBusy(true);
    setLastError(QString());
    if (!ensureDatabase()) return;

    SessionManager *session = SessionManager::instance();
    DatabaseManager *manager = DatabaseManager::instance();
    QSqlQuery query(manager->database());
    query.prepare(QStringLiteral(
        "UPDATE shopping_cart SET quantity = :quantity "
        "WHERE id = :cart_id AND user_id = :user_id"));
    query.bindValue(QStringLiteral(":quantity"), qBound(1, quantity, 99));
    query.bindValue(QStringLiteral(":cart_id"), cartId);
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!query.exec()) {
        fail(QStringLiteral("数量更新失败：%1").arg(query.lastError().text()));
        return;
    }
    if (!loadCart()) {
        fail(m_lastError);
        return;
    }
    setBusy(false);
}

void ShopService::removeCartItem(int cartId)
{
    if (m_busy || cartId <= 0) return;
    if (!ensureReaderSession()) return;

    setBusy(true);
    setLastError(QString());
    if (!ensureDatabase()) return;

    SessionManager *session = SessionManager::instance();
    DatabaseManager *manager = DatabaseManager::instance();
    QSqlQuery query(manager->database());
    query.prepare(QStringLiteral(
        "DELETE FROM shopping_cart WHERE id = :cart_id AND user_id = :user_id"));
    query.bindValue(QStringLiteral(":cart_id"), cartId);
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!query.exec()) {
        fail(QStringLiteral("移除失败：%1").arg(query.lastError().text()));
        return;
    }
    if (!loadCart()) {
        fail(m_lastError);
        return;
    }
    setBusy(false);
    succeed(QStringLiteral("已从购物车移除。"));
}

void ShopService::clearCart()
{
    if (m_busy) return;
    if (!ensureReaderSession()) return;

    setBusy(true);
    setLastError(QString());
    if (!ensureDatabase()) return;

    SessionManager *session = SessionManager::instance();
    DatabaseManager *manager = DatabaseManager::instance();
    QSqlQuery query(manager->database());
    query.prepare(QStringLiteral("DELETE FROM shopping_cart WHERE user_id = :user_id"));
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!query.exec()) {
        fail(QStringLiteral("购物车清空失败：%1").arg(query.lastError().text()));
        return;
    }
    if (!loadCart()) {
        fail(m_lastError);
        return;
    }
    setBusy(false);
    succeed(QStringLiteral("购物车已清空。"));
}

void ShopService::createOrder()
{
    if (m_busy) return;
    if (!ensureReaderSession()) return;

    setBusy(true);
    setLastError(QString());
    if (!ensureDatabase()) return;
    if (!loadMember()) {
        fail(m_lastError.isEmpty() ? QStringLiteral("会员信息读取失败。") : m_lastError);
        return;
    }

    SessionManager *session = SessionManager::instance();
    DatabaseManager *manager = DatabaseManager::instance();
    QSqlDatabase database = manager->database();

    QSqlQuery cartQuery(database);
    cartQuery.prepare(QStringLiteral(
        "SELECT c.book_id, c.quantity, b.title, b.author, b.cover_path, b.sale_price "
        "FROM shopping_cart c JOIN books b ON b.id = c.book_id "
        "WHERE c.user_id = :user_id AND b.sale_enabled = 1 "
        "AND b.status = 'available' AND b.is_deleted = 0 ORDER BY c.id"));
    cartQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!cartQuery.exec()) {
        fail(QStringLiteral("结算信息读取失败：%1").arg(cartQuery.lastError().text()));
        return;
    }

    QVariantList items;
    double originalAmount = 0.0;
    while (cartQuery.next()) {
        const int quantity = cartQuery.value(QStringLiteral("quantity")).toInt();
        const double unitPrice = cartQuery.value(QStringLiteral("sale_price")).toDouble();
        const double subtotal = unitPrice * quantity;
        originalAmount += subtotal;
        items.append(QVariantMap{
            {QStringLiteral("bookId"), cartQuery.value(QStringLiteral("book_id")).toInt()},
            {QStringLiteral("title"), cartQuery.value(QStringLiteral("title")).toString()},
            {QStringLiteral("author"), cartQuery.value(QStringLiteral("author")).toString()},
            {QStringLiteral("coverPath"), cartQuery.value(QStringLiteral("cover_path")).toString()},
            {QStringLiteral("unitPrice"), unitPrice},
            {QStringLiteral("quantity"), quantity},
            {QStringLiteral("subtotal"), subtotal}
        });
    }
    if (items.isEmpty()) {
        fail(QStringLiteral("购物车为空，无法创建订单。"));
        return;
    }

    const double payAmount = qRound64(originalAmount * m_discountRate * 100.0) / 100.0;
    const double discountAmount = qRound64((originalAmount - payAmount) * 100.0) / 100.0;
    const QString orderNo = QStringLiteral("LA%1%2%3")
                                .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMddhhmmss")))
                                .arg(session->userId(), 4, 10, QLatin1Char('0'))
                                .arg(QRandomGenerator::global()->bounded(1000), 3, 10, QLatin1Char('0'));

    if (!database.transaction()) {
        fail(QStringLiteral("订单事务启动失败：%1").arg(database.lastError().text()));
        return;
    }

    QSqlQuery orderQuery(database);
    orderQuery.prepare(QStringLiteral(
        "INSERT INTO book_orders (order_no, user_id, original_amount, discount_amount, pay_amount, status) "
        "VALUES (:order_no, :user_id, :original_amount, :discount_amount, :pay_amount, 'pending')"));
    orderQuery.bindValue(QStringLiteral(":order_no"), orderNo);
    orderQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    orderQuery.bindValue(QStringLiteral(":original_amount"), originalAmount);
    orderQuery.bindValue(QStringLiteral(":discount_amount"), discountAmount);
    orderQuery.bindValue(QStringLiteral(":pay_amount"), payAmount);
    if (!orderQuery.exec()) {
        database.rollback();
        fail(QStringLiteral("订单创建失败：%1").arg(orderQuery.lastError().text()));
        return;
    }
    const int orderId = orderQuery.lastInsertId().toInt();

    for (const QVariant &itemValue : items) {
        const QVariantMap item = itemValue.toMap();
        QSqlQuery itemQuery(database);
        itemQuery.prepare(QStringLiteral(
            "INSERT INTO book_order_items "
            "(order_id, book_id, title_snapshot, author_snapshot, cover_snapshot, unit_price, quantity, subtotal) "
            "VALUES (:order_id, :book_id, :title, :author, :cover, :unit_price, :quantity, :subtotal)"));
        itemQuery.bindValue(QStringLiteral(":order_id"), orderId);
        itemQuery.bindValue(QStringLiteral(":book_id"), item.value(QStringLiteral("bookId")));
        itemQuery.bindValue(QStringLiteral(":title"), item.value(QStringLiteral("title")));
        itemQuery.bindValue(QStringLiteral(":author"), item.value(QStringLiteral("author")));
        itemQuery.bindValue(QStringLiteral(":cover"), item.value(QStringLiteral("coverPath")));
        itemQuery.bindValue(QStringLiteral(":unit_price"), item.value(QStringLiteral("unitPrice")));
        itemQuery.bindValue(QStringLiteral(":quantity"), item.value(QStringLiteral("quantity")));
        itemQuery.bindValue(QStringLiteral(":subtotal"), item.value(QStringLiteral("subtotal")));
        if (!itemQuery.exec()) {
            database.rollback();
            fail(QStringLiteral("订单明细保存失败：%1").arg(itemQuery.lastError().text()));
            return;
        }
    }

    QSqlQuery clearQuery(database);
    clearQuery.prepare(QStringLiteral("DELETE FROM shopping_cart WHERE user_id = :user_id"));
    clearQuery.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!clearQuery.exec()) {
        database.rollback();
        fail(QStringLiteral("购物车结算失败：%1").arg(clearQuery.lastError().text()));
        return;
    }

    if (!database.commit()) {
        database.rollback();
        fail(QStringLiteral("订单提交失败：%1").arg(database.lastError().text()));
        return;
    }

    if (!loadCart() || !loadOrders()) {
        fail(m_lastError.isEmpty() ? QStringLiteral("订单刷新失败。") : m_lastError);
        return;
    }
    succeed(QStringLiteral("订单已创建，请前往我的订单完成模拟支付。"));
    emit orderCreated(orderId, orderNo);
}

void ShopService::payOrder(int orderId)
{
    if (m_busy || orderId <= 0) return;
    if (!ensureReaderSession()) return;
    setBusy(true);
    setLastError(QString());
    if (!ensureDatabase()) return;

    SessionManager *session = SessionManager::instance();
    DatabaseManager *manager = DatabaseManager::instance();
    QSqlQuery query(manager->database());
    query.prepare(QStringLiteral(
        "UPDATE book_orders SET status = 'paid', pay_time = NOW() "
        "WHERE id = :order_id AND user_id = :user_id AND status = 'pending'"));
    query.bindValue(QStringLiteral(":order_id"), orderId);
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!query.exec() || query.numRowsAffected() <= 0) {
        fail(query.lastError().isValid()
             ? QStringLiteral("支付失败：%1").arg(query.lastError().text())
             : QStringLiteral("订单状态已变化，无法支付。"));
        return;
    }
    if (!loadOrders()) {
        fail(m_lastError);
        return;
    }
    setBusy(false);
    succeed(QStringLiteral("模拟支付成功。"));
}

void ShopService::cancelOrder(int orderId)
{
    if (m_busy || orderId <= 0) return;
    if (!ensureReaderSession()) return;
    setBusy(true);
    setLastError(QString());
    if (!ensureDatabase()) return;

    SessionManager *session = SessionManager::instance();
    DatabaseManager *manager = DatabaseManager::instance();
    QSqlQuery query(manager->database());
    query.prepare(QStringLiteral(
        "UPDATE book_orders SET status = 'cancelled', cancelled_at = NOW() "
        "WHERE id = :order_id AND user_id = :user_id AND status = 'pending'"));
    query.bindValue(QStringLiteral(":order_id"), orderId);
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!query.exec() || query.numRowsAffected() <= 0) {
        fail(query.lastError().isValid()
             ? QStringLiteral("取消失败：%1").arg(query.lastError().text())
             : QStringLiteral("只有待支付订单可以取消。"));
        return;
    }
    if (!loadOrders()) {
        fail(m_lastError);
        return;
    }
    setBusy(false);
    succeed(QStringLiteral("订单已取消。"));
}

void ShopService::confirmOrder(int orderId)
{
    if (m_busy || orderId <= 0) return;
    if (!ensureReaderSession()) return;
    setBusy(true);
    setLastError(QString());
    if (!ensureDatabase()) return;

    SessionManager *session = SessionManager::instance();
    DatabaseManager *manager = DatabaseManager::instance();
    QSqlQuery query(manager->database());
    query.prepare(QStringLiteral(
        "UPDATE book_orders SET status = 'completed', completed_at = NOW() "
        "WHERE id = :order_id AND user_id = :user_id AND status = 'paid'"));
    query.bindValue(QStringLiteral(":order_id"), orderId);
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!query.exec() || query.numRowsAffected() <= 0) {
        fail(query.lastError().isValid()
             ? QStringLiteral("确认失败：%1").arg(query.lastError().text())
             : QStringLiteral("只有已支付订单可以确认完成。"));
        return;
    }
    if (!loadOrders()) {
        fail(m_lastError);
        return;
    }
    setBusy(false);
    succeed(QStringLiteral("订单已完成。"));
}

bool ShopService::ensureReaderSession()
{
    SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn() || session->admin()) {
        fail(QStringLiteral("请使用普通读者账号登录后操作。"));
        return false;
    }
    return true;
}

bool ShopService::ensureDatabase()
{
    DatabaseManager *manager = DatabaseManager::instance();
    if (!manager || !manager->connectToDatabase()) {
        fail(manager ? QStringLiteral("数据库连接失败：%1").arg(manager->lastError())
                     : QStringLiteral("数据库服务尚未初始化。"));
        return false;
    }
    return true;
}

bool ShopService::loadMember()
{
    SessionManager *session = SessionManager::instance();
    DatabaseManager *manager = DatabaseManager::instance();
    QSqlQuery query(manager->database());
    query.prepare(QStringLiteral("SELECT member_level FROM users WHERE id = :user_id"));
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!query.exec() || !query.next()) {
        setLastError(QStringLiteral("会员信息读取失败：%1").arg(query.lastError().text()));
        return false;
    }
    const QString level = query.value(QStringLiteral("member_level")).toString();
    const QString normalized = level == QStringLiteral("vip") ? QStringLiteral("vip") : QStringLiteral("normal");
    const double rate = normalized == QStringLiteral("vip") ? 0.90 : 1.0;
    const bool changed = m_memberLevel != normalized || !qFuzzyCompare(m_discountRate + 1.0, rate + 1.0);
    m_memberLevel = normalized;
    m_discountRate = rate;
    if (changed) emit memberChanged();
    return true;
}

bool ShopService::loadCart()
{
    SessionManager *session = SessionManager::instance();
    DatabaseManager *manager = DatabaseManager::instance();
    QSqlQuery query(manager->database());
    query.prepare(QStringLiteral(
        "SELECT c.id AS cart_id, c.book_id, c.quantity, b.title, b.author, b.cover_path, "
        "b.sale_price, b.sale_enabled, c.updated_at "
        "FROM shopping_cart c JOIN books b ON b.id = c.book_id "
        "WHERE c.user_id = :user_id AND b.is_deleted = 0 "
        "ORDER BY c.updated_at DESC, c.id DESC"));
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!query.exec()) {
        setLastError(QStringLiteral("购物车查询失败：%1").arg(query.lastError().text()));
        return false;
    }

    QVariantList items;
    double original = 0.0;
    while (query.next()) {
        const int quantity = query.value(QStringLiteral("quantity")).toInt();
        const double price = query.value(QStringLiteral("sale_price")).toDouble();
        const double lineTotal = qRound64(price * quantity * 100.0) / 100.0;
        original += lineTotal;
        items.append(QVariantMap{
            {QStringLiteral("cartId"), query.value(QStringLiteral("cart_id")).toInt()},
            {QStringLiteral("bookId"), query.value(QStringLiteral("book_id")).toInt()},
            {QStringLiteral("title"), query.value(QStringLiteral("title")).toString()},
            {QStringLiteral("author"), query.value(QStringLiteral("author")).toString()},
            {QStringLiteral("coverPath"), normalizeCoverPath(query.value(QStringLiteral("cover_path")).toString())},
            {QStringLiteral("price"), price},
            {QStringLiteral("quantity"), quantity},
            {QStringLiteral("lineTotal"), lineTotal},
            {QStringLiteral("saleEnabled"), query.value(QStringLiteral("sale_enabled")).toBool()},
            {QStringLiteral("updatedAt"), query.value(QStringLiteral("updated_at")).toDateTime().toString(QStringLiteral("yyyy-MM-dd hh:mm"))}
        });
    }
    m_cartItems = items;
    m_cartOriginalTotal = qRound64(original * 100.0) / 100.0;
    m_cartPayTotal = qRound64(m_cartOriginalTotal * m_discountRate * 100.0) / 100.0;
    emit cartChanged();
    return true;
}

bool ShopService::loadOrders()
{
    SessionManager *session = SessionManager::instance();
    DatabaseManager *manager = DatabaseManager::instance();
    QSqlQuery query(manager->database());
    query.prepare(QStringLiteral(
        "SELECT id, order_no, original_amount, discount_amount, pay_amount, status, "
        "created_at, pay_time, completed_at, cancelled_at "
        "FROM book_orders WHERE user_id = :user_id ORDER BY id DESC"));
    query.bindValue(QStringLiteral(":user_id"), session->userId());
    if (!query.exec()) {
        setLastError(QStringLiteral("订单查询失败：%1").arg(query.lastError().text()));
        return false;
    }

    QVariantList orders;
    while (query.next()) {
        const int orderId = query.value(QStringLiteral("id")).toInt();
        const QString status = query.value(QStringLiteral("status")).toString();
        QSqlQuery itemQuery(manager->database());
        itemQuery.prepare(QStringLiteral(
            "SELECT title_snapshot, author_snapshot, cover_snapshot, unit_price, quantity, subtotal "
            "FROM book_order_items WHERE order_id = :order_id ORDER BY id"));
        itemQuery.bindValue(QStringLiteral(":order_id"), orderId);
        if (!itemQuery.exec()) {
            setLastError(QStringLiteral("订单明细查询失败：%1").arg(itemQuery.lastError().text()));
            return false;
        }

        QVariantList items;
        QStringList titles;
        int totalQuantity = 0;
        QString firstCover;
        while (itemQuery.next()) {
            const QString title = itemQuery.value(QStringLiteral("title_snapshot")).toString();
            const int quantity = itemQuery.value(QStringLiteral("quantity")).toInt();
            if (firstCover.isEmpty()) firstCover = normalizeCoverPath(itemQuery.value(QStringLiteral("cover_snapshot")).toString());
            titles << QStringLiteral("《%1》×%2").arg(title).arg(quantity);
            totalQuantity += quantity;
            items.append(QVariantMap{
                {QStringLiteral("title"), title},
                {QStringLiteral("author"), itemQuery.value(QStringLiteral("author_snapshot")).toString()},
                {QStringLiteral("coverPath"), normalizeCoverPath(itemQuery.value(QStringLiteral("cover_snapshot")).toString())},
                {QStringLiteral("unitPrice"), itemQuery.value(QStringLiteral("unit_price")).toDouble()},
                {QStringLiteral("quantity"), quantity},
                {QStringLiteral("subtotal"), itemQuery.value(QStringLiteral("subtotal")).toDouble()}
            });
        }

        orders.append(QVariantMap{
            {QStringLiteral("orderId"), orderId},
            {QStringLiteral("orderNo"), query.value(QStringLiteral("order_no")).toString()},
            {QStringLiteral("originalAmount"), query.value(QStringLiteral("original_amount")).toDouble()},
            {QStringLiteral("discountAmount"), query.value(QStringLiteral("discount_amount")).toDouble()},
            {QStringLiteral("payAmount"), query.value(QStringLiteral("pay_amount")).toDouble()},
            {QStringLiteral("status"), status},
            {QStringLiteral("statusText"), orderStatusText(status)},
            {QStringLiteral("statusTone"), orderStatusTone(status)},
            {QStringLiteral("createdAt"), query.value(QStringLiteral("created_at")).toDateTime().toString(QStringLiteral("yyyy-MM-dd hh:mm"))},
            {QStringLiteral("payTime"), query.value(QStringLiteral("pay_time")).toDateTime().toString(QStringLiteral("yyyy-MM-dd hh:mm"))},
            {QStringLiteral("completedAt"), query.value(QStringLiteral("completed_at")).toDateTime().toString(QStringLiteral("yyyy-MM-dd hh:mm"))},
            {QStringLiteral("cancelledAt"), query.value(QStringLiteral("cancelled_at")).toDateTime().toString(QStringLiteral("yyyy-MM-dd hh:mm"))},
            {QStringLiteral("items"), items},
            {QStringLiteral("itemSummary"), titles.join(QStringLiteral("、"))},
            {QStringLiteral("itemCount"), totalQuantity},
            {QStringLiteral("firstCover"), firstCover},
            {QStringLiteral("canPay"), status == QStringLiteral("pending")},
            {QStringLiteral("canCancel"), status == QStringLiteral("pending")},
            {QStringLiteral("canConfirm"), status == QStringLiteral("paid")}
        });
    }
    m_orders = orders;
    emit ordersChanged();
    return true;
}

void ShopService::setBusy(bool busy)
{
    if (m_busy == busy) return;
    m_busy = busy;
    emit busyChanged();
}

void ShopService::setLastError(const QString &message)
{
    if (m_lastError == message) return;
    m_lastError = message;
    emit lastErrorChanged();
}

void ShopService::fail(const QString &message)
{
    setLastError(message);
    setBusy(false);
    emit actionFailed(message);
}

void ShopService::succeed(const QString &message)
{
    setLastError(QString());
    setBusy(false);
    emit actionSucceeded(message);
}

QString ShopService::normalizeCoverPath(const QString &path)
{
    QString normalized = path.trimmed();
    if (normalized.isEmpty()) return QStringLiteral("qrc:/Resource/Images/default_book_cover.png");
    normalized.replace(QStringLiteral("qrc:/Resources/"), QStringLiteral("qrc:/Resource/"));
    return normalized;
}
