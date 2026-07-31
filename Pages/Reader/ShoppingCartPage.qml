import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    signal feedback(string message, string kind)
    signal navigateTo(string pageKey)

    Component.onCompleted: ShopService.refreshCart()

    Connections {
        target: ShopService

        function onActionSucceeded(message) {
            root.feedback(message, "success")
        }

        function onActionFailed(message) {
            root.feedback(message, "danger")
        }

        function onOrderCreated(orderId, orderNo) {
            root.navigateTo("orders")
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 26
        anchors.rightMargin: 26
        anchors.topMargin: 22
        anchors.bottomMargin: 22
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            Layout.minimumHeight: 88
            Layout.preferredHeight: 88
            Layout.maximumHeight: 88
            spacing: 12

            Repeater {
                model: [
                    {
                        "title": "购物车商品",
                        "value": ShopService.cartCount + " 件",
                        "tone": "#4E8A62",
                        "bg": "#E5F1E7"
                    },
                    {
                        "title": "会员身份",
                        "value": ShopService.memberLabel,
                        "tone": "#B87935",
                        "bg": "#FAEEDC"
                    },
                    {
                        "title": "当前折扣",
                        "value": Math.round(ShopService.discountRate * 10) + " 折",
                        "tone": "#6689A6",
                        "bg": "#E4EDF3"
                    }
                ]

                Rectangle {
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 16
                    color: "#EFFFFDF7"
                    border.width: 1
                    border.color: "#D8D2C3"

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 12

                        Rectangle {
                            Layout.preferredWidth: 70
                            Layout.preferredHeight: 48
                            radius: 14
                            color: modelData.bg

                            Text {
                                anchors.centerIn: parent
                                text: modelData.value
                                color: modelData.tone
                                font.pixelSize: 16
                                font.weight: Font.Bold
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Text {
                                text: modelData.title
                                color: "#384238"
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                            }
                            Text {
                                text: modelData.title === "会员身份"
                                      ? "VIP 用户结算自动享受九折"
                                      : "数据已保存到 MySQL"
                                color: "#8A9386"
                                font.pixelSize: 11
                            }
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.minimumHeight: 62
            Layout.preferredHeight: 62
            Layout.maximumHeight: 62
            radius: 15
            color: "#EEF5F0E8"
            border.width: 1
            border.color: "#D8D2C3"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                spacing: 10

                Image {
                    Layout.preferredWidth: 28
                    Layout.preferredHeight: 28
                    source: "qrc:/Resource/Icons/icon_cart.svg"
                    fillMode: Image.PreserveAspectFit
                }

                Text {
                    Layout.fillWidth: true
                    text: "购买功能为作品集演示流程：创建订单后可进行模拟支付与确认完成。"
                    color: "#52605A"
                    font.pixelSize: 12
                    wrapMode: Text.Wrap
                }

                AppButton {
                    text: "清空"
                    iconSource: "qrc:/Resource/Icons/icon_delete.svg"
                    enabled: ShopService.cartCount > 0 && !ShopService.busy
                    backgroundColor: "#FFF4ECE8"
                    pressedColor: "#F2D8D1"
                    textColor: "#A34F45"
                    borderColor: "#D8A49C"
                    borderWidth: 1
                    onClicked: ShopService.clearCart()
                }

                AppButton {
                    text: "刷新"
                    iconSource: "qrc:/Resource/Icons/icon_refresh.svg"
                    enabled: !ShopService.busy
                    backgroundColor: "#FFF8F4EA"
                    pressedColor: "#E3ECD9"
                    textColor: "#526947"
                    borderColor: "#A6B89A"
                    borderWidth: 1
                    onClicked: ShopService.refreshCart()
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 180
            radius: 16
            color: "#DFFFFDF7"
            border.width: 1
            border.color: "#D8D2C3"
            clip: true

            ListView {
                id: cartList
                anchors.fill: parent
                anchors.margins: 10
                model: ShopService.cartItems
                spacing: 10
                clip: true
                boundsBehavior: Flickable.StopAtBounds

                delegate: Item {
                    required property var modelData
                    width: cartList.width
                    height: 122

                    CartItemCard {
                        anchors.fill: parent
                        cartId: modelData.cartId || 0
                        bookId: modelData.bookId || 0
                        title: modelData.title || ""
                        author: modelData.author || ""
                        coverPath: modelData.coverPath || ""
                        price: Number(modelData.price || 0)
                        quantity: modelData.quantity || 1
                        lineTotal: Number(modelData.lineTotal || 0)
                        saleEnabled: modelData.saleEnabled !== false

                        onQuantityChangedRequested: function(cartId, quantity) {
                            ShopService.updateQuantity(cartId, quantity)
                        }
                        onRemoveRequested: function(cartId) {
                            ShopService.removeCartItem(cartId)
                        }
                    }
                }

                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
            }

            Column {
                anchors.centerIn: parent
                width: Math.min(420, parent.width - 40)
                spacing: 12
                visible: !ShopService.busy && ShopService.cartItems.length === 0

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 170
                    height: 128
                    source: "qrc:/Resource/EmptyStates/empty_books.png"
                    fillMode: Image.PreserveAspectFit
                    opacity: 0.9
                }

                Text {
                    width: parent.width
                    text: "购物车还是空的"
                    color: "#526052"
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                }

                Text {
                    width: parent.width
                    text: "在图书详情中点击“加入购物车”，即可体验订单流程。"
                    color: "#8A9386"
                    font.pixelSize: 12
                    wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignHCenter
                }
            }

            Rectangle {
                anchors.fill: parent
                visible: ShopService.busy
                color: "#B8FFFDF7"
                BusyIndicator {
                    anchors.centerIn: parent
                    running: ShopService.busy
                    width: 46
                    height: 46
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.minimumHeight: 82
            Layout.preferredHeight: 82
            Layout.maximumHeight: 82
            radius: 16
            color: "#EFFFFDF7"
            border.width: 1
            border.color: "#D8D2C3"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 18
                anchors.rightMargin: 18
                spacing: 16

                ColumnLayout {
                    spacing: 3
                    Text {
                        text: "商品原价 ¥" + ShopService.cartOriginalTotal.toFixed(2)
                        color: "#7B8579"
                        font.pixelSize: 12
                    }
                    Text {
                        visible: ShopService.discountRate < 0.999
                        text: "会员优惠 ¥"
                              + (ShopService.cartOriginalTotal - ShopService.cartPayTotal).toFixed(2)
                        color: "#4E8A62"
                        font.pixelSize: 12
                    }
                }

                Item { Layout.fillWidth: true }

                Text {
                    text: "应付 ¥" + ShopService.cartPayTotal.toFixed(2)
                    color: "#A66038"
                    font.pixelSize: 22
                    font.weight: Font.Bold
                }

                AppButton {
                    Layout.preferredWidth: 148
                    text: "创建订单"
                    iconSource: "qrc:/Resource/Icons/icon_orders.svg"
                    enabled: ShopService.cartCount > 0 && !ShopService.busy
                    loading: ShopService.busy
                    backgroundColor: "#718A63"
                    pressedColor: "#526947"
                    textColor: "#FFFFFF"
                    borderColor: "#526947"
                    borderWidth: 1
                    onClicked: ShopService.createOrder()
                }
            }
        }
    }
}
