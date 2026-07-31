import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: root

    property string titleText: "确认操作"
    property string messageText: ""
    property string confirmText: "确认"
    property bool destructive: false

    signal confirmed()

    parent: Overlay.overlay
    width: Math.min(470, parent ? parent.width - 40 : 470)
    height: 250
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    modal: true
    focus: true
    padding: 0
    closePolicy: Popup.CloseOnEscape

    background: Rectangle {
        radius: 18
        color: "#FFFDF7"
        border.width: 1
        border.color: "#D8D2C3"
    }

    contentItem: ColumnLayout {
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 66
            Layout.leftMargin: 22
            Layout.rightMargin: 16

            Text {
                text: root.titleText
                color: "#384238"
                font.pixelSize: 18
                font.weight: Font.Bold
            }

            Item { Layout.fillWidth: true }

            Button {
                id: closeButton
                Layout.preferredWidth: 34
                Layout.preferredHeight: 34
                flat: true
                hoverEnabled: false
                onClicked: root.close()
                contentItem: Image {
                    source: "qrc:/Resource/Icons/icon_close.svg"
                    fillMode: Image.PreserveAspectFit
                    opacity: 0.72
                }
                background: Rectangle {
                    radius: 9
                    color: closeButton.down ? "#E3ECD9" : "transparent"
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: "#E5DFD2"
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ColumnLayout {
                anchors.fill: parent
                anchors.leftMargin: 22
                anchors.rightMargin: 22
                anchors.topMargin: 20
                anchors.bottomMargin: 18
                spacing: 18

                Text {
                    Layout.fillWidth: true
                    text: root.messageText
                    color: "#667064"
                    font.pixelSize: 14
                    wrapMode: Text.Wrap
                }

                Item { Layout.fillHeight: true }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Item { Layout.fillWidth: true }

                    AppButton {
                        text: "取消"
                        backgroundColor: "#FFF8F4EA"
                        pressedColor: "#E3ECD9"
                        textColor: "#526947"
                        borderColor: "#A6B89A"
                        borderWidth: 1
                        onClicked: root.close()
                    }

                    AppButton {
                        text: root.confirmText
                        backgroundColor: root.destructive ? "#C75A55" : "#718A63"
                        pressedColor: root.destructive ? "#A64743" : "#526947"
                        textColor: "#FFFFFF"
                        borderColor: root.destructive ? "#A64743" : "#526947"
                        borderWidth: 1
                        onClicked: {
                            root.close()
                            root.confirmed()
                        }
                    }
                }
            }
        }
    }
}
