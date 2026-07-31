import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: root

    property var bookOptions: []

    signal publishRequested(int bookId, string postType, string title, string content, int rating)

    parent: Overlay.overlay
    width: Math.min(720, parent ? parent.width - 60 : 720)
    height: Math.min(700, parent ? parent.height - 60 : 700)
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    modal: true
    focus: true
    padding: 0
    closePolicy: Popup.CloseOnEscape

    function resetForm() {
        bookCombo.currentIndex = bookOptions.length > 0 ? 0 : -1
        typeCombo.currentIndex = 0
        titleField.text = ""
        contentArea.text = ""
        ratingBox.value = 5
    }

    onOpened: resetForm()

    background: Rectangle {
        radius: 20
        color: "#FFFDF7"
        border.width: 1
        border.color: "#D8D2C3"
    }

    contentItem: ColumnLayout {
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 68
            Layout.leftMargin: 24
            Layout.rightMargin: 18

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text {
                    text: "发布阅读动态"
                    color: "#384238"
                    font.pixelSize: 20
                    font.weight: Font.Bold
                }

                Text {
                    text: "动态必须关联具体图书，便于其他读者检索和讨论"
                    color: "#7B8578"
                    font.pixelSize: 12
                }
            }

            Button {
                id: closeButton
                Layout.preferredWidth: 36
                Layout.preferredHeight: 36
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

        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true

            ColumnLayout {
                width: parent.width
                spacing: 16

                Item { Layout.preferredHeight: 4 }

                Text {
                    Layout.leftMargin: 24
                    text: "关联图书"
                    color: "#526052"
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }

                AppComboBox {
                    id: bookCombo
                    Layout.fillWidth: true
                    Layout.leftMargin: 24
                    Layout.rightMargin: 24
                    model: root.bookOptions
                    textRole: "displayText"
                    valueRole: "id"
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 24
                    Layout.rightMargin: 24
                    spacing: 14

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 7

                        Text {
                            text: "内容类型"
                            color: "#526052"
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                        }

                        AppComboBox {
                            id: typeCombo
                            Layout.fillWidth: true
                            model: [
                                { "name": "书评", "value": "review" },
                                { "name": "读书笔记", "value": "note" },
                                { "name": "借阅心得", "value": "experience" }
                            ]
                            textRole: "name"
                            valueRole: "value"
                        }
                    }

                    ColumnLayout {
                        Layout.preferredWidth: 180
                        spacing: 7

                        Text {
                            text: "评分"
                            color: "#526052"
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                        }

                        SpinBox {
                            id: ratingBox
                            Layout.fillWidth: true
                            from: 1
                            to: 5
                            value: 5
                            editable: false
                        }
                    }
                }

                Text {
                    Layout.leftMargin: 24
                    text: "标题"
                    color: "#526052"
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }

                AppTextField {
                    id: titleField
                    Layout.fillWidth: true
                    Layout.leftMargin: 24
                    Layout.rightMargin: 24
                    placeholderText: "概括你的主要观点"
                    maximumLength: 120
                }

                Text {
                    Layout.leftMargin: 24
                    text: "正文"
                    color: "#526052"
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 250
                    Layout.leftMargin: 24
                    Layout.rightMargin: 24
                    radius: 14
                    color: "#FFFDF7"
                    border.width: 1
                    border.color: contentArea.activeFocus ? "#718A63" : "#D8D2C3"

                    ScrollView {
                        anchors.fill: parent
                        anchors.margins: 4
                        clip: true

                        TextArea {
                            id: contentArea
                            placeholderText: "写下书评、读书笔记或借阅心得……"
                            color: "#384238"
                            placeholderTextColor: "#8A9386"
                            font.pixelSize: 14
                            wrapMode: TextEdit.Wrap
                            selectByMouse: true
                            background: null
                        }
                    }
                }

                Text {
                    Layout.leftMargin: 24
                    Layout.rightMargin: 24
                    text: contentArea.length + " / 5000"
                    color: contentArea.length > 5000 ? "#C75A55" : "#8A9386"
                    font.pixelSize: 11
                    horizontalAlignment: Text.AlignRight
                    Layout.fillWidth: true
                }

                Item { Layout.preferredHeight: 4 }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: "#E5DFD2"
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 74
            Layout.leftMargin: 24
            Layout.rightMargin: 24
            spacing: 12

            Text {
                Layout.fillWidth: true
                text: root.bookOptions.length > 0 ? "发布后可继续评论、回复和点赞" : "当前没有可关联的图书"
                color: "#7B8578"
                font.pixelSize: 12
            }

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
                text: "发布动态"
                iconSource: "qrc:/Resource/Icons/icon_add.svg"
                loading: CommunityService.busy
                enabled: !CommunityService.busy
                         && root.bookOptions.length > 0
                         && titleField.text.trim().length >= 2
                         && contentArea.text.trim().length >= 5
                         && contentArea.length <= 5000
                onClicked: root.publishRequested(Number(bookCombo.currentValue || 0),
                                                   String(typeCombo.currentValue || "review"),
                                                   titleField.text,
                                                   contentArea.text,
                                                   ratingBox.value)
            }
        }
    }
}
