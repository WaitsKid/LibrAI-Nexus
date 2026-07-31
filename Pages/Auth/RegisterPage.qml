import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    signal navigateToLogin()
    signal feedback(string message, string kind)

    property int registerCountdown: 0
    property string codeEmail: ""

    function submitRegistration() {
        if (accountField.text.trim().length < 4) {
            root.feedback("账号至少需要 4 个字符。", "warning")
            accountField.focusInput()
            return
        }
        if (nameField.text.trim().length === 0) {
            root.feedback("请输入姓名。", "warning")
            nameField.focusInput()
            return
        }
        if (emailField.text.trim().length === 0) {
            root.feedback("请输入用于验证的邮箱。", "warning")
            emailField.focusInput()
            return
        }
        if (verificationCodeField.text.trim().length !== 6) {
            root.feedback("请输入 6 位邮箱验证码。", "warning")
            verificationCodeField.focusInput()
            return
        }
        if (passwordField.text.length < 6) {
            root.feedback("密码至少需要 6 个字符。", "warning")
            passwordField.focusInput()
            return
        }
        if (passwordField.text !== confirmPasswordField.text) {
            root.feedback("两次输入的密码不一致。", "warning")
            confirmPasswordField.focusInput()
            return
        }
        if (!agreementCheck.checked) {
            root.feedback("请先确认遵守图书馆借阅规则。", "warning")
            return
        }

        AuthService.registerReader(accountField.text,
                                   nameField.text,
                                   classField.text,
                                   emailField.text,
                                   phoneField.text,
                                   passwordField.text,
                                   verificationCodeField.text)
    }


    Timer {
        id: registerCountdownTimer
        interval: 1000
        repeat: true
        running: root.registerCountdown > 0
        onTriggered: {
            root.registerCountdown = Math.max(0, root.registerCountdown - 1)
            if (root.registerCountdown === 0)
                stop()
        }
    }

    Connections {
        target: EmailVerificationService

        function onRegistrationCodeSent(email, expiresMinutes, message) {
            root.codeEmail = String(email).toLowerCase()
            root.registerCountdown = 60
            verificationCodeField.text = ""
            verificationCodeField.focusInput()
            root.feedback(message, "success")
        }

        function onSendFailed(message) {
            root.feedback(message, "danger")
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "transparent"
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.preferredWidth: 390
            Layout.fillHeight: true
            color: "#DDF2EBD9"
            border.width: 1
            border.color: "#80D6CFBE"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 38
                spacing: 0

                RowLayout {
                    spacing: 10
                    Image {
                        Layout.preferredWidth: 42
                        Layout.preferredHeight: 42
                        source: "qrc:/Resource/Images/logo_libr_ai_nexus.svg"
                        fillMode: Image.PreserveAspectFit
                    }
                    Text {
                        text: "LibrAI Nexus"
                        color: "#384238"
                        font.pixelSize: 20
                        font.weight: Font.Bold
                    }
                }

                Item { Layout.fillHeight: true }

                Text {
                    text: "加入阅读社区"
                    color: "#384238"
                    font.pixelSize: 29
                    font.weight: Font.Bold
                }

                Text {
                    Layout.topMargin: 12
                    Layout.fillWidth: true
                    text: "注册读者账号后，你可以检索馆藏、申请借阅、管理归还与续借，并分享自己的阅读评价。"
                    color: "#667064"
                    font.pixelSize: 14
                    wrapMode: Text.Wrap
                    lineHeight: 1.55
                }

                Image {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 32
                    Layout.preferredWidth: 300
                    Layout.preferredHeight: 255
                    source: "qrc:/Resource/Images/login_library_illustration.png"
                    fillMode: Image.PreserveAspectFit
                }

                Item { Layout.fillHeight: true }

                AppButton {
                    Layout.fillWidth: true
                    text: "返回登录"
                    backgroundColor: "#FFF8F4EA"
                    pressedColor: "#D8E4CE"
                    textColor: "#526947"
                    borderColor: "#718A63"
                    borderWidth: 1
                    iconSource: "qrc:/Resource/Icons/icon_back.svg"
                    onClicked: root.navigateToLogin()
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "#F4FFFDF7"

            ScrollView {
                anchors.fill: parent
                contentWidth: availableWidth
                clip: true

                Item {
                    width: parent.width
                    implicitHeight: registerForm.implicitHeight + 96

                    ColumnLayout {
                        id: registerForm
                        width: Math.min(760, parent.width - 80)
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.top: parent.top
                        anchors.topMargin: 48
                        spacing: 0

                    Text {
                        text: "创建读者账号"
                        color: "#384238"
                        font.pixelSize: 28
                        font.weight: Font.Bold
                    }

                    Text {
                        Layout.topMargin: 5
                        text: "请填写真实信息，管理员可在后台维护你的账号状态。"
                        color: "#667064"
                        font.pixelSize: 14
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        Layout.topMargin: 30
                        columns: 2
                        columnSpacing: 18
                        rowSpacing: 17

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 7
                            Text { text: "账号 *"; color: "#667064"; font.pixelSize: 13 }
                            AppTextField {
                                id: accountField
                                Layout.fillWidth: true
                                iconSource: "qrc:/Resource/Icons/icon_account.svg"
                                placeholderText: "建议使用学号"
                                maximumLength: 32
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 7
                            Text { text: "姓名 *"; color: "#667064"; font.pixelSize: 13 }
                            AppTextField {
                                id: nameField
                                Layout.fillWidth: true
                                iconSource: "qrc:/Resource/Icons/icon_profile.svg"
                                placeholderText: "请输入姓名"
                                maximumLength: 40
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 7
                            Text { text: "班级"; color: "#667064"; font.pixelSize: 13 }
                            AppTextField {
                                id: classField
                                Layout.fillWidth: true
                                iconSource: "qrc:/Resource/Icons/icon_class.svg"
                                placeholderText: "例如：软件工程 2301"
                                maximumLength: 60
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 7
                            Text { text: "手机号码"; color: "#667064"; font.pixelSize: 13 }
                            AppTextField {
                                id: phoneField
                                Layout.fillWidth: true
                                iconSource: "qrc:/Resource/Icons/icon_phone.svg"
                                placeholderText: "选填"
                                maximumLength: 20
                            }
                        }

                        ColumnLayout {
                            Layout.columnSpan: 2
                            Layout.fillWidth: true
                            spacing: 7
                            Text { text: "邮箱 *"; color: "#667064"; font.pixelSize: 13 }
                            AppTextField {
                                id: emailField
                                Layout.fillWidth: true
                                iconSource: "qrc:/Resource/Icons/icon_email.svg"
                                placeholderText: "必填，用于邮箱验证和账号安全"
                                inputMethodHints: Qt.ImhEmailCharactersOnly
                                maximumLength: 120
                                onTextChanged: {
                                    if (root.codeEmail.length > 0
                                            && text.trim().toLowerCase() !== root.codeEmail) {
                                        root.codeEmail = ""
                                        root.registerCountdown = 0
                                        verificationCodeField.text = ""
                                    }
                                }
                            }
                        }

                        ColumnLayout {
                            Layout.columnSpan: 2
                            Layout.fillWidth: true
                            spacing: 7

                            Text {
                                text: "邮箱验证码 *"
                                color: "#667064"
                                font.pixelSize: 13
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10

                                AppTextField {
                                    id: verificationCodeField
                                    Layout.fillWidth: true
                                    iconSource: "qrc:/Resource/Icons/icon_email.svg"
                                    placeholderText: "请输入 6 位数字验证码"
                                    inputMethodHints: Qt.ImhDigitsOnly
                                    maximumLength: 6
                                }

                                AppButton {
                                    Layout.preferredWidth: 156
                                    text: root.registerCountdown > 0
                                          ? root.registerCountdown + " 秒后重发"
                                          : "获取验证码"
                                    iconSource: "qrc:/Resource/Icons/icon_email.svg"
                                    loading: EmailVerificationService.busy
                                    enabled: root.registerCountdown === 0
                                             && !EmailVerificationService.busy
                                             && accountField.text.trim().length >= 4
                                             && emailField.text.trim().length > 0
                                    backgroundColor: "#6689A6"
                                    pressedColor: "#4E708E"
                                    textColor: "#FFFFFF"
                                    borderColor: "#4E708E"
                                    borderWidth: 1
                                    onClicked: EmailVerificationService.requestRegistrationCode(
                                                   accountField.text, emailField.text)
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                text: "验证码有效期 10 分钟；更换邮箱后需要重新获取。"
                                color: "#8A9386"
                                font.pixelSize: 11
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 7
                            Text { text: "密码 *"; color: "#667064"; font.pixelSize: 13 }
                            PasswordField {
                                id: passwordField
                                Layout.fillWidth: true
                                placeholderText: "至少 6 个字符"
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 7
                            Text { text: "确认密码 *"; color: "#667064"; font.pixelSize: 13 }
                            PasswordField {
                                id: confirmPasswordField
                                Layout.fillWidth: true
                                placeholderText: "再次输入密码"
                                onAccepted: root.submitRegistration()
                            }
                        }
                    }

                    CheckBoxRow {
                        id: agreementCheck
                        Layout.topMargin: 22
                        label: "我确认遵守图书馆借阅、归还与社区内容规范"
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.topMargin: 25
                        spacing: 12

                        AppButton {
                            Layout.preferredWidth: 150
                            text: "返回登录"
                            backgroundColor: "#FFF8F4EA"
                            pressedColor: "#D8E4CE"
                            textColor: "#526947"
                            borderColor: "#718A63"
                            borderWidth: 1
                            onClicked: root.navigateToLogin()
                        }

                        Item { Layout.fillWidth: true }

                        AppButton {
                            Layout.preferredWidth: 190
                            text: "完成注册"
                            backgroundColor: "#718A63"
                            pressedColor: "#526947"
                            textColor: "#FFFFFF"
                            borderColor: "#526947"
                            borderWidth: 1
                            loading: AuthService.busy
                            onClicked: root.submitRegistration()
                        }
                    }
                    }
                }
            }
        }
    }
}
