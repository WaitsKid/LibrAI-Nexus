import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root

    signal navigateTo(string pageKey)

    readonly property var summary: DashboardService.adminSummary
    readonly property var categoryStats: DashboardService.categoryStats
    readonly property var pendingAudits: DashboardService.pendingAudits

    function summaryValue(key, fallbackValue) {
        const value = summary ? summary[key] : undefined
        return value === undefined || value === null ? fallbackValue : value
    }

    function refreshDashboard() {
        DashboardService.refreshAdminDashboard()
    }

    function requestStatusText(status) {
        if (status === "pending")
            return "借阅申请"
        if (status === "return_pending")
            return "归还确认"
        if (status === "renew_pending")
            return "续借申请"
        return "待处理"
    }

    background: Rectangle { color: "transparent" }

    Component.onCompleted: refreshDashboard()

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

        Item {
            width: parent.width
            implicitHeight: adminContent.implicitHeight + 58

            ColumnLayout {
                id: adminContent
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.leftMargin: 30
                anchors.rightMargin: 30
                anchors.topMargin: 26
                spacing: 20

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 126
                    Layout.minimumHeight: 126
                    Layout.maximumHeight: 126
                    radius: 20
                    color: "#F4FFFDF7"
                    border.width: 1
                    border.color: "#D8D2C3"
                    clip: true

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 24
                        anchors.rightMargin: 20
                        anchors.topMargin: 18
                        anchors.bottomMargin: 18
                        spacing: 18

                        Rectangle {
                            Layout.preferredWidth: 58
                            Layout.preferredHeight: 58
                            radius: 16
                            color: "#E3ECD9"

                            Image {
                                anchors.centerIn: parent
                                width: 31
                                height: 31
                                source: "qrc:/Resource/Icons/icon_admin_overview.svg"
                                fillMode: Image.PreserveAspectFit
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            spacing: 4

                            Text {
                                Layout.fillWidth: true
                                text: "欢迎回来，" + SessionManager.name
                                color: "#384238"
                                font.pixelSize: 24
                                font.weight: Font.Bold
                                elide: Text.ElideRight
                            }

                            Text {
                                Layout.fillWidth: true
                                text: Number(root.summaryValue("pendingAudits", 0)) > 0
                                      ? "当前有 " + root.summaryValue("pendingAudits", 0) + " 条借阅业务等待处理，建议优先完成审核。"
                                      : "当前没有待审核事项，馆藏、读者和借阅状态均已从 MySQL 实时汇总。"
                                color: "#667064"
                                font.pixelSize: 13
                                wrapMode: Text.Wrap
                                maximumLineCount: 2
                                elide: Text.ElideRight
                            }

                            Text {
                                Layout.fillWidth: true
                                text: DashboardService.lastUpdatedText.length > 0
                                      ? "最近刷新：" + DashboardService.lastUpdatedText
                                      : "等待首次加载"
                                color: "#8A9386"
                                font.pixelSize: 11
                                elide: Text.ElideRight
                            }
                        }

                        AppButton {
                            text: "处理借阅申请"
                            backgroundColor: "#718A63"
                            pressedColor: "#526947"
                            textColor: "#FFFFFF"
                            borderColor: "#526947"
                            borderWidth: 1
                            iconSource: "qrc:/Resource/Icons/icon_borrow_audit.svg"
                            onClicked: root.navigateTo("borrowAudit")
                        }

                        AppButton {
                            text: DashboardService.busy ? "刷新中" : "刷新数据"
                            enabled: !DashboardService.busy
                            backgroundColor: "#FFF8F4EA"
                            pressedColor: "#D8E4CE"
                            textColor: "#526947"
                            borderColor: "#718A63"
                            borderWidth: 1
                            iconSource: "qrc:/Resource/Icons/icon_refresh.svg"
                            onClicked: root.refreshDashboard()
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: DashboardService.lastError.length > 0 ? 48 : 0
                    Layout.minimumHeight: DashboardService.lastError.length > 0 ? 48 : 0
                    Layout.maximumHeight: DashboardService.lastError.length > 0 ? 48 : 0
                    visible: DashboardService.lastError.length > 0
                    radius: 12
                    color: "#F8E5E2"
                    border.width: 1
                    border.color: "#E6B8B4"
                    clip: true

                    Text {
                        anchors.fill: parent
                        anchors.leftMargin: 16
                        anchors.rightMargin: 16
                        verticalAlignment: Text.AlignVCenter
                        text: DashboardService.lastError
                        color: "#A94C48"
                        font.pixelSize: 12
                        elide: Text.ElideRight
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 132
                    Layout.minimumHeight: 132
                    Layout.maximumHeight: 132
                    spacing: 14

                    StatCard {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumWidth: 0
                        title: "图书种类"
                        value: String(root.summaryValue("bookTypes", 0))
                        subtitle: "当前未删除馆藏记录"
                        iconSource: "qrc:/Resource/Icons/icon_books.svg"
                        accentColor: "#718A63"
                    }

                    StatCard {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumWidth: 0
                        title: "馆藏总量"
                        value: String(root.summaryValue("totalInventory", 0))
                        subtitle: "可借 " + root.summaryValue("availableInventory", 0) + " 本"
                        iconSource: "qrc:/Resource/Icons/icon_book_manage.svg"
                        accentColor: "#6689A6"
                    }

                    StatCard {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumWidth: 0
                        title: "待审核事项"
                        value: String(root.summaryValue("pendingAudits", 0))
                        subtitle: "借阅、归还与续借申请"
                        iconSource: "qrc:/Resource/Icons/icon_borrow_audit.svg"
                        accentColor: "#B87935"
                    }

                    StatCard {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumWidth: 0
                        title: "注册读者"
                        value: String(root.summaryValue("registeredReaders", 0))
                        subtitle: "正常账号 " + root.summaryValue("activeReaders", 0) + " 个"
                        iconSource: "qrc:/Resource/Icons/icon_user_manage.svg"
                        accentColor: "#4E8A62"
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 344
                    Layout.minimumHeight: 344
                    Layout.maximumHeight: 344
                    spacing: 18

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumWidth: 0
                        radius: 18
                        color: "#F4FFFDF7"
                        border.width: 1
                        border.color: "#D8D2C3"
                        clip: true

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 20
                            spacing: 13

                            RowLayout {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 34

                                Text {
                                    text: "馆藏分类结构"
                                    color: "#384238"
                                    font.pixelSize: 18
                                    font.weight: Font.Bold
                                }

                                Item { Layout.fillWidth: true }

                                StatusBadge {
                                    text: root.summaryValue("categoryCount", 0) + " 个分类"
                                    status: "info"
                                }
                            }

                            Item {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                Layout.minimumHeight: 0

                                ListView {
                                    id: categoryList
                                    anchors.fill: parent
                                    visible: root.categoryStats.length > 0
                                    model: root.categoryStats
                                    spacing: 8
                                    clip: true
                                    boundsBehavior: Flickable.StopAtBounds
                                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                                    delegate: Item {
                                        required property var modelData
                                        width: categoryList.width
                                        height: 40

                                        ColumnLayout {
                                            anchors.fill: parent
                                            spacing: 5

                                            RowLayout {
                                                Layout.fillWidth: true
                                                Layout.minimumWidth: 0

                                                Text {
                                                    Layout.fillWidth: true
                                                    Layout.minimumWidth: 0
                                                    text: modelData.name || "未命名分类"
                                                    color: "#667064"
                                                    font.pixelSize: 12
                                                    elide: Text.ElideRight
                                                }

                                                Text {
                                                    text: (modelData.bookTypes || 0) + " 种 / " + (modelData.totalCount || 0) + " 本"
                                                    color: "#8A9386"
                                                    font.pixelSize: 11
                                                }
                                            }

                                            Rectangle {
                                                Layout.fillWidth: true
                                                Layout.preferredHeight: 8
                                                Layout.minimumHeight: 8
                                                Layout.maximumHeight: 8
                                                radius: 4
                                                color: "#EEF3EFE6"
                                                clip: true

                                                Rectangle {
                                                    width: Number(modelData.totalCount || 0) > 0
                                                           ? Math.max(8, parent.width * Number(modelData.ratio || 0))
                                                           : 0
                                                    height: parent.height
                                                    radius: 4
                                                    color: "#718A63"
                                                }
                                            }
                                        }
                                    }
                                }

                                Text {
                                    anchors.centerIn: parent
                                    visible: root.categoryStats.length === 0
                                    text: "暂无分类统计数据"
                                    color: "#8A9386"
                                    font.pixelSize: 12
                                }
                            }

                            AppButton {
                                Layout.fillWidth: true
                                text: "进入分类管理"
                                backgroundColor: "#FFF8F4EA"
                                pressedColor: "#D8E4CE"
                                textColor: "#526947"
                                borderColor: "#718A63"
                                borderWidth: 1
                                iconSource: "qrc:/Resource/Icons/icon_category_manage.svg"
                                onClicked: root.navigateTo("categoryManage")
                            }
                        }
                    }

                    Rectangle {
                        Layout.preferredWidth: 350
                        Layout.minimumWidth: 320
                        Layout.fillHeight: true
                        radius: 18
                        color: "#F4FFFDF7"
                        border.width: 1
                        border.color: "#D8D2C3"
                        clip: true

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 20
                            spacing: 8

                            Text {
                                text: "运营状态"
                                color: "#384238"
                                font.pixelSize: 18
                                font.weight: Font.Bold
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 64
                                Layout.minimumHeight: 64
                                Layout.maximumHeight: 64
                                radius: 12
                                color: DatabaseManager.connected ? "#E5F1E7" : "#F8E5E2"
                                clip: true

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.margins: 13
                                    spacing: 10

                                    Image {
                                        Layout.preferredWidth: 27
                                        Layout.preferredHeight: 27
                                        source: DatabaseManager.connected
                                                ? "qrc:/Resource/Icons/icon_success.svg"
                                                : "qrc:/Resource/Icons/icon_error.svg"
                                        fillMode: Image.PreserveAspectFit
                                    }

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        Layout.minimumWidth: 0
                                        spacing: 1

                                        Text {
                                            Layout.fillWidth: true
                                            text: DatabaseManager.connected ? "MySQL 连接正常" : "MySQL 连接异常"
                                            color: "#384238"
                                            font.pixelSize: 13
                                            font.weight: Font.DemiBold
                                            elide: Text.ElideRight
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            text: DatabaseManager.connectionDescription()
                                            color: "#8A9386"
                                            font.pixelSize: 10
                                            elide: Text.ElideRight
                                        }
                                    }
                                }
                            }

                            Repeater {
                                model: [
                                    { "title": "当前借阅", "value": root.summaryValue("activeBorrows", 0), "status": "info" },
                                    { "title": "逾期记录", "value": root.summaryValue("overdueBorrows", 0), "status": Number(root.summaryValue("overdueBorrows", 0)) > 0 ? "danger" : "success" },
                                    { "title": "下架图书", "value": root.summaryValue("offlineBooks", 0), "status": Number(root.summaryValue("offlineBooks", 0)) > 0 ? "warning" : "success" },
                                    { "title": "黑名单读者", "value": root.summaryValue("blacklistedReaders", 0), "status": Number(root.summaryValue("blacklistedReaders", 0)) > 0 ? "danger" : "success" }
                                ]

                                RowLayout {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 24
                                    Layout.minimumHeight: 24
                                    Layout.maximumHeight: 24

                                    Rectangle {
                                        Layout.preferredWidth: 8
                                        Layout.preferredHeight: 8
                                        radius: 4
                                        color: modelData.status === "danger" ? "#C75A55"
                                             : modelData.status === "warning" ? "#B87935"
                                             : modelData.status === "success" ? "#4E8A62"
                                             : "#6689A6"
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        text: modelData.title
                                        color: "#667064"
                                        font.pixelSize: 12
                                        elide: Text.ElideRight
                                    }

                                    Text {
                                        text: String(modelData.value)
                                        color: "#384238"
                                        font.pixelSize: 12
                                        font.weight: Font.DemiBold
                                    }
                                }
                            }

                            Item { Layout.fillHeight: true }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                AppButton {
                                    Layout.fillWidth: true
                                    text: "图书管理"
                                    backgroundColor: "#FFF8F4EA"
                                    pressedColor: "#D8E4CE"
                                    textColor: "#526947"
                                    borderColor: "#718A63"
                                    borderWidth: 1
                                    onClicked: root.navigateTo("bookManage")
                                }

                                AppButton {
                                    Layout.fillWidth: true
                                    text: "读者管理"
                                    backgroundColor: "#FFF8F4EA"
                                    pressedColor: "#D8E4CE"
                                    textColor: "#526947"
                                    borderColor: "#718A63"
                                    borderWidth: 1
                                    onClicked: root.navigateTo("userManage")
                                }

                                AppButton {
                                    Layout.fillWidth: true
                                    text: "数据统计"
                                    backgroundColor: "#FFF8F4EA"
                                    pressedColor: "#D8E4CE"
                                    textColor: "#526947"
                                    borderColor: "#718A63"
                                    borderWidth: 1
                                    onClicked: root.navigateTo("statistics")
                                }
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 410
                    Layout.minimumHeight: 410
                    Layout.maximumHeight: 410
                    radius: 18
                    color: "#F4FFFDF7"
                    border.width: 1
                    border.color: "#D8D2C3"
                    clip: true

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 20
                        spacing: 12

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 40

                            ColumnLayout {
                                Layout.fillWidth: true
                                Layout.minimumWidth: 0
                                spacing: 2

                                Text {
                                    Layout.fillWidth: true
                                    text: "待处理审核"
                                    color: "#384238"
                                    font.pixelSize: 18
                                    font.weight: Font.Bold
                                    elide: Text.ElideRight
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: "按提交时间排序，最多显示最早的 6 条待办"
                                    color: "#8A9386"
                                    font.pixelSize: 11
                                    elide: Text.ElideRight
                                }
                            }

                            StatusBadge {
                                text: root.summaryValue("pendingAudits", 0) + " 条待办"
                                status: Number(root.summaryValue("pendingAudits", 0)) > 0 ? "warning" : "success"
                            }

                            AppButton {
                                text: "进入审核页"
                                backgroundColor: "#718A63"
                                pressedColor: "#526947"
                                textColor: "#FFFFFF"
                                borderColor: "#526947"
                                borderWidth: 1
                                iconSource: "qrc:/Resource/Icons/icon_borrow_audit.svg"
                                onClicked: root.navigateTo("borrowAudit")
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 34
                            Layout.minimumHeight: 34
                            Layout.maximumHeight: 34
                            radius: 9
                            color: "#EEF3EFE6"

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 12
                                spacing: 10

                                Text { Layout.preferredWidth: 90; text: "申请类型"; color: "#667064"; font.pixelSize: 11; font.weight: Font.DemiBold }
                                Text { Layout.preferredWidth: 145; text: "读者"; color: "#667064"; font.pixelSize: 11; font.weight: Font.DemiBold }
                                Text { Layout.fillWidth: true; Layout.minimumWidth: 0; text: "图书"; color: "#667064"; font.pixelSize: 11; font.weight: Font.DemiBold }
                                Text { Layout.preferredWidth: 140; text: "提交时间"; color: "#667064"; font.pixelSize: 11; font.weight: Font.DemiBold }
                                Text { Layout.preferredWidth: 82; text: "状态"; color: "#667064"; font.pixelSize: 11; font.weight: Font.DemiBold; horizontalAlignment: Text.AlignRight }
                            }
                        }

                        ListView {
                            id: pendingList
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.minimumHeight: 0
                            clip: true
                            spacing: 6
                            model: root.pendingAudits
                            visible: root.pendingAudits.length > 0
                            boundsBehavior: Flickable.StopAtBounds
                            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                            delegate: Rectangle {
                                required property var modelData
                                width: pendingList.width
                                height: 48
                                radius: 9
                                color: "#FAF8F1"
                                border.width: 1
                                border.color: "#E4DED1"
                                clip: true

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 12
                                    anchors.rightMargin: 12
                                    spacing: 10

                                    Text {
                                        Layout.preferredWidth: 90
                                        text: modelData.requestType || root.requestStatusText(modelData.status)
                                        color: "#526947"
                                        font.pixelSize: 11
                                        font.weight: Font.DemiBold
                                        elide: Text.ElideRight
                                    }

                                    ColumnLayout {
                                        Layout.preferredWidth: 145
                                        Layout.minimumWidth: 0
                                        spacing: 0

                                        Text {
                                            Layout.fillWidth: true
                                            text: modelData.readerName || "-"
                                            color: "#384238"
                                            font.pixelSize: 11
                                            font.weight: Font.DemiBold
                                            elide: Text.ElideRight
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            text: modelData.readerAccount || "-"
                                            color: "#8A9386"
                                            font.pixelSize: 9
                                            elide: Text.ElideRight
                                        }
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        Layout.minimumWidth: 0
                                        text: modelData.bookTitle || "-"
                                        color: "#667064"
                                        font.pixelSize: 11
                                        elide: Text.ElideRight
                                    }

                                    Text {
                                        Layout.preferredWidth: 140
                                        text: modelData.requestTime || "-"
                                        color: "#8A9386"
                                        font.pixelSize: 10
                                        elide: Text.ElideRight
                                    }

                                    StatusBadge {
                                        Layout.preferredWidth: 82
                                        text: "待处理"
                                        status: modelData.level || "info"
                                    }
                                }
                            }
                        }

                        Item {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            visible: root.pendingAudits.length === 0

                            Column {
                                anchors.centerIn: parent
                                spacing: 8

                                Image {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    width: 72
                                    height: 72
                                    source: "qrc:/Resource/EmptyStates/empty_borrows.png"
                                    fillMode: Image.PreserveAspectFit
                                }

                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "当前没有待处理审核"
                                    color: "#8A9386"
                                    font.pixelSize: 12
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
