import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

Popup {
    id: root

    property string selectedAvatar: ""
    signal saveRequested(string name, string className, string email, string phone, string avatar)

    function openWithProfile(data) {
        nameField.text = String(data.name || "")
        classField.text = String(data.className || "")
        emailField.text = String(data.email || "")
        phoneField.text = String(data.phone || "")
        selectedAvatar = String(data.avatar || "")
        open()
    }

    parent: Overlay.overlay
    width: Math.min(680, parent ? parent.width - 40 : 680)
    height: Math.min(650, parent ? parent.height - 40 : 650)
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    modal: true
    focus: true
    padding: 0
    closePolicy: Popup.CloseOnEscape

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
            Layout.rightMargin: 16

            ColumnLayout {
                spacing: 2
                Text {
                    text: "修改个人资料"
                    color: "#384238"
                    font.pixelSize: 19
                    font.weight: Font.Bold
                }
                Text {
                    text: "账号和信用分由系统维护，无法在此修改"
                    color: "#8A9386"
                    font.pixelSize: 11
                }
            }

            Item { Layout.fillWidth: true }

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
            contentWidth: availableWidth
            clip: true

            ColumnLayout {
                width: Math.max(0, root.width - 48)
                x: 24
                y: 22
                spacing: 14

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 18

                    Rectangle {
                        Layout.preferredWidth: 92
                        Layout.preferredHeight: 92
                        radius: 46
                        color: "#E3ECD9"
                        clip: true

                        Image {
                            anchors.fill: parent
                            source: root.selectedAvatar
                            fillMode: Image.PreserveAspectCrop
                            visible: root.selectedAvatar.length > 0
                            asynchronous: true
                            cache: true
                        }

                        Text {
                            anchors.centerIn: parent
                            visible: root.selectedAvatar.length === 0
                            text: nameField.text.length > 0 ? nameField.text.charAt(0) : "读"
                            color: "#526947"
                            font.pixelSize: 34
                            font.weight: Font.Bold
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Text {
                            Layout.fillWidth: true
                            text: "头像"
                            color: "#435043"
                            font.pixelSize: 14
                            font.weight: Font.Bold
                        }

                        Text {
                            Layout.fillWidth: true
                            text: root.selectedAvatar.length > 0
                                  ? root.selectedAvatar
                                  : "未选择头像时使用姓名首字作为文字头像"
                            color: "#8A9386"
                            font.pixelSize: 11
                            elide: Text.ElideMiddle
                        }

                        RowLayout {
                            spacing: 10

                            AppButton {
                                text: "选择图片"
                                iconSource: "qrc:/Resource/Icons/icon_upload.svg"
                                hPadding: 14
                                onClicked: avatarFileDialog.open()
                            }

                            AppButton {
                                text: "使用文字头像"
                                hPadding: 14
                                backgroundColor: "#FFF8F4EA"
                                pressedColor: "#E3ECD9"
                                textColor: "#526947"
                                borderColor: "#A6B89A"
                                borderWidth: 1
                                onClicked: root.selectedAvatar = ""
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                    Layout.topMargin: 4
                    Layout.bottomMargin: 2
                    color: "#E5DFD2"
                }

                Text {
                    text: "姓名 *"
                    color: "#667064"
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }

                AppTextField {
                    id: nameField
                    Layout.fillWidth: true
                    iconSource: "qrc:/Resource/Icons/icon_profile.svg"
                    placeholderText: "请输入姓名"
                    maximumLength: 40
                }

                Text {
                    text: "班级"
                    color: "#667064"
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }

                AppTextField {
                    id: classField
                    Layout.fillWidth: true
                    iconSource: "qrc:/Resource/Icons/icon_class.svg"
                    placeholderText: "例如：软件工程 2301"
                    maximumLength: 60
                }

                Text {
                    text: "邮箱"
                    color: "#667064"
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }

                AppTextField {
                    id: emailField
                    Layout.fillWidth: true
                    iconSource: "qrc:/Resource/Icons/icon_email.svg"
                    placeholderText: "请输入邮箱"
                    maximumLength: 120
                    inputMethodHints: Qt.ImhEmailCharactersOnly
                }

                Text {
                    text: "手机号"
                    color: "#667064"
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }

                AppTextField {
                    id: phoneField
                    Layout.fillWidth: true
                    iconSource: "qrc:/Resource/Icons/icon_phone.svg"
                    placeholderText: "请输入手机号"
                    maximumLength: 20
                    inputMethodHints: Qt.ImhDialableCharactersOnly
                }

                Item { Layout.preferredHeight: 8 }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: "#E5DFD2"
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 72
            Layout.leftMargin: 24
            Layout.rightMargin: 24
            spacing: 10

            Text {
                Layout.fillWidth: true
                text: "邮箱留空表示不绑定邮箱"
                color: "#8A9386"
                font.pixelSize: 11
                elide: Text.ElideRight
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
                text: "保存资料"
                iconSource: "qrc:/Resource/Icons/icon_success.svg"
                loading: ProfileService.busy
                onClicked: root.saveRequested(nameField.text,
                                              classField.text,
                                              emailField.text,
                                              phoneField.text,
                                              root.selectedAvatar)
            }
        }
    }

    FileDialog {
        id: avatarFileDialog
        title: "选择头像图片"
        fileMode: FileDialog.OpenFile
        nameFilters: [
            "图片文件 (*.jpg *.jpeg *.png *.webp *.bmp)",
            "所有文件 (*)"
        ]
        onAccepted: root.selectedAvatar = selectedFile.toString()
    }
}
