import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property int reservationId: 0
    property string userName: ""
    property string userAccount: ""
    property int creditScore: 100
    property string title: ""
    property string author: ""
    property string coverPath: ""
    property string location: ""
    property int availableCount: 0
    property int totalCount: 0
    property string rawStatus: ""
    property string statusText: ""
    property string statusTone: "info"
    property int queuePosition: 0
    property string createdAt: ""
    property string expiresAt: ""
    property string cancelReason: ""
    property bool canMarkReady: false
    property bool canCancel: false

    signal readyRequested(int reservationId)
    signal cancelRequested(int reservationId)

    implicitHeight: 174
    radius: 16
    color: "#EFFFFDF7"
    border.width: 1
    border.color: "#D8D2C3"
    clip: true

    RowLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 16

        Image {
            Layout.preferredWidth: 82
            Layout.preferredHeight: 118
            source: root.coverPath.length > 0
                    ? root.coverPath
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
            Layout.fillHeight: true
            spacing: 6

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Text {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: root.title
                    color: "#384238"
                    font.pixelSize: 16
                    font.weight: Font.Bold
                    elide: Text.ElideRight
                }

                StatusBadge {
                    text: root.statusText
                    status: root.statusTone
                }
            }

            Text {
                Layout.fillWidth: true
                text: "预约读者：" + root.userName + "（" + root.userAccount + "）"
                color: "#52605A"
                font.pixelSize: 12
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true
                text: "信用分：" + root.creditScore + "　作者：" + root.author
                color: "#667064"
                font.pixelSize: 12
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true
                text: "库存：" + root.availableCount + " / " + root.totalCount
                      + "　位置：" + (root.location.length > 0 ? root.location : "暂未设置")
                color: root.availableCount > 0 ? "#4E8A62" : "#8A9386"
                font.pixelSize: 12
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true
                text: root.rawStatus === "waiting"
                      ? "队列位置：第 " + Math.max(1, root.queuePosition) + " 位　提交：" + root.createdAt
                      : (root.rawStatus === "notified"
                         ? "取书截止：" + root.expiresAt
                         : "处理说明：" + (root.cancelReason.length > 0 ? root.cancelReason : "已结束"))
                color: root.rawStatus === "notified" ? "#4E8A62" : "#8A9386"
                font.pixelSize: 11
                elide: Text.ElideRight
            }

            Item { Layout.fillHeight: true }
        }

        ColumnLayout {
            Layout.preferredWidth: 142
            Layout.fillHeight: true
            spacing: 8

            Item { Layout.fillHeight: true }

            AppButton {
                Layout.fillWidth: true
                visible: root.rawStatus === "waiting"
                text: root.canMarkReady ? "通知到书" : "等待库存"
                enabled: root.canMarkReady && !ReservationService.busy
                hPadding: 8
                backgroundColor: "#718A63"
                pressedColor: "#526947"
                textColor: "#FFFFFF"
                borderColor: "#526947"
                borderWidth: 1
                onClicked: root.readyRequested(root.reservationId)
            }

            AppButton {
                Layout.fillWidth: true
                visible: root.canCancel
                text: "取消预约"
                enabled: !ReservationService.busy
                hPadding: 8
                backgroundColor: "#FFF8F4EA"
                pressedColor: "#F0DED4"
                textColor: "#A64743"
                borderColor: "#D7928B"
                borderWidth: 1
                onClicked: root.cancelRequested(root.reservationId)
            }

            Text {
                Layout.fillWidth: true
                visible: !root.canCancel
                text: "无需操作"
                color: "#8A9386"
                font.pixelSize: 11
                horizontalAlignment: Text.AlignHCenter
            }

            Item { Layout.fillHeight: true }
        }
    }
}
