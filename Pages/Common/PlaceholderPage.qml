import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root

    property string pageTitle: "功能页面"
    property string description: "该功能当前未开放。"
    property string iconSource: "qrc:/Resource/Icons/icon_books.svg"

    background: Rectangle { color: "transparent" }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 30
        spacing: 20

        ColumnLayout {
            spacing: 4
            Text {
                text: root.pageTitle
                color: "#384238"
                font.pixelSize: 25
                font.weight: Font.Bold
            }
            Text {
                text: root.description
                color: "#667064"
                font.pixelSize: 13
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 18
            color: "#F4FFFDF7"
            border.width: 1
            border.color: "#D8D2C3"

            ColumnLayout {
                anchors.centerIn: parent
                width: Math.min(430, parent.width - 80)
                spacing: 16

                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    width: 78
                    height: 78
                    radius: 24
                    color: "#E3ECD9"

                    Image {
                        anchors.centerIn: parent
                        width: 40
                        height: 40
                        source: root.iconSource
                        fillMode: Image.PreserveAspectFit
                        mipmap: true
                    }
                }

                Text {
                    Layout.alignment: Qt.AlignHCenter
                    text: root.pageTitle
                    color: "#384238"
                    font.pixelSize: 20
                    font.weight: Font.DemiBold
                }

                Text {
                    Layout.fillWidth: true
                    text: root.description
                    color: "#667064"
                    font.pixelSize: 13
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    lineHeight: 1.5
                }

                StatusBadge {
                    Layout.alignment: Qt.AlignHCenter
                    text: "暂未开放"
                    status: "info"
                }
            }
        }
    }
}
