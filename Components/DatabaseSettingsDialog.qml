import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import LibrAI_Nexus

Dialog {
    id: root

    signal feedback(string message, string kind)

    parent: Overlay.overlay
    modal: true
    focus: true
    width: parent ? Math.min(640, parent.width - 40) : 640
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    padding: 0
    closePolicy: Popup.CloseOnEscape

    onOpened: {
        hostField.text = DatabaseManager.host
        portField.text = String(DatabaseManager.port)
        databaseField.text = DatabaseManager.databaseName
        userField.text = DatabaseManager.userName
        passwordField.text = ""
    }

    background: Rectangle {
        radius: 18
        color: "#F4FFFDF7"
        border.width: 1
        border.color: "#D8D2C3"
    }

    contentItem: ColumnLayout {
        id: contentColumn
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 24
            Layout.rightMargin: 16
            Layout.topMargin: 20
            Layout.bottomMargin: 18
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                spacing: 3

                Text {
                    Layout.fillWidth: true
                    text: "MySQL 数据库设置"
                    color: "#384238"
                    font.pixelSize: 19
                    font.weight: Font.Bold
                    elide: Text.ElideRight
                }

                Text {
                    Layout.fillWidth: true
                    text: "当前配置文件：" + DatabaseManager.configurationFilePath
                    color: "#8A9386"
                    font.pixelSize: 11
                    elide: Text.ElideMiddle
                }
            }

            Button {
                id: closeButton
                Layout.preferredWidth: 36
                Layout.preferredHeight: 36
                Layout.minimumWidth: 36
                Layout.minimumHeight: 36
                Layout.maximumWidth: 36
                Layout.maximumHeight: 36
                flat: true
                padding: 0
                onClicked: root.close()

                contentItem: Item {
                    Image {
                        anchors.centerIn: parent
                        width: 18
                        height: 18
                        source: "qrc:/Resource/Icons/icon_close.svg"
                        fillMode: Image.PreserveAspectFit
                        opacity: 0.7
                        mipmap: true
                    }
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
            Layout.minimumHeight: 1
            Layout.maximumHeight: 1
            color: "#E5DFD2"
        }

        GridLayout {
            id: formGrid
            Layout.fillWidth: true
            Layout.leftMargin: 24
            Layout.rightMargin: 24
            Layout.topMargin: 20
            columns: root.width >= 520 ? 2 : 1
            columnSpacing: 14
            rowSpacing: 14

            ColumnLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                spacing: 7

                Text {
                    text: "主机地址"
                    color: "#667064"
                    font.pixelSize: 13
                }

                AppTextField {
                    id: hostField
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    placeholderText: "127.0.0.1"
                }
            }

            ColumnLayout {
                Layout.fillWidth: formGrid.columns === 1
                Layout.minimumWidth: 0
                Layout.preferredWidth: formGrid.columns === 2 ? 150 : -1
                Layout.maximumWidth: formGrid.columns === 2 ? 170 : root.width
                spacing: 7

                Text {
                    text: "端口"
                    color: "#667064"
                    font.pixelSize: 13
                }

                AppTextField {
                    id: portField
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    placeholderText: "3306"
                    validator: IntValidator { bottom: 1; top: 65535 }
                    inputMethodHints: Qt.ImhDigitsOnly
                }
            }

            ColumnLayout {
                Layout.columnSpan: formGrid.columns
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                spacing: 7

                Text {
                    text: "数据库名称"
                    color: "#667064"
                    font.pixelSize: 13
                }

                AppTextField {
                    id: databaseField
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    placeholderText: "librai_nexus"
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                spacing: 7

                Text {
                    text: "用户名"
                    color: "#667064"
                    font.pixelSize: 13
                }

                AppTextField {
                    id: userField
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    placeholderText: "root"
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                spacing: 7

                Text {
                    text: "密码"
                    color: "#667064"
                    font.pixelSize: 13
                }

                PasswordField {
                    id: passwordField
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    placeholderText: "留空则保留已保存密码"
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: 20
            Layout.preferredHeight: 1
            Layout.minimumHeight: 1
            Layout.maximumHeight: 1
            color: "#E5DFD2"
        }

        GridLayout {
            id: footerGrid
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 20
            Layout.topMargin: 20
            Layout.bottomMargin: 20
            columns: root.width >= 500 ? 4 : 2
            columnSpacing: 12
            rowSpacing: 12

            StatusBadge {
                Layout.columnSpan: footerGrid.columns === 2 ? 2 : 1
                Layout.minimumWidth: 0
                text: DatabaseManager.driverAvailable ? "QMYSQL 驱动可用" : "缺少 QMYSQL 驱动"
                status: DatabaseManager.driverAvailable ? "success" : "danger"
            }

            Item {
                visible: footerGrid.columns === 4
                Layout.fillWidth: true
                Layout.minimumWidth: 0
            }

            AppButton {
                Layout.fillWidth: footerGrid.columns === 2
                Layout.preferredWidth: 112
                Layout.minimumWidth: 0
                Layout.maximumWidth: footerGrid.columns === 2 ? root.width : 112
                text: "取消"
                backgroundColor: "#FFF8F4EA"
                pressedColor: "#D8E4CE"
                textColor: "#526947"
                borderColor: "#718A63"
                borderWidth: 1
                onClicked: root.close()
            }

            AppButton {
                Layout.fillWidth: footerGrid.columns === 2
                Layout.preferredWidth: 128
                Layout.minimumWidth: 0
                Layout.maximumWidth: footerGrid.columns === 2 ? root.width : 128
                text: "保存并连接"
                backgroundColor: "#718A63"
                pressedColor: "#526947"
                textColor: "#FFFFFF"
                borderColor: "#526947"
                borderWidth: 1
                loading: DatabaseManager.busy
                onClicked: {
                    const saved = DatabaseManager.saveConfiguration(
                                      hostField.text,
                                      Number(portField.text),
                                      databaseField.text,
                                      userField.text,
                                      passwordField.text)
                    if (!saved) {
                        root.feedback(DatabaseManager.lastError, "danger")
                        return
                    }
                    const connected = DatabaseManager.connectToDatabase()
                    if (connected) {
                        root.feedback("数据库配置已保存，连接成功。", "success")
                        root.close()
                    } else {
                        root.feedback("配置已保存，但连接失败：" + DatabaseManager.lastError, "danger")
                    }
                }
            }
        }
    }
}
