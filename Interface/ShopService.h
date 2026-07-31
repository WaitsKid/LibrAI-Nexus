#pragma once

#include <QObject>
#include <QVariantList>
#include <qqmlintegration.h>

class ShopService : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(ShopService)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(QVariantList cartItems READ cartItems NOTIFY cartChanged)
    Q_PROPERTY(QVariantList orders READ orders NOTIFY ordersChanged)
    Q_PROPERTY(int cartCount READ cartCount NOTIFY cartChanged)
    Q_PROPERTY(double cartOriginalTotal READ cartOriginalTotal NOTIFY cartChanged)
    Q_PROPERTY(double cartPayTotal READ cartPayTotal NOTIFY cartChanged)
    Q_PROPERTY(QString memberLevel READ memberLevel NOTIFY memberChanged)
    Q_PROPERTY(QString memberLabel READ memberLabel NOTIFY memberChanged)
    Q_PROPERTY(double discountRate READ discountRate NOTIFY memberChanged)
    Q_PROPERTY(int pendingOrderCount READ pendingOrderCount NOTIFY ordersChanged)

public:
    explicit ShopService(QObject *parent = nullptr);

    bool busy() const;
    QString lastError() const;
    QVariantList cartItems() const;
    QVariantList orders() const;
    int cartCount() const;
    double cartOriginalTotal() const;
    double cartPayTotal() const;
    QString memberLevel() const;
    QString memberLabel() const;
    double discountRate() const;
    int pendingOrderCount() const;

    Q_INVOKABLE void refreshAll();
    Q_INVOKABLE void refreshCart();
    Q_INVOKABLE void refreshOrders();
    Q_INVOKABLE void addToCart(int bookId);
    Q_INVOKABLE void updateQuantity(int cartId, int quantity);
    Q_INVOKABLE void removeCartItem(int cartId);
    Q_INVOKABLE void clearCart();
    Q_INVOKABLE void createOrder();
    Q_INVOKABLE void payOrder(int orderId);
    Q_INVOKABLE void cancelOrder(int orderId);
    Q_INVOKABLE void confirmOrder(int orderId);

signals:
    void busyChanged();
    void lastErrorChanged();
    void cartChanged();
    void ordersChanged();
    void memberChanged();
    void actionSucceeded(const QString &message);
    void actionFailed(const QString &message);
    void orderCreated(int orderId, const QString &orderNo);

private:
    bool ensureReaderSession();
    bool ensureDatabase();
    bool loadMember();
    bool loadCart();
    bool loadOrders();
    void setBusy(bool busy);
    void setLastError(const QString &message);
    void fail(const QString &message);
    void succeed(const QString &message);
    static QString normalizeCoverPath(const QString &path);

    bool m_busy = false;
    QString m_lastError;
    QVariantList m_cartItems;
    QVariantList m_orders;
    QString m_memberLevel = QStringLiteral("normal");
    double m_discountRate = 1.0;
    double m_cartOriginalTotal = 0.0;
    double m_cartPayTotal = 0.0;
};
