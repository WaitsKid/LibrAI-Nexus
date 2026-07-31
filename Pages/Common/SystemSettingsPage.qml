import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    signal feedback(string message, string kind)

    readonly property var readerPages: [
        { "name": "首页", "value": "home" },
        { "name": "图书中心", "value": "books" },
        { "name": "我的借阅", "value": "myBorrows" },
        { "name": "阅读社区", "value": "community" },
        { "name": "消息通知", "value": "notifications" },
        { "name": "个人中心", "value": "profile" },
        { "name": "系统设置", "value": "settings" }
    ]

    readonly property var adminPages: [
        { "name": "管理概览", "value": "overview" },
        { "name": "图书管理", "value": "bookManage" },
        { "name": "借阅审核", "value": "borrowAudit" },
        { "name": "读者管理", "value": "userManage" },
        { "name": "分类管理", "value": "categoryManage" },
        { "name": "社区管理", "value": "communityManage" },
        { "name": "系统设置", "value": "settings" }
    ]

    function setComboValue(combo, value) {
        for (let i = 0; i < combo.count; ++i) {
            if (String(combo.valueAt(i)) === String(value)) {
                combo.currentIndex = i
                return
            }
        }
        combo.currentIndex = 0
    }

    function loadPreferences() {
        setComboValue(scaleCombo, SettingsManager.interfaceScale)
        setComboValue(defaultPageCombo,
                      SessionManager.admin
                      ? SettingsManager.defaultAdminPage
                      : SettingsManager.defaultReaderPage)
        animationCheck.checked = SettingsManager.animationsEnabled
        rememberCheck.checked = SettingsManager.rememberAccount
    }

    function savePreferences() {
        SettingsManager.setInterfaceScale(Number(scaleCombo.currentValue || 1.0))
        SettingsManager.setAnimationsEnabled(animationCheck.checked)
        SettingsManager.setDefaultPage(String(defaultPageCombo.currentValue ||
                                              (SessionManager.admin ? "overview" : "home")),
                                       SessionManager.admin)
        SettingsManager.saveLoginPreference(SessionManager.account, rememberCheck.checked)
        root.feedback("本地偏好已保存。", "success")
    }

    Component.onCompleted: loadPreferences()

    Connections {
        target: SettingsManager

        function onActionSucceeded(message) {
            root.feedback(message, "success")
        }

        function onActionFailed(message) {
            root.feedback(message, "danger")
        }
    }

    Connections {
        target: ProfileService

        function onActionSucceeded(message) {
            if (passwordDialog.opened)
                passwordDialog.close()
            root.feedback(message, "success")
        }

        function onActionFailed(message) {
            root.feedback(message, "danger")
        }
    }

    Connections {
        target: DatabaseManager

        function onConnectionSucceeded() {
            root.feedback("数据库重新连接成功。", "success")
        }

        function onConnectionFailed(message) {
            root.feedback("数据库连接失败：" + message, "danger")
        }
    }

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        Item {
            width: parent.width
            implicitHeight: pageColumn.implicitHeight + 44

            ColumnLayout {
                id: pageColumn
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.leftMargin: 26
                anchors.rightMargin: 26
                anchors.topMargin: 22
                spacing: 16

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 126
                    radius: 20
                    color: "#EFFFFDF7"
                    border.width: 1
                    border.color: "#D8D2C3"
                    clip: true

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 20
                        spacing: 16

                        Rectangle {
                            Layout.preferredWidth: 64
                            Layout.preferredHeight: 64
                            radius: 18
                            color: "#E3ECD9"

                            Image {
                                anchors.centerIn: parent
                                width: 32
                                height: 32
                                source: "qrc:/Resource/Icons/icon_settings.svg"
                                fillMode: Image.PreserveAspectFit
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            spacing: 4

                            Text {
                                Layout.fillWidth: true
                                text: "系统设置"
                                color: "#384238"
                                font.pixelSize: 22
                                font.weight: Font.Bold
                                elide: Text.ElideRight
                            }

                            Text {
                                Layout.fillWidth: true
                                text: "本地偏好由 QSettings 保存；数据库信息仅展示连接参数，不显示密码"
                                color: "#788276"
                                font.pixelSize: 13
                                elide: Text.ElideRight
                            }
                        }

                        StatusBadge {
                            text: DatabaseManager.connected ? "MySQL 已连接" : "MySQL 已断开"
                            status: DatabaseManager.connected ? "success" : "danger"
                        }
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    columns: root.width >= 1080 ? 2 : 1
                    columnSpacing: 14
                    rowSpacing: 14

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 326
                        Layout.minimumWidth: 0
                        radius: 18
                        color: "#EFFFFDF7"
                        border.width: 1
                        border.color: "#D8D2C3"
                        clip: true

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 20
                            spacing: 12

                            RowLayout {
                                Layout.fillWidth: true
                                Image {
                                    Layout.preferredWidth: 24
                                    Layout.preferredHeight: 24
                                    source: "qrc:/Resource/Icons/icon_statistics.svg"
                                    fillMode: Image.PreserveAspectFit
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 1
                                    Text {
                                        text: "界面与体验"
                                        color: "#384238"
                                        font.pixelSize: 17
                                        font.weight: Font.Bold
                                    }
                                    Text {
                                        text: "不启用深浅主题切换，仅保留缩放和动画偏好"
                                        color: "#8A9386"
                                        font.pixelSize: 11
                                    }
                                }
                            }

                            Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: "#E5DFD2" }

                            RowLayout {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 58
                                spacing: 14

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 0
                                    spacing: 2
                                    Text {
                                        text: "界面缩放"
                                        color: "#435043"
                                        font.pixelSize: 14
                                        font.weight: Font.DemiBold
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: "改变登录后工作台的整体显示比例"
                                        color: "#8A9386"
                                        font.pixelSize: 11
                                        elide: Text.ElideRight
                                    }
                                }

                                AppComboBox {
                                    id: scaleCombo
                                    Layout.preferredWidth: 150
                                    model: [
                                        { "name": "90%", "value": 0.9 },
                                        { "name": "100%", "value": 1.0 },
                                        { "name": "110%", "value": 1.1 },
                                        { "name": "120%", "value": 1.2 }
                                    ]
                                    textRole: "name"
                                    valueRole: "value"
                                }
                            }

                            Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: "#EEE8DA" }

                            RowLayout {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 58
                                spacing: 14

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 0
                                    spacing: 2
                                    Text {
                                        text: "界面动画"
                                        color: "#435043"
                                        font.pixelSize: 14
                                        font.weight: Font.DemiBold
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: "关闭后 Toast 和登录页切换会立即完成"
                                        color: "#8A9386"
                                        font.pixelSize: 11
                                        elide: Text.ElideRight
                                    }
                                }

                                CheckBoxRow {
                                    id: animationCheck
                                    label: animationCheck.checked ? "已开启" : "已关闭"
                                }
                            }

                            Item { Layout.fillHeight: true }

                            AppButton {
                                Layout.alignment: Qt.AlignRight
                                text: "保存界面偏好"
                                iconSource: "qrc:/Resource/Icons/icon_success.svg"
                                onClicked: root.savePreferences()
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 326
                        Layout.minimumWidth: 0
                        radius: 18
                        color: "#EFFFFDF7"
                        border.width: 1
                        border.color: "#D8D2C3"
                        clip: true

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 20
                            spacing: 12

                            RowLayout {
                                Layout.fillWidth: true
                                Image {
                                    Layout.preferredWidth: 24
                                    Layout.preferredHeight: 24
                                    source: "qrc:/Resource/Icons/icon_home.svg"
                                    fillMode: Image.PreserveAspectFit
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 1
                                    Text {
                                        text: "启动与登录"
                                        color: "#384238"
                                        font.pixelSize: 17
                                        font.weight: Font.Bold
                                    }
                                    Text {
                                        text: "设置下次登录后默认进入的页面"
                                        color: "#8A9386"
                                        font.pixelSize: 11
                                    }
                                }
                            }

                            Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: "#E5DFD2" }

                            RowLayout {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 58
                                spacing: 14

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 0
                                    spacing: 2
                                    Text {
                                        text: "默认进入页面"
                                        color: "#435043"
                                        font.pixelSize: 14
                                        font.weight: Font.DemiBold
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: "当前角色：" + (SessionManager.admin ? "管理员" : "普通读者")
                                        color: "#8A9386"
                                        font.pixelSize: 11
                                        elide: Text.ElideRight
                                    }
                                }

                                AppComboBox {
                                    id: defaultPageCombo
                                    Layout.preferredWidth: 170
                                    model: SessionManager.admin ? root.adminPages : root.readerPages
                                    textRole: "name"
                                    valueRole: "value"
                                }
                            }

                            Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: "#EEE8DA" }

                            RowLayout {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 58
                                spacing: 14

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 0
                                    spacing: 2
                                    Text {
                                        text: "记住账号"
                                        color: "#435043"
                                        font.pixelSize: 14
                                        font.weight: Font.DemiBold
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: "只保存账号，不在本地保存登录密码"
                                        color: "#8A9386"
                                        font.pixelSize: 11
                                        elide: Text.ElideRight
                                    }
                                }

                                CheckBoxRow {
                                    id: rememberCheck
                                    label: rememberCheck.checked ? "已记住" : "不记住"
                                }
                            }

                            Item { Layout.fillHeight: true }

                            AppButton {
                                Layout.alignment: Qt.AlignRight
                                text: "保存启动偏好"
                                iconSource: "qrc:/Resource/Icons/icon_success.svg"
                                onClicked: root.savePreferences()
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 300
                    radius: 18
                    color: "#EFFFFDF7"
                    border.width: 1
                    border.color: "#D8D2C3"
                    clip: true

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 20
                        spacing: 12

                        RowLayout {
                            Layout.fillWidth: true
                            Image {
                                Layout.preferredWidth: 24
                                Layout.preferredHeight: 24
                                source: "qrc:/Resource/Icons/icon_info.svg"
                                fillMode: Image.PreserveAspectFit
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1
                                Text {
                                    text: "数据库连接信息"
                                    color: "#384238"
                                    font.pixelSize: 17
                                    font.weight: Font.Bold
                                }
                                Text {
                                    text: "不会展示或回填数据库密码"
                                    color: "#8A9386"
                                    font.pixelSize: 11
                                }
                            }
                            StatusBadge {
                                text: DatabaseManager.connected ? "连接正常" : "连接异常"
                                status: DatabaseManager.connected ? "success" : "danger"
                            }
                        }

                        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: "#E5DFD2" }

                        GridLayout {
                            Layout.fillWidth: true
                            columns: root.width >= 1060 ? 4 : 2
                            columnSpacing: 12
                            rowSpacing: 10

                            Repeater {
                                model: [
                                    { "label": "主机", "value": DatabaseManager.host },
                                    { "label": "端口", "value": String(DatabaseManager.port) },
                                    { "label": "数据库", "value": DatabaseManager.databaseName },
                                    { "label": "用户名", "value": DatabaseManager.userName }
                                ]

                                Rectangle {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 72
                                    Layout.minimumWidth: 0
                                    radius: 12
                                    color: "#EEF3EFE6"
                                    clip: true

                                    ColumnLayout {
                                        anchors.fill: parent
                                        anchors.margins: 12
                                        spacing: 3
                                        Text {
                                            text: modelData.label
                                            color: "#8A9386"
                                            font.pixelSize: 11
                                        }
                                        Text {
                                            Layout.fillWidth: true
                                            text: String(modelData.value || "--")
                                            color: "#435043"
                                            font.pixelSize: 13
                                            font.weight: Font.DemiBold
                                            elide: Text.ElideMiddle
                                        }
                                    }
                                }
                            }
                        }

                        Text {
                            Layout.fillWidth: true
                            text: "配置文件：" + DatabaseManager.configurationFilePath
                            color: "#8A9386"
                            font.pixelSize: 11
                            elide: Text.ElideMiddle
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10
                            Item { Layout.fillWidth: true }

                            AppButton {
                                text: "重新连接"
                                iconSource: "qrc:/Resource/Icons/icon_refresh.svg"
                                loading: DatabaseManager.busy
                                backgroundColor: "#FFF8F4EA"
                                pressedColor: "#E3ECD9"
                                textColor: "#526947"
                                borderColor: "#A6B89A"
                                borderWidth: 1
                                onClicked: DatabaseManager.connectToDatabase()
                            }

                            AppButton {
                                visible: SessionManager.admin
                                text: "修改连接"
                                iconSource: "qrc:/Resource/Icons/icon_edit.svg"
                                onClicked: databaseDialog.open()
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 164
                    radius: 18
                    color: "#EFFFFDF7"
                    border.width: 1
                    border.color: "#D8D2C3"
                    clip: true

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 20
                        spacing: 18

                        Rectangle {
                            Layout.preferredWidth: 58
                            Layout.preferredHeight: 58
                            radius: 17
                            color: "#E8EFF5"
                            Image {
                                anchors.centerIn: parent
                                width: 28
                                height: 28
                                source: "qrc:/Resource/Icons/icon_password.svg"
                                fillMode: Image.PreserveAspectFit
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            spacing: 4
                            Text {
                                text: "账号安全"
                                color: "#384238"
                                font.pixelSize: 17
                                font.weight: Font.Bold
                            }
                            Text {
                                Layout.fillWidth: true
                                text: "修改密码需要同时验证当前密码和账号绑定邮箱验证码"
                                color: "#788276"
                                font.pixelSize: 12
                                elide: Text.ElideRight
                            }
                            Text {
                                Layout.fillWidth: true
                                text: "邮箱验证码有效期 10 分钟，错误次数过多后必须重新获取"
                                color: "#8A9386"
                                font.pixelSize: 11
                                elide: Text.ElideRight
                            }
                        }

                        StatusBadge {
                            text: EmailVerificationService.configured ? "邮箱服务就绪" : "邮箱未配置"
                            status: EmailVerificationService.configured ? "success" : "warning"
                        }

                        AppButton {
                            text: "修改密码"
                            iconSource: "qrc:/Resource/Icons/icon_password.svg"
                            onClicked: passwordDialog.openDialog()
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 178
                    radius: 18
                    color: "#EFFFFDF7"
                    border.width: 1
                    border.color: "#D8D2C3"
                    clip: true

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 20
                        spacing: 18

                        Rectangle {
                            Layout.preferredWidth: 58
                            Layout.preferredHeight: 58
                            radius: 17
                            color: "#F4E6E2"
                            Image {
                                anchors.centerIn: parent
                                width: 28
                                height: 28
                                source: "qrc:/Resource/Icons/icon_delete.svg"
                                fillMode: Image.PreserveAspectFit
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            spacing: 4
                            Text {
                                text: "清除本地缓存"
                                color: "#384238"
                                font.pixelSize: 17
                                font.weight: Font.Bold
                            }
                            Text {
                                Layout.fillWidth: true
                                text: "缓存目录：" + SettingsManager.cachePath
                                color: "#8A9386"
                                font.pixelSize: 11
                                elide: Text.ElideMiddle
                            }
                            Text {
                                Layout.fillWidth: true
                                text: "不会删除 MySQL 数据、数据库配置和 QSettings 偏好"
                                color: "#788276"
                                font.pixelSize: 12
                                elide: Text.ElideRight
                            }
                        }

                        AppButton {
                            text: "清除缓存"
                            iconSource: "qrc:/Resource/Icons/icon_delete.svg"
                            backgroundColor: "#C75A55"
                            pressedColor: "#A64743"
                            textColor: "#FFFFFF"
                            borderColor: "#A64743"
                            borderWidth: 1
                            onClicked: clearCacheConfirm.open()
                        }
                    }
                }

                Item { Layout.preferredHeight: 1 }
            }
        }
    }

    ConfirmActionPopup {
        id: clearCacheConfirm
        titleText: "确认清除本地缓存"
        messageText: "将删除程序缓存目录中的临时文件。账号偏好、数据库配置和 MySQL 数据不会被删除。"
        confirmText: "清除缓存"
        destructive: true
        onConfirmed: SettingsManager.clearLocalCache()
    }

    PasswordChangeDialog {
        id: passwordDialog
        onFeedback: function(message, kind) { root.feedback(message, kind) }
        onSubmitRequested: function(currentPassword, newPassword, confirmPassword, emailCode) {
            ProfileService.changePassword(currentPassword, newPassword, confirmPassword, emailCode)
        }
    }

    DatabaseSettingsDialog {
        id: databaseDialog
        onFeedback: function(message, kind) {
            root.feedback(message, kind)
        }
    }
}
