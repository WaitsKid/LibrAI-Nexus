import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root

    signal navigateTo(string pageKey)

    readonly property var summary: DashboardService.readerSummary
    readonly property var popularBooks: DashboardService.popularBooks
    readonly property var reminders: DashboardService.readerReminders

    function summaryValue(key, fallbackValue) {
        const value = summary ? summary[key] : undefined
        return value === undefined || value === null ? fallbackValue : value
    }

    function refreshDashboard() {
        DashboardService.refreshReaderDashboard()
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
            implicitHeight: readerContent.implicitHeight + 58

            ColumnLayout {
                id: readerContent
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.leftMargin: 30
                anchors.rightMargin: 30
                anchors.topMargin: 26
                spacing: 22

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 170
                    Layout.minimumHeight: 170
                    Layout.maximumHeight: 170
                    radius: 22
                    clip: true

                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0.0; color: "#718A63" }
                        GradientStop { position: 1.0; color: "#B8895F" }
                    }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 28
                        anchors.rightMargin: 26
                        anchors.topMargin: 22
                        anchors.bottomMargin: 22
                        spacing: 24

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            spacing: 7

                            Text {
                                Layout.fillWidth: true
                                text: "你好，" + SessionManager.name + " 👋"
                                color: "#FFFFFF"
                                font.pixelSize: 26
                                font.weight: Font.Bold
                                elide: Text.ElideRight
                            }

                            Text {
                                Layout.fillWidth: true
                                Layout.maximumWidth: 650
                                text: Number(root.summaryValue("overdueCount", 0)) > 0
                                      ? "你有 " + root.summaryValue("overdueCount", 0) + " 本图书已经逾期，请优先处理归还。"
                                      : Number(root.summaryValue("dueSoon", 0)) > 0
                                        ? "你有 " + root.summaryValue("dueSoon", 0) + " 本图书将在三天内到期，记得及时归还或续借。"
                                        : "今天也从一本好书开始。馆藏、借阅状态与到期提醒均来自 MySQL 实时数据。"
                                color: "#F5F3E9"
                                font.pixelSize: 13
                                wrapMode: Text.Wrap
                                maximumLineCount: 2
                                elide: Text.ElideRight
                                lineHeight: 1.35
                            }

                            RowLayout {
                                Layout.topMargin: 8
                                spacing: 10

                                AppButton {
                                    text: "浏览图书中心"
                                    backgroundColor: "#FFF8F4EA"
                                    pressedColor: "#D8E4CE"
                                    textColor: "#526947"
                                    borderColor: "#718A63"
                                    borderWidth: 1
                                    iconSource: "qrc:/Resource/Icons/icon_books.svg"
                                    onClicked: root.navigateTo("books")
                                }

                                AppButton {
                                    text: "我的借阅"
                                    backgroundColor: "#FFF8F4EA"
                                    pressedColor: "#D8E4CE"
                                    textColor: "#526947"
                                    borderColor: "#718A63"
                                    borderWidth: 1
                                    iconSource: "qrc:/Resource/Icons/icon_my_borrows.svg"
                                    onClicked: root.navigateTo("myBorrows")
                                }
                            }
                        }

                        Image {
                            Layout.preferredWidth: 190
                            Layout.preferredHeight: 126
                            Layout.minimumWidth: 150
                            source: "qrc:/Resource/Images/login_library_illustration.png"
                            fillMode: Image.PreserveAspectFit
                            opacity: 0.96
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
                    spacing: 15

                    StatCard {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumWidth: 0
                        title: "当前借阅"
                        value: String(root.summaryValue("currentBorrowed", 0))
                        subtitle: Number(root.summaryValue("currentBorrowed", 0)) > 0 ? "含归还或续借待处理记录" : "暂无借阅中的图书"
                        iconSource: "qrc:/Resource/Icons/icon_my_borrows.svg"
                        accentColor: "#718A63"
                    }

                    StatCard {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumWidth: 0
                        title: "待审核事项"
                        value: String(root.summaryValue("pendingActions", 0))
                        subtitle: "借阅、归还与续借申请"
                        iconSource: "qrc:/Resource/Icons/icon_borrow_audit.svg"
                        accentColor: "#6689A6"
                    }

                    StatCard {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumWidth: 0
                        title: "即将到期"
                        value: String(root.summaryValue("dueSoon", 0))
                        subtitle: Number(root.summaryValue("overdueCount", 0)) > 0
                                  ? "另有 " + root.summaryValue("overdueCount", 0) + " 本已逾期"
                                  : "未来三天内到期"
                        iconSource: "qrc:/Resource/Icons/icon_calendar.svg"
                        accentColor: "#B87935"
                    }

                    StatCard {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumWidth: 0
                        title: "信用分"
                        value: String(root.summaryValue("creditScore", 100))
                        subtitle: Number(root.summaryValue("creditScore", 100)) >= 80 ? "信用状态良好" : "请按时归还并遵守借阅规则"
                        iconSource: "qrc:/Resource/Icons/icon_trend.svg"
                        accentColor: "#4E8A62"
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 372
                    Layout.minimumHeight: 372
                    Layout.maximumHeight: 372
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
                            spacing: 14

                            RowLayout {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 44
                                Layout.minimumHeight: 44

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 0
                                    spacing: 2

                                    Text {
                                        Layout.fillWidth: true
                                        text: "热门馆藏"
                                        color: "#384238"
                                        font.pixelSize: 18
                                        font.weight: Font.Bold
                                        elide: Text.ElideRight
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        text: "按累计借阅次数排序，数据来自当前馆藏"
                                        color: "#8A9386"
                                        font.pixelSize: 11
                                        elide: Text.ElideRight
                                    }
                                }

                                AppButton {
                                    text: "查看全部"
                                    backgroundColor: "#FFF8F4EA"
                                    pressedColor: "#D8E4CE"
                                    textColor: "#526947"
                                    borderColor: "#718A63"
                                    borderWidth: 1
                                    onClicked: root.navigateTo("books")
                                }
                            }

                            ListView {
                                id: popularList
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                Layout.minimumHeight: 0
                                orientation: ListView.Horizontal
                                spacing: 14
                                clip: true
                                model: root.popularBooks
                                visible: root.popularBooks.length > 0
                                boundsBehavior: Flickable.StopAtBounds
                                ScrollBar.horizontal: ScrollBar {
                                    policy: popularList.contentWidth > popularList.width ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff
                                }

                                delegate: BookPreviewCard {
                                    required property var modelData
                                    width: 166
                                    height: 270
                                    coverSource: modelData.coverPath || ""
                                    title: modelData.title || ""
                                    author: modelData.author || ""
                                    category: modelData.category || "未分类"
                                    onClicked: root.navigateTo("books")
                                }
                            }

                            Item {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                visible: root.popularBooks.length === 0 && !DashboardService.busy

                                Column {
                                    anchors.centerIn: parent
                                    spacing: 8

                                    Image {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        width: 72
                                        height: 72
                                        source: "qrc:/Resource/EmptyStates/empty_books.png"
                                        fillMode: Image.PreserveAspectFit
                                    }

                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: "暂无可展示的上架图书"
                                        color: "#8A9386"
                                        font.pixelSize: 12
                                    }
                                }
                            }
                        }
                    }

                    Rectangle {
                        Layout.preferredWidth: 350
                        Layout.minimumWidth: 310
                        Layout.fillHeight: true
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
                                Layout.preferredHeight: 34

                                Text {
                                    text: "借阅提醒"
                                    color: "#384238"
                                    font.pixelSize: 18
                                    font.weight: Font.Bold
                                }

                                Item { Layout.fillWidth: true }

                                StatusBadge {
                                    text: root.reminders.length > 0 ? root.reminders.length + " 条" : "无待办"
                                    status: root.summaryValue("overdueCount", 0) > 0 ? "danger" : (root.reminders.length > 0 ? "warning" : "success")
                                }
                            }

                            Item {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                Layout.minimumHeight: 0

                                ListView {
                                    id: reminderList
                                    anchors.fill: parent
                                    visible: root.reminders.length > 0
                                    model: root.reminders
                                    spacing: 8
                                    clip: true
                                    boundsBehavior: Flickable.StopAtBounds
                                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                                    delegate: Rectangle {
                                        required property var modelData
                                        width: reminderList.width
                                        height: 55
                                        radius: 11
                                        color: modelData.level === "danger" ? "#F8E5E2"
                                             : modelData.level === "warning" ? "#FAEEDC"
                                             : "#E4EDF3"
                                        clip: true

                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.leftMargin: 12
                                            anchors.rightMargin: 10
                                            anchors.topMargin: 7
                                            anchors.bottomMargin: 7
                                            spacing: 9

                                            Rectangle {
                                                Layout.preferredWidth: 8
                                                Layout.preferredHeight: 8
                                                radius: 4
                                                color: modelData.level === "danger" ? "#C75A55"
                                                     : modelData.level === "warning" ? "#B87935"
                                                     : "#6689A6"
                                            }

                                            ColumnLayout {
                                                Layout.fillWidth: true
                                                Layout.minimumWidth: 0
                                                spacing: 1

                                                Text {
                                                    Layout.fillWidth: true
                                                    text: modelData.title || "提醒"
                                                    color: "#384238"
                                                    font.pixelSize: 12
                                                    font.weight: Font.DemiBold
                                                    elide: Text.ElideRight
                                                }

                                                Text {
                                                    Layout.fillWidth: true
                                                    text: modelData.content || ""
                                                    color: "#667064"
                                                    font.pixelSize: 10
                                                    elide: Text.ElideRight
                                                }
                                            }
                                        }
                                    }
                                }

                                Column {
                                    anchors.centerIn: parent
                                    visible: root.reminders.length === 0
                                    spacing: 8

                                    Image {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        width: 72
                                        height: 72
                                        source: "qrc:/Resource/EmptyStates/empty_notifications.png"
                                        fillMode: Image.PreserveAspectFit
                                    }

                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: "当前没有待处理提醒"
                                        color: "#8A9386"
                                        font.pixelSize: 12
                                    }
                                }
                            }

                            AppButton {
                                Layout.fillWidth: true
                                text: "查看我的借阅"
                                backgroundColor: "#718A63"
                                pressedColor: "#526947"
                                textColor: "#FFFFFF"
                                borderColor: "#526947"
                                borderWidth: 1
                                iconSource: "qrc:/Resource/Icons/icon_my_borrows.svg"
                                onClicked: root.navigateTo("myBorrows")
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 86
                    Layout.minimumHeight: 86
                    Layout.maximumHeight: 86
                    radius: 16
                    color: "#F4FFFDF7"
                    border.width: 1
                    border.color: "#D8D2C3"
                    clip: true

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 18
                        anchors.rightMargin: 18
                        spacing: 14

                        Image {
                            Layout.preferredWidth: 34
                            Layout.preferredHeight: 34
                            source: DatabaseManager.connected
                                    ? "qrc:/Resource/Icons/icon_success.svg"
                                    : "qrc:/Resource/Icons/icon_error.svg"
                            fillMode: Image.PreserveAspectFit
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            spacing: 2

                            Text {
                                Layout.fillWidth: true
                                text: DatabaseManager.connected ? "首页数据已连接 MySQL" : "数据库当前未连接"
                                color: "#384238"
                                font.pixelSize: 13
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                            }

                            Text {
                                Layout.fillWidth: true
                                text: DashboardService.lastUpdatedText.length > 0
                                      ? "最近刷新：" + DashboardService.lastUpdatedText + "　已完成借阅：" + root.summaryValue("completedCount", 0) + " 次"
                                      : "等待首次加载实时数据"
                                color: "#8A9386"
                                font.pixelSize: 11
                                elide: Text.ElideRight
                            }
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
            }
        }
    }
}
