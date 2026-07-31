import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: root

    property string titleText: "处理违规内容"
    property string targetDescription: ""

    signal confirmed(string reason)

    parent: Overlay.overlay
    width: Math.min(520, parent ? parent.width - 40 : 520)
    height: 360
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    modal: true
    focus: true
    padding: 0
    closePolicy: Popup.CloseOnEscape

    onOpened: reasonArea.text = ""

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
                Layout.fillWidth: true
                text: root.titleText
                color: "#384238"
                font.pixelSize: 18
                font.weight: Font.Bold
            }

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
                }
                background: Rectangle {
                    radius: 9
                    color: closeButton.down ? "#E3ECD9" : "transparent"
                }
            }
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: "#E5DFD2" }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 22
            spacing: 12

            Text {
                Layout.fillWidth: true
                text: root.targetDescription.length > 0 ? root.targetDescription : "该内容将被隐藏，但回复结构会被保留。"
                color: "#687266"
                font.pixelSize: 13
                wrapMode: Text.Wrap
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 13
                color: "#FFFDF7"
                border.width: 1
                border.color: reasonArea.activeFocus ? "#C75A55" : "#D8D2C3"

                TextArea {
                    id: reasonArea
                    anchors.fill: parent
                    anchors.margins: 6
                    placeholderText: "填写违规原因，例如：广告、辱骂、与图书无关……"
                    color: "#384238"
                    placeholderTextColor: "#8A9386"
                    wrapMode: TextEdit.Wrap
                    selectByMouse: true
                    background: null
                    onTextChanged: {
                        if (text.length > 255)
                            text = text.substring(0, 255)
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Text {
                    text: reasonArea.text.length + " / 255"
                    color: "#8A9386"
                    font.pixelSize: 11
                }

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
                    text: "确认隐藏"
                    backgroundColor: "#C75A55"
                    pressedColor: "#A64743"
                    textColor: "#FFFFFF"
                    borderColor: "#A64743"
                    borderWidth: 1
                    enabled: reasonArea.text.trim().length > 0
                    onClicked: {
                        const reason = reasonArea.text.trim()
                        root.close()
                        root.confirmed(reason)
                    }
                }
            }
        }
    }
}
