import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property int notificationId: 0
    property string categoryText: ""
    property string title: ""
    property string content: ""
    property string actorName: ""
    property bool isRead: false
    property string createdText: ""
    property string iconSource: "qrc:/Resource/Icons/icon_notifications.svg"
    property color tone: "#6689A6"

    signal markReadRequested(int notificationId)
    signal deleteRequested(int notificationId, string title)

    implicitHeight: Math.max(108, body.implicitHeight + 30)
    radius: 16
    color: root.isRead ? "#EFFFFDF7" : "#F7FFFDF3"
    border.width: root.isRead ? 1 : 1.5
    border.color: root.isRead ? "#D8D2C3" : root.tone
    clip: true

    RowLayout {
        id: body
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 15
        spacing: 14

        Rectangle {
            Layout.preferredWidth: 46
            Layout.preferredHeight: 46
            Layout.alignment: Qt.AlignTop
            radius: 14
            color: Qt.lighter(root.tone, 1.75)

            Image {
                anchors.centerIn: parent
                width: 23
                height: 23
                source: root.iconSource
                fillMode: Image.PreserveAspectFit
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            spacing: 5

            RowLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                spacing: 8

                Text {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: root.title
                    color: "#384238"
                    font.pixelSize: 15
                    font.weight: root.isRead ? Font.DemiBold : Font.Bold
                    elide: Text.ElideRight
                }

                Rectangle {
                    Layout.preferredWidth: Math.min(118, categoryTextLabel.implicitWidth + 18)
                    Layout.preferredHeight: 25
                    radius: 8
                    color: "#EDF1E8"
                    clip: true

                    Text {
                        id: categoryTextLabel
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        anchors.rightMargin: 8
                        text: root.categoryText
                        color: "#5E6D5C"
                        font.pixelSize: 11
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                    }
                }

                Rectangle {
                    visible: !root.isRead
                    Layout.preferredWidth: 8
                    Layout.preferredHeight: 8
                    radius: 4
                    color: root.tone
                }
            }

            Text {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                text: root.content
                color: "#687266"
                font.pixelSize: 13
                wrapMode: Text.Wrap
                maximumLineCount: 3
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                text: root.actorName.length > 0
                      ? root.actorName + " · " + root.createdText
                      : root.createdText
                color: "#929A8F"
                font.pixelSize: 11
                elide: Text.ElideRight
            }
        }

        ColumnLayout {
            Layout.preferredWidth: 108
            Layout.alignment: Qt.AlignVCenter
            spacing: 8

            AppButton {
                visible: !root.isRead
                enabled: !NotificationService.busy
                Layout.fillWidth: true
                text: "标为已读"
                hPadding: 8
                backgroundColor: "#FFF8F4EA"
                pressedColor: "#E3ECD9"
                textColor: "#526947"
                borderColor: "#A6B89A"
                borderWidth: 1
                onClicked: root.markReadRequested(root.notificationId)
            }

            AppButton {
                enabled: !NotificationService.busy
                Layout.fillWidth: true
                text: "删除"
                iconSource: "qrc:/Resource/Icons/icon_delete.svg"
                hPadding: 8
                backgroundColor: "#FFF3F0"
                pressedColor: "#F0D6D1"
                textColor: "#A64743"
                borderColor: "#D6AAA3"
                borderWidth: 1
                onClicked: root.deleteRequested(root.notificationId, root.title)
            }
        }
    }
}
