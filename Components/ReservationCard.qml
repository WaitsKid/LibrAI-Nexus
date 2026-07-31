import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property int reservationId: 0
    property string title: ""
    property string author: ""
    property string coverPath: ""
    property string location: ""
    property int availableCount: 0
    property string rawStatus: ""
    property string statusText: ""
    property string statusTone: "info"
    property int queuePosition: 0
    property string createdAt: ""
    property string notifiedAt: ""
    property string expiresAt: ""
    property string cancelReason: ""
    property bool canCancel: false
    property bool canConvert: false

    signal cancelRequested(int reservationId)
    signal convertRequested(int reservationId)

    implicitHeight: 166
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
            Layout.preferredHeight: 116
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
                text: "作者：" + (root.author.length > 0 ? root.author : "未知")
                color: "#667064"
                font.pixelSize: 12
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true
                text: "馆藏位置：" + (root.location.length > 0 ? root.location : "暂未设置")
                color: "#667064"
                font.pixelSize: 12
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true
                text: root.rawStatus === "waiting"
                      ? "当前排队：第 " + Math.max(1, root.queuePosition) + " 位"
                      : (root.rawStatus === "notified"
                         ? "取书截止：" + (root.expiresAt.length > 0 ? root.expiresAt : "请尽快处理")
                         : "提交时间：" + root.createdAt)
                color: root.rawStatus === "notified" ? "#4E8A62" : "#8A9386"
                font.pixelSize: 12
                font.weight: root.rawStatus === "notified" ? Font.DemiBold : Font.Normal
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true
                visible: root.cancelReason.length > 0
                text: "说明：" + root.cancelReason
                color: "#A64743"
                font.pixelSize: 11
                elide: Text.ElideRight
            }

            Item { Layout.fillHeight: true }

            Text {
                Layout.fillWidth: true
                text: root.availableCount > 0
                      ? "当前可借库存：" + root.availableCount
                      : "当前仍无可借库存"
                color: root.availableCount > 0 ? "#4E8A62" : "#8A9386"
                font.pixelSize: 11
            }
        }

        ColumnLayout {
            Layout.preferredWidth: 132
            Layout.fillHeight: true
            spacing: 8

            Item { Layout.fillHeight: true }

            AppButton {
                Layout.fillWidth: true
                visible: root.canConvert
                text: "转为借阅"
                hPadding: 8
                backgroundColor: "#718A63"
                pressedColor: "#526947"
                textColor: "#FFFFFF"
                borderColor: "#526947"
                borderWidth: 1
                onClicked: root.convertRequested(root.reservationId)
            }

            AppButton {
                Layout.fillWidth: true
                visible: root.canCancel
                text: "取消预约"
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
                visible: !root.canConvert && !root.canCancel
                text: "记录已结束"
                color: "#8A9386"
                font.pixelSize: 11
                horizontalAlignment: Text.AlignHCenter
            }

            Item { Layout.fillHeight: true }
        }
    }
}
