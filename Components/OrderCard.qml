import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property int orderId: 0
    property string orderNo: ""
    property string status: ""
    property string statusText: ""
    property string statusTone: "info"
    property string createdAt: ""
    property string itemSummary: ""
    property int itemCount: 0
    property real originalAmount: 0
    property real discountAmount: 0
    property real payAmount: 0
    property string firstCover: ""
    property bool canPay: false
    property bool canCancel: false
    property bool canConfirm: false

    signal payRequested(int orderId)
    signal cancelRequested(int orderId)
    signal confirmRequested(int orderId)

    radius: 15
    color: "#F7FFFDF7"
    border.width: 1
    border.color: "#D8D2C3"

    RowLayout {
        anchors.fill: parent
        anchors.margins: 13
        spacing: 14

        Image {
            Layout.preferredWidth: 72
            Layout.preferredHeight: 102
            source: root.firstCover.length > 0
                    ? root.firstCover
                    : "qrc:/Resource/Images/default_book_cover.png"
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            mipmap: true

            Rectangle {
                anchors.fill: parent
                radius: 8
                color: "transparent"
                border.width: 1
                border.color: "#D8D2C3"
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            spacing: 6

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Text {
                    Layout.fillWidth: true
                    text: "订单号 " + root.orderNo
                    color: "#384238"
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }

                StatusBadge {
                    text: root.statusText
                    status: root.statusTone
                }
            }

            Text {
                Layout.fillWidth: true
                text: root.itemSummary
                color: "#5F695E"
                font.pixelSize: 12
                maximumLineCount: 2
                wrapMode: Text.Wrap
                elide: Text.ElideRight
            }

            Text {
                text: "共 " + root.itemCount + " 件 · 创建于 " + root.createdAt
                color: "#8A9386"
                font.pixelSize: 11
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 14

                Text {
                    text: "原价 ¥" + root.originalAmount.toFixed(2)
                    color: "#8A9386"
                    font.pixelSize: 11
                }

                Text {
                    visible: root.discountAmount > 0.001
                    text: "优惠 ¥" + root.discountAmount.toFixed(2)
                    color: "#4E8A62"
                    font.pixelSize: 11
                }

                Item { Layout.fillWidth: true }
            }
        }

        ColumnLayout {
            Layout.preferredWidth: 150
            Layout.alignment: Qt.AlignVCenter
            spacing: 8

            Text {
                Layout.alignment: Qt.AlignRight
                text: "实付 ¥" + root.payAmount.toFixed(2)
                color: "#A66038"
                font.pixelSize: 17
                font.weight: Font.Bold
            }

            AppButton {
                Layout.fillWidth: true
                Layout.preferredHeight: 34
                visible: root.canPay
                text: "模拟支付"
                backgroundColor: "#718A63"
                pressedColor: "#526947"
                textColor: "#FFFFFF"
                borderColor: "#526947"
                borderWidth: 1
                cornerRadius: 9
                enabled: !ShopService.busy
                onClicked: root.payRequested(root.orderId)
            }

            AppButton {
                Layout.fillWidth: true
                Layout.preferredHeight: 34
                visible: root.canConfirm
                text: "确认完成"
                backgroundColor: "#6689A6"
                pressedColor: "#506F88"
                textColor: "#FFFFFF"
                borderColor: "#506F88"
                borderWidth: 1
                cornerRadius: 9
                enabled: !ShopService.busy
                onClicked: root.confirmRequested(root.orderId)
            }

            AppButton {
                Layout.fillWidth: true
                Layout.preferredHeight: 34
                visible: root.canCancel
                text: "取消订单"
                backgroundColor: "#FFF4ECE8"
                pressedColor: "#F2D8D1"
                textColor: "#A34F45"
                borderColor: "#D8A49C"
                borderWidth: 1
                cornerRadius: 9
                enabled: !ShopService.busy
                onClicked: root.cancelRequested(root.orderId)
            }
        }
    }
}
