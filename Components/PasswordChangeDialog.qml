import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: root

    signal submitRequested(string currentPassword,
                           string newPassword,
                           string confirmPassword,
                           string emailCode)
    signal feedback(string message, string kind)

    property int resendCountdown: 0

    function submit() {
        if (emailCodeField.text.trim().length !== 6) {
            root.feedback("请输入 6 位邮箱验证码。", "warning")
            emailCodeField.focusInput()
            return
        }
        root.submitRequested(currentPasswordField.text,
                             newPasswordField.text,
                             confirmPasswordField.text,
                             emailCodeField.text)
    }

    function openDialog() {
        currentPasswordField.text = ""
        newPasswordField.text = ""
        confirmPasswordField.text = ""
        emailCodeField.text = ""
        open()
        currentPasswordField.focusInput()
    }

    parent: Overlay.overlay
    width: Math.min(540, parent ? parent.width - 40 : 540)
    height: Math.min(640, parent ? parent.height - 40 : 640)
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    modal: true
    focus: true
    padding: 0
    closePolicy: Popup.CloseOnEscape

    Timer {
        interval: 1000
        repeat: true
        running: root.resendCountdown > 0
        onTriggered: root.resendCountdown = Math.max(0, root.resendCountdown - 1)
    }

    Connections {
        target: EmailVerificationService

        function onPasswordCodeSent(maskedEmail, expiresMinutes, message) {
            root.resendCountdown = 60
            emailCodeField.text = ""
            emailCodeField.focusInput()
            root.feedback(message, "success")
        }

        function onSendFailed(message) {
            if (root.opened)
                root.feedback(message, "danger")
        }
    }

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
                    text: "修改登录密码"
                    color: "#384238"
                    font.pixelSize: 19
                    font.weight: Font.Bold
                }
                Text {
                    text: "验证当前密码与账号邮箱后更新带盐摘要"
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

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: 24
            Layout.rightMargin: 24
            Layout.topMargin: 20
            Layout.bottomMargin: 18
            spacing: 9

            Text {
                text: "当前密码"
                color: "#667064"
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }

            PasswordField {
                id: currentPasswordField
                Layout.fillWidth: true
                placeholderText: "请输入当前密码"
            }

            Text {
                Layout.topMargin: 4
                text: "新密码"
                color: "#667064"
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }

            PasswordField {
                id: newPasswordField
                Layout.fillWidth: true
                placeholderText: "至少 6 个字符"
            }

            Text {
                Layout.topMargin: 4
                text: "确认新密码"
                color: "#667064"
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }

            PasswordField {
                id: confirmPasswordField
                Layout.fillWidth: true
                placeholderText: "再次输入新密码"
            }

            Text {
                Layout.topMargin: 4
                text: "邮箱验证码"
                color: "#667064"
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                AppTextField {
                    id: emailCodeField
                    Layout.fillWidth: true
                    iconSource: "qrc:/Resource/Icons/icon_email.svg"
                    placeholderText: "6 位数字验证码"
                    inputMethodHints: Qt.ImhDigitsOnly
                    maximumLength: 6
                    onAccepted: root.submit()
                }

                AppButton {
                    Layout.preferredWidth: 154
                    text: root.resendCountdown > 0
                          ? root.resendCountdown + " 秒后重发"
                          : "发送验证码"
                    iconSource: "qrc:/Resource/Icons/icon_email.svg"
                    loading: EmailVerificationService.busy
                    enabled: root.resendCountdown === 0 && !EmailVerificationService.busy
                    backgroundColor: "#6689A6"
                    pressedColor: "#4E708E"
                    textColor: "#FFFFFF"
                    borderColor: "#4E708E"
                    borderWidth: 1
                    onClicked: EmailVerificationService.requestPasswordChangeCode()
                }
            }

            Text {
                Layout.fillWidth: true
                text: "验证码发送到当前账号绑定邮箱，有效期 10 分钟。"
                color: "#8A9386"
                font.pixelSize: 11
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
                    text: "确认修改"
                    iconSource: "qrc:/Resource/Icons/icon_password.svg"
                    loading: ProfileService.busy
                    onClicked: root.submit()
                }
            }
        }
    }
}
