import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    signal navigateToRegister()
    signal feedback(string message, string kind)

    function submitLogin() {
        accountError.text = ""
        passwordError.text = ""

        if (accountField.text.trim().length === 0) {
            accountError.text = "请输入账号"
            accountField.focusInput()
            return
        }
        if (passwordField.text.length === 0) {
            passwordError.text = "请输入密码"
            passwordField.focusInput()
            return
        }
        if (!DatabaseManager.connected && !DatabaseManager.connectToDatabase()) {
            root.feedback("数据库尚未连接：" + DatabaseManager.lastError, "danger")
            return
        }

        AuthService.login(accountField.text, passwordField.text, rememberCheck.checked)
    }

    Rectangle {
        anchors.fill: parent
        color: "transparent"
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: Math.max(510, root.width * 0.47)

            color: "#DDF2EBD9"
            border.width: 1
            border.color: "#80D6CFBE"

            Rectangle {
                width: 270
                height: 270
                radius: 135
                color: "#32718A63"
                anchors.left: parent.left
                anchors.leftMargin: -90
                anchors.top: parent.top
                anchors.topMargin: -70
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.leftMargin: 54
                anchors.rightMargin: 46
                anchors.topMargin: 36
                anchors.bottomMargin: 34
                spacing: 0

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Image {
                        Layout.preferredWidth: 46
                        Layout.preferredHeight: 46
                        source: "qrc:/Resource/Images/logo_libr_ai_nexus.svg"
                        fillMode: Image.PreserveAspectFit
                        mipmap: true
                    }

                    ColumnLayout {
                        spacing: 0
                        Text {
                            text: "LibrAI Nexus"
                            color: "#384238"
                            font.pixelSize: 21
                            font.weight: Font.Bold
                        }
                        Text {
                            text: "智慧图书管理与阅读社区平台"
                            color: "#667064"
                            font.pixelSize: 12
                        }
                    }

                    Item { Layout.fillWidth: true }
                }

                Item { Layout.fillHeight: true }

                Text {
                    Layout.maximumWidth: 470
                    text: "让每一次借阅，\n都成为知识旅程的起点。"
                    color: "#384238"
                    font.pixelSize: 32
                    font.weight: Font.Bold
                    lineHeight: 1.18
                }

                Text {
                    Layout.topMargin: 14
                    Layout.maximumWidth: 450
                    text: "统一管理馆藏、借阅、读者与阅读交流，构建清晰、高效、可扩展的校园图书服务体验。"
                    color: "#667064"
                    font.pixelSize: 14
                    wrapMode: Text.Wrap
                    lineHeight: 1.55
                }

                Image {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 8
                    Layout.preferredWidth: Math.min(440, root.width * 0.37)
                    Layout.preferredHeight: Math.min(330, root.height * 0.38)
                    source: "qrc:/Resource/Images/login_library_illustration.png"
                    fillMode: Image.PreserveAspectFit
                    mipmap: true
                }

                Item { Layout.fillHeight: true }

                RowLayout {
                    spacing: 18
                    Text {
                        text: "Qt Quick + C++"
                        color: "#8A9386"
                        font.pixelSize: 12
                    }
                    Rectangle { width: 4; height: 4; radius: 2; color: "#8A9386" }
                    Text {
                        text: "MySQL 数据持久化"
                        color: "#8A9386"
                        font.pixelSize: 12
                    }
                    Rectangle { width: 4; height: 4; radius: 2; color: "#8A9386" }
                    Text {
                        text: "AI Agent Ready"
                        color: "#8A9386"
                        font.pixelSize: 12
                    }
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
                    implicitHeight: Math.max(parent.height, formColumn.implicitHeight + 100)

                    ColumnLayout {
                        id: formColumn
                        width: Math.min(420, parent.width - 90)
                        anchors.centerIn: parent
                        spacing: 0

                        RowLayout {
                            Layout.fillWidth: true

                            ColumnLayout {
                                spacing: 4
                                Text {
                                    text: "欢迎回来"
                                    color: "#384238"
                                    font.pixelSize: 30
                                    font.weight: Font.Bold
                                }
                                Text {
                                    text: "登录后继续你的阅读与管理工作"
                                    color: "#667064"
                                    font.pixelSize: 14
                                }
                            }

                            Item { Layout.fillWidth: true }

                            StatusBadge {
                                text: DatabaseManager.connected ? "数据库已连接" : "数据库未连接"
                                status: DatabaseManager.connected ? "success" : "danger"
                            }
                        }

                        Text {
                            Layout.topMargin: 34
                            text: "账号"
                            color: "#667064"
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                        }

                        AppTextField {
                            id: accountField
                            Layout.fillWidth: true
                            Layout.topMargin: 8
                            placeholderText: "请输入学号或管理员账号"
                            iconSource: "qrc:/Resource/Icons/icon_account.svg"
                            text: SettingsManager.rememberAccount ? SettingsManager.rememberedAccount : ""
                            errorText: accountError.text
                            onAccepted: passwordField.focusInput()
                        }

                        Text { id: accountError; visible: false }

                        Text {
                            Layout.topMargin: 18
                            text: "密码"
                            color: "#667064"
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                        }

                        PasswordField {
                            id: passwordField
                            Layout.fillWidth: true
                            Layout.topMargin: 8
                            placeholderText: "请输入登录密码"
                            errorText: passwordError.text
                            onAccepted: root.submitLogin()
                        }

                        Text { id: passwordError; visible: false }

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.topMargin: 13

                            CheckBoxRow {
                                id: rememberCheck
                                label: "记住账号"
                                checked: SettingsManager.rememberAccount
                            }

                            Item { Layout.fillWidth: true }

                            Button {
                                id: databaseSettingsButton
                                flat: true
                                text: "数据库设置"
                                onClicked: databaseDialog.open()
                                contentItem: Text {
                                    text: databaseSettingsButton.text
                                    color: "#718A63"
                                    font.pixelSize: 13
                                    font.weight: Font.DemiBold
                                    horizontalAlignment: Text.AlignRight
                                }
                                background: null
                            }
                        }

                        AppButton {
                            Layout.fillWidth: true
                            Layout.topMargin: 24
                            text: "登录系统"
                            backgroundColor: "#718A63"
                            pressedColor: "#526947"
                            textColor: "#FFFFFF"
                            borderColor: "#526947"
                            borderWidth: 1
                            loading: AuthService.busy
                            onClicked: root.submitLogin()
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.topMargin: 26
                            spacing: 12
                            Rectangle { Layout.fillWidth: true; height: 1; color: "#E5DFD2" }
                            Text {
                                text: "还没有读者账号？"
                                color: "#8A9386"
                                font.pixelSize: 12
                            }
                            Rectangle { Layout.fillWidth: true; height: 1; color: "#E5DFD2" }
                        }

                        AppButton {
                            Layout.fillWidth: true
                            Layout.topMargin: 16
                            text: "注册读者账号"
                            backgroundColor: "#FFF8F4EA"
                            pressedColor: "#D8E4CE"
                            textColor: "#526947"
                            borderColor: "#718A63"
                            borderWidth: 1
                            onClicked: root.navigateToRegister()
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.topMargin: 22
                            implicitHeight: demoColumn.implicitHeight + 24
                            radius: 12
                            color: "#EEF3EFE6"
                            border.width: 1
                            border.color: "#D8D2C3"

                            ColumnLayout {
                                id: demoColumn
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.verticalCenter: parent.verticalCenter
                                anchors.leftMargin: 14
                                anchors.rightMargin: 14
                                spacing: 5

                                Text {
                                    text: "初始化 SQL 后可使用测试账号"
                                    color: "#667064"
                                    font.pixelSize: 12
                                    font.weight: Font.DemiBold
                                }
                                Text {
                                    text: "管理员：admin / Admin@123    读者：reader / Reader@123"
                                    color: "#8A9386"
                                    font.pixelSize: 12
                                    wrapMode: Text.Wrap
                                    Layout.fillWidth: true
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    DatabaseSettingsDialog {
        id: databaseDialog
        onFeedback: function(message, kind) {
            root.feedback(message, kind)
        }
    }
}
