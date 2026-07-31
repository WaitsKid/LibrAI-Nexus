import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property int cartId: 0
    property int bookId: 0
    property string title: ""
    property string author: ""
    property string coverPath: ""
    property real price: 0
    property int quantity: 1
    property real lineTotal: 0
    property bool saleEnabled: true

    signal quantityChangedRequested(int cartId, int quantity)
    signal removeRequested(int cartId)

    radius: 15
    color: "#F7FFFDF7"
    border.width: 1
    border.color: "#D8D2C3"

    RowLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 14

        Image {
            Layout.preferredWidth: 66
            Layout.preferredHeight: 94
            source: root.coverPath.length > 0
                    ? root.coverPath
                    : "qrc:/Resource/Images/default_book_cover.png"
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            mipmap: true

            Rectangle {
                anchors.fill: parent
                radius: 7
                color: "transparent"
                border.width: 1
                border.color: "#D8D2C3"
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            spacing: 6

            Text {
                Layout.fillWidth: true
                text: root.title
                color: "#384238"
                font.pixelSize: 15
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true
                text: root.author
                color: "#7B8579"
                font.pixelSize: 12
                elide: Text.ElideRight
            }

            Text {
                text: "单价 ¥" + root.price.toFixed(2)
                color: "#A66038"
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }

            Text {
                text: root.saleEnabled ? "支持会员折扣" : "暂不可购买"
                color: root.saleEnabled ? "#4E8A62" : "#B35D52"
                font.pixelSize: 11
            }
        }

        RowLayout {
            spacing: 6

            Button {
                id: minusButton
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                flat: true
                enabled: !ShopService.busy && root.quantity > 1
                onClicked: root.quantityChangedRequested(root.cartId, root.quantity - 1)
                contentItem: Text {
                    text: "−"
                    color: "#526947"
                    font.pixelSize: 19
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    radius: 9
                    color: minusButton.down ? "#E3ECD9" : "#F3EEE3"
                    border.width: 1
                    border.color: "#D8D2C3"
                }
            }

            Rectangle {
                Layout.preferredWidth: 42
                Layout.preferredHeight: 32
                radius: 9
                color: "#FFFFFF"
                border.width: 1
                border.color: "#D8D2C3"

                Text {
                    anchors.centerIn: parent
                    text: root.quantity
                    color: "#384238"
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }
            }

            Button {
                id: plusButton
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                flat: true
                enabled: !ShopService.busy && root.quantity < 99
                onClicked: root.quantityChangedRequested(root.cartId, root.quantity + 1)
                contentItem: Text {
                    text: "+"
                    color: "#526947"
                    font.pixelSize: 17
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    radius: 9
                    color: plusButton.down ? "#E3ECD9" : "#F3EEE3"
                    border.width: 1
                    border.color: "#D8D2C3"
                }
            }
        }

        ColumnLayout {
            Layout.preferredWidth: 118
            Layout.alignment: Qt.AlignVCenter
            spacing: 7

            Text {
                Layout.alignment: Qt.AlignRight
                text: "¥" + root.lineTotal.toFixed(2)
                color: "#A66038"
                font.pixelSize: 17
                font.weight: Font.Bold
            }

            AppButton {
                Layout.fillWidth: true
                Layout.preferredHeight: 34
                text: "移除"
                iconSource: "qrc:/Resource/Icons/icon_delete.svg"
                enabled: !ShopService.busy
                backgroundColor: "#FFF4ECE8"
                pressedColor: "#F2D8D1"
                textColor: "#A34F45"
                borderColor: "#D8A49C"
                borderWidth: 1
                cornerRadius: 9
                onClicked: root.removeRequested(root.cartId)
            }
        }
    }
}
