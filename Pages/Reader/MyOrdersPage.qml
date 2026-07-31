import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    signal feedback(string message, string kind)

    property string statusFilter: "all"
    property var displayOrders: []

    function rebuildOrders() {
        const source = ShopService.orders || []
        const result = []
        for (let i = 0; i < source.length; ++i) {
            if (root.statusFilter === "all" || source[i].status === root.statusFilter)
                result.push(source[i])
        }
        root.displayOrders = result
    }

    Component.onCompleted: ShopService.refreshOrders()
    onStatusFilterChanged: rebuildOrders()

    Connections {
        target: ShopService

        function onOrdersChanged() {
            root.rebuildOrders()
        }

        function onActionSucceeded(message) {
            root.feedback(message, "success")
        }

        function onActionFailed(message) {
            root.feedback(message, "danger")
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
                    { "title": "全部订单", "value": ShopService.orders.length, "tone": "#526947", "bg": "#E5F1E7" },
                    { "title": "待支付", "value": ShopService.pendingOrderCount, "tone": "#B87935", "bg": "#FAEEDC" },
                    { "title": "会员身份", "value": ShopService.memberLabel, "tone": "#6689A6", "bg": "#E4EDF3" }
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
                                font.pixelSize: 17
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
                                text: modelData.title === "待支付"
                                      ? "可模拟支付或取消"
                                      : "订单状态持久化保存"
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
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                spacing: 8

                Repeater {
                    model: [
                        { "label": "全部", "value": "all" },
                        { "label": "待支付", "value": "pending" },
                        { "label": "已支付", "value": "paid" },
                        { "label": "已完成", "value": "completed" },
                        { "label": "已取消", "value": "cancelled" }
                    ]

                    AppButton {
                        required property var modelData
                        text: modelData.label
                        backgroundColor: root.statusFilter === modelData.value ? "#718A63" : "#FFF8F4EA"
                        pressedColor: root.statusFilter === modelData.value ? "#526947" : "#E3ECD9"
                        textColor: root.statusFilter === modelData.value ? "#FFFFFF" : "#526947"
                        borderColor: root.statusFilter === modelData.value ? "#526947" : "#A6B89A"
                        borderWidth: 1
                        onClicked: root.statusFilter = modelData.value
                    }
                }

                Item { Layout.fillWidth: true }

                AppButton {
                    text: "刷新"
                    iconSource: "qrc:/Resource/Icons/icon_refresh.svg"
                    enabled: !ShopService.busy
                    backgroundColor: "#FFF8F4EA"
                    pressedColor: "#E3ECD9"
                    textColor: "#526947"
                    borderColor: "#A6B89A"
                    borderWidth: 1
                    onClicked: ShopService.refreshOrders()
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
                id: orderList
                anchors.fill: parent
                anchors.margins: 10
                model: root.displayOrders
                spacing: 10
                clip: true
                boundsBehavior: Flickable.StopAtBounds

                delegate: Item {
                    required property var modelData
                    width: orderList.width
                    height: 152

                    OrderCard {
                        anchors.fill: parent
                        orderId: modelData.orderId || 0
                        orderNo: modelData.orderNo || ""
                        status: modelData.status || ""
                        statusText: modelData.statusText || ""
                        statusTone: modelData.statusTone || "info"
                        createdAt: modelData.createdAt || ""
                        itemSummary: modelData.itemSummary || ""
                        itemCount: modelData.itemCount || 0
                        originalAmount: Number(modelData.originalAmount || 0)
                        discountAmount: Number(modelData.discountAmount || 0)
                        payAmount: Number(modelData.payAmount || 0)
                        firstCover: modelData.firstCover || ""
                        canPay: modelData.canPay === true
                        canCancel: modelData.canCancel === true
                        canConfirm: modelData.canConfirm === true

                        onPayRequested: function(orderId) {
                            ShopService.payOrder(orderId)
                        }
                        onCancelRequested: function(orderId) {
                            ShopService.cancelOrder(orderId)
                        }
                        onConfirmRequested: function(orderId) {
                            ShopService.confirmOrder(orderId)
                        }
                    }
                }

                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
            }

            Column {
                anchors.centerIn: parent
                width: Math.min(420, parent.width - 40)
                spacing: 12
                visible: !ShopService.busy && root.displayOrders.length === 0

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 170
                    height: 128
                    source: "qrc:/Resource/EmptyStates/empty_borrows.png"
                    fillMode: Image.PreserveAspectFit
                    opacity: 0.9
                }

                Text {
                    width: parent.width
                    text: root.statusFilter === "all" ? "暂无订单" : "当前筛选下暂无订单"
                    color: "#526052"
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                }

                Text {
                    width: parent.width
                    text: "从购物车创建订单后，可在这里体验完整的演示状态流转。"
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
    }
}
