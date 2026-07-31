import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    property bool sidebarCollapsed: false
    property string currentPageKey: SessionManager.admin
                                    ? SettingsManager.defaultAdminPage
                                    : SettingsManager.defaultReaderPage

    readonly property var readerMenu: [
        { "key": "home", "title": "首页", "icon": "qrc:/Resource/Icons/icon_home.svg", "description": "查看借阅概况、热门馆藏与到期提醒" },
        { "key": "books", "title": "图书中心", "icon": "qrc:/Resource/Icons/icon_books.svg", "description": "搜索、筛选并申请借阅馆藏图书" },
        { "key": "myLibrary", "title": "我的书架", "icon": "qrc:/Resource/Icons/icon_favorited.svg", "description": "管理收藏图书与最近浏览记录" },
        { "key": "reservations", "title": "预约中心", "icon": "qrc:/Resource/Icons/icon_calendar.svg", "description": "查看预约队列、到书通知与取书期限" },
        { "key": "cart", "title": "购物车", "icon": "qrc:/Resource/Icons/icon_cart.svg", "description": "管理待购买图书并体验会员折扣结算" },
        { "key": "orders", "title": "我的订单", "icon": "qrc:/Resource/Icons/icon_orders.svg", "description": "查看订单并完成模拟支付与状态流转" },
        { "key": "myBorrows", "title": "我的借阅", "icon": "qrc:/Resource/Icons/icon_my_borrows.svg", "description": "管理借阅申请、归还、续借与历史记录" },
        { "key": "community", "title": "阅读社区", "icon": "qrc:/Resource/Icons/icon_community.svg", "description": "发布书评并发现其他读者的阅读观点" },
        { "key": "aiAgent", "title": "AI 助手", "icon": "qrc:/Resource/Icons/icon_ai_agent.svg", "description": "通过智能 Agent 查询馆藏、解释规则并执行读者任务" },
        { "key": "notifications", "title": "消息通知", "icon": "qrc:/Resource/Icons/icon_notifications.svg", "description": "查看审批、到期和系统通知" },
        { "key": "profile", "title": "个人中心", "icon": "qrc:/Resource/Icons/icon_profile.svg", "description": "维护个人资料并查看阅读统计" },
        { "key": "settings", "title": "系统设置", "icon": "qrc:/Resource/Icons/icon_settings.svg", "description": "设置动画、数据库和本地偏好" }
    ]

    readonly property var adminMenu: [
        { "key": "overview", "title": "管理概览", "icon": "qrc:/Resource/Icons/icon_admin_overview.svg", "description": "查看馆藏、借阅、用户和待办数据" },
        { "key": "bookManage", "title": "图书管理", "icon": "qrc:/Resource/Icons/icon_book_manage.svg", "description": "新增、编辑、导入并维护馆藏图书" },
        { "key": "borrowAudit", "title": "借阅审核", "icon": "qrc:/Resource/Icons/icon_borrow_audit.svg", "description": "处理借阅、归还和续借申请" },
        { "key": "reservationManage", "title": "预约管理", "icon": "qrc:/Resource/Icons/icon_calendar.svg", "description": "管理预约队列、到书通知与借阅规则" },
        { "key": "borrowRecords", "title": "借阅记录", "icon": "qrc:/Resource/Icons/icon_borrow_records.svg", "description": "查询全部借阅记录与逾期状态" },
        { "key": "userManage", "title": "读者管理", "icon": "qrc:/Resource/Icons/icon_user_manage.svg", "description": "管理读者资料、状态和信用分" },
        { "key": "categoryManage", "title": "分类管理", "icon": "qrc:/Resource/Icons/icon_category_manage.svg", "description": "维护图书分类和分类统计" },
        { "key": "communityManage", "title": "社区管理", "icon": "qrc:/Resource/Icons/icon_community_manage.svg", "description": "审核和维护阅读社区内容" },
        { "key": "statistics", "title": "数据统计", "icon": "qrc:/Resource/Icons/icon_statistics.svg", "description": "分析馆藏结构、借阅趋势与活跃度" },
        { "key": "aiAgent", "title": "AI 助手", "icon": "qrc:/Resource/Icons/icon_ai_agent.svg", "description": "调用 Agent 查询平台数据并展示任务执行过程" },
        { "key": "settings", "title": "系统设置", "icon": "qrc:/Resource/Icons/icon_settings.svg", "description": "设置数据库和本地偏好" }
    ]

    readonly property var activeMenu: SessionManager.admin ? adminMenu : readerMenu
    readonly property var currentMenuItem: findMenuItem(currentPageKey)
    readonly property string currentMenuTitle: currentMenuItem ? currentMenuItem.title : "LibrAI Nexus"
    readonly property string currentMenuDescription: currentMenuItem ? currentMenuItem.description : ""
    readonly property string currentMenuIcon: currentMenuItem ? currentMenuItem.icon : "qrc:/Resource/Icons/icon_home.svg"

    function findMenuItem(key) {
        for (let i = 0; i < activeMenu.length; ++i) {
            if (activeMenu[i].key === key)
                return activeMenu[i]
        }
        return null
    }

    Image {
        anchors.fill: parent
        source: "qrc:/Resource/Images/library_soft_background.png"
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        cache: true
        mipmap: true
    }

    Rectangle {
        anchors.fill: parent
        color: "#78F7F2E5"
    }

    Item {
        id: scaledWorkspace
        width: parent.width / Math.max(0.1, SettingsManager.interfaceScale)
        height: parent.height / Math.max(0.1, SettingsManager.interfaceScale)
        scale: SettingsManager.interfaceScale
        transformOrigin: Item.TopLeft

        RowLayout {
            anchors.fill: parent
            spacing: 0

        Rectangle {
            id: sidebar
            Layout.fillHeight: true
            Layout.preferredWidth: root.sidebarCollapsed ? 86 : 252
            color: "#F2F8F4E9"
            border.width: 0


            Rectangle {
                anchors.right: parent.right
                width: 1
                height: parent.height
                color: "#E5DFD2"
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                anchors.topMargin: 16
                anchors.bottomMargin: 16
                spacing: 0

                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 58
                    spacing: 10

                    Image {
                        Layout.preferredWidth: 42
                        Layout.preferredHeight: 42
                        Layout.alignment: Qt.AlignHCenter
                        source: "qrc:/Resource/Images/logo_libr_ai_nexus.svg"
                        fillMode: Image.PreserveAspectFit
                        mipmap: true
                    }

                    ColumnLayout {
                        visible: !root.sidebarCollapsed
                        spacing: 0
                        Layout.fillWidth: true
                        Text {
                            text: "LibrAI Nexus"
                            color: "#384238"
                            font.pixelSize: 17
                            font.weight: Font.Bold
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                        Text {
                            text: SessionManager.admin ? "管理工作台" : "智慧阅读空间"
                            color: "#8A9386"
                            font.pixelSize: 11
                        }
                    }

                    Button {
                        id: collapseButton
                        Layout.preferredWidth: 32
                        Layout.preferredHeight: 32
                        flat: true
                        visible: !root.sidebarCollapsed
                        onClicked: root.sidebarCollapsed = true
                        contentItem: Image {
                            source: "qrc:/Resource/Icons/icon_arrow_left.svg"
                            fillMode: Image.PreserveAspectFit
                            opacity: 0.68
                        }
                        background: Rectangle {
                            radius: 8
                            color: collapseButton.down ? "#E3ECD9" : "transparent"
                        }
                    }
                }

                Button {
                    id: expandButton
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: 44
                    Layout.preferredHeight: 36
                    Layout.topMargin: 4
                    visible: root.sidebarCollapsed
                    flat: true
                    onClicked: root.sidebarCollapsed = false
                    contentItem: Image {
                        source: "qrc:/Resource/Icons/icon_arrow_right.svg"
                        fillMode: Image.PreserveAspectFit
                        opacity: 0.68
                    }
                    background: Rectangle {
                        radius: 8
                        color: expandButton.down ? "#E3ECD9" : "transparent"
                    }
                }

                Text {
                    Layout.leftMargin: 12
                    Layout.topMargin: 18
                    Layout.bottomMargin: 9
                    text: SessionManager.admin ? "后台管理" : "阅读服务"
                    visible: !root.sidebarCollapsed
                    color: "#8A9386"
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                }

                Flickable {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    contentHeight: menuColumn.implicitHeight
                    boundsBehavior: Flickable.StopAtBounds

                    Column {
                        id: menuColumn
                        width: parent.width
                        spacing: 5

                        Repeater {
                            model: root.activeMenu

                            SidebarItem {
                                required property var modelData
                                width: menuColumn.width
                                text: modelData.title
                                iconSource: modelData.icon
                                selected: root.currentPageKey === modelData.key
                                collapsed: root.sidebarCollapsed
                                onClicked: root.currentPageKey = modelData.key
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.topMargin: 12
                    Layout.bottomMargin: 12
                    height: 1
                    color: "#E5DFD2"
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: root.sidebarCollapsed ? 54 : 66
                    radius: 12
                    color: "#EEF3EFE6"

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: root.sidebarCollapsed ? 8 : 10
                        spacing: 10

                        Rectangle {
                            Layout.preferredWidth: 38
                            Layout.preferredHeight: 38
                            radius: 19
                            color: "#E3ECD9"

                            Image {
                                anchors.fill: parent
                                anchors.margins: 2
                                source: SessionManager.avatar.length > 0
                                        ? SessionManager.avatar
                                        : "qrc:/Resource/Images/default_avatar.png"
                                fillMode: Image.PreserveAspectCrop
                                mipmap: true
                            }
                        }

                        ColumnLayout {
                            visible: !root.sidebarCollapsed
                            Layout.fillWidth: true
                            spacing: 1
                            Text {
                                text: SessionManager.name
                                color: "#384238"
                                font.pixelSize: 13
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                            Text {
                                text: SessionManager.admin ? "系统管理员" : SessionManager.account
                                color: "#8A9386"
                                font.pixelSize: 11
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }

                        Button {
                            id: logoutButton
                            Layout.preferredWidth: 34
                            Layout.preferredHeight: 34
                            visible: !root.sidebarCollapsed
                            flat: true
                            onClicked: SessionManager.logout()
                            contentItem: Image {
                                source: "qrc:/Resource/Icons/icon_logout.svg"
                                fillMode: Image.PreserveAspectFit
                                opacity: 0.72
                            }
                            background: Rectangle {
                                radius: 8
                                color: logoutButton.down ? "#F8E5E2" : "transparent"
                            }
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        visible: root.sidebarCollapsed
                        cursorShape: Qt.PointingHandCursor
                        onClicked: SessionManager.logout()
                    }
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 74
                color: "#F4FFFDF7"

                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: 1
                    color: "#E5DFD2"
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 28
                    anchors.rightMargin: 28
                    spacing: 14

                    ColumnLayout {
                        spacing: 2
                        Text {
                            text: root.currentMenuTitle
                            color: "#384238"
                            font.pixelSize: 20
                            font.weight: Font.Bold
                        }
                        Text {
                            text: root.currentMenuDescription
                            color: "#8A9386"
                            font.pixelSize: 11
                            elide: Text.ElideRight
                            Layout.maximumWidth: 560
                        }
                    }

                    Item { Layout.fillWidth: true }

                    StatusBadge {
                        text: DatabaseManager.connected ? "MySQL 已连接" : "MySQL 已断开"
                        status: DatabaseManager.connected ? "success" : "danger"
                    }

                    Button {
                        id: quickActionButton
                        Layout.preferredWidth: 40
                        Layout.preferredHeight: 40
                        flat: true
                        onClicked: root.currentPageKey = SessionManager.admin ? "borrowAudit" : "notifications"
                        contentItem: Image {
                            source: SessionManager.admin
                                    ? "qrc:/Resource/Icons/icon_borrow_audit.svg"
                                    : "qrc:/Resource/Icons/icon_notifications.svg"
                            fillMode: Image.PreserveAspectFit
                            opacity: 0.78
                        }
                        background: Rectangle {
                            radius: 10
                            color: quickActionButton.down ? "#E3ECD9" : "transparent"
                        }
                    }
                }
            }

            Loader {
                id: pageLoader
                Layout.fillWidth: true
                Layout.fillHeight: true
                sourceComponent: {
                    if (!SessionManager.admin) {
                        if (root.currentPageKey === "home")
                            return readerHomeComponent
                        if (root.currentPageKey === "books")
                            return bookCenterComponent
                        if (root.currentPageKey === "myLibrary")
                            return myLibraryComponent
                        if (root.currentPageKey === "reservations")
                            return reservationComponent
                        if (root.currentPageKey === "cart")
                            return shoppingCartComponent
                        if (root.currentPageKey === "orders")
                            return myOrdersComponent
                        if (root.currentPageKey === "myBorrows")
                            return myBorrowsComponent
                        if (root.currentPageKey === "community")
                            return communityComponent
                        if (root.currentPageKey === "aiAgent")
                            return aiAgentComponent
                        if (root.currentPageKey === "notifications")
                            return notificationComponent
                        if (root.currentPageKey === "profile")
                            return profileComponent
                        if (root.currentPageKey === "settings")
                            return settingsComponent
                        return placeholderComponent
                    }

                    if (root.currentPageKey === "overview")
                        return adminOverviewComponent
                    if (root.currentPageKey === "bookManage")
                        return bookManagementComponent
                    if (root.currentPageKey === "borrowAudit")
                        return borrowAuditComponent
                    if (root.currentPageKey === "reservationManage")
                        return reservationManagementComponent
                    if (root.currentPageKey === "borrowRecords")
                        return borrowRecordsComponent
                    if (root.currentPageKey === "categoryManage")
                        return categoryManagementComponent
                    if (root.currentPageKey === "userManage")
                        return userManagementComponent
                    if (root.currentPageKey === "communityManage")
                        return communityManagementComponent
                    if (root.currentPageKey === "statistics")
                        return dataStatisticsComponent
                    if (root.currentPageKey === "aiAgent")
                        return aiAgentComponent
                    if (root.currentPageKey === "settings")
                        return settingsComponent
                    return placeholderComponent
                }
            }
        }
    }

    }

    Component {
        id: readerHomeComponent
        ReaderHomePage {
            onNavigateTo: function(pageKey) {
                root.currentPageKey = pageKey
            }
        }
    }

    Component {
        id: bookCenterComponent
        BookCenterPage {
            onFeedback: function(message, kind) {
                shellToast.show(message, kind)
            }
        }
    }

    Component {
        id: myLibraryComponent
        MyLibraryPage {
            onFeedback: function(message, kind) {
                shellToast.show(message, kind)
            }
        }
    }

    Component {
        id: reservationComponent
        ReservationPage {
            onFeedback: function(message, kind) {
                shellToast.show(message, kind)
            }
        }
    }

    Component {
        id: shoppingCartComponent
        ShoppingCartPage {
            onFeedback: function(message, kind) {
                shellToast.show(message, kind)
            }
            onNavigateTo: function(pageKey) {
                root.currentPageKey = pageKey
            }
        }
    }

    Component {
        id: myOrdersComponent
        MyOrdersPage {
            onFeedback: function(message, kind) {
                shellToast.show(message, kind)
            }
        }
    }

    Component {
        id: myBorrowsComponent
        MyBorrowsPage {
            onFeedback: function(message, kind) {
                shellToast.show(message, kind)
            }
        }
    }


    Component {
        id: communityComponent
        CommunityPage {
            onFeedback: function(message, kind) {
                shellToast.show(message, kind)
            }
        }
    }

    Component {
        id: notificationComponent
        NotificationPage {
            onFeedback: function(message, kind) {
                shellToast.show(message, kind)
            }
        }
    }

    Component {
        id: profileComponent
        ProfilePage {
            onFeedback: function(message, kind) {
                shellToast.show(message, kind)
            }
        }
    }

    Component {
        id: settingsComponent
        SystemSettingsPage {
            onFeedback: function(message, kind) {
                shellToast.show(message, kind)
            }
        }
    }

    Component {
        id: aiAgentComponent
        AiAgentPage {
            onFeedback: function(message, kind) {
                shellToast.show(message, kind)
            }
        }
    }

    Component {
        id: adminOverviewComponent
        AdminOverviewPage {
            onNavigateTo: function(pageKey) {
                root.currentPageKey = pageKey
            }
        }
    }

    Component {
        id: bookManagementComponent
        BookManagementPage {
            onFeedback: function(message, kind) {
                shellToast.show(message, kind)
            }
        }
    }

    Component {
        id: categoryManagementComponent
        CategoryManagementPage {
            onFeedback: function(message, kind) {
                shellToast.show(message, kind)
            }
        }
    }

    Component {
        id: borrowAuditComponent
        BorrowAuditPage {
            onFeedback: function(message, kind) {
                shellToast.show(message, kind)
            }
        }
    }

    Component {
        id: userManagementComponent
        UserManagementPage {
            onFeedback: function(message, kind) {
                shellToast.show(message, kind)
            }
        }
    }

    Component {
        id: reservationManagementComponent
        ReservationManagementPage {
            onFeedback: function(message, kind) {
                shellToast.show(message, kind)
            }
        }
    }

    Component {
        id: borrowRecordsComponent
        BorrowRecordsPage {
            onFeedback: function(message, kind) {
                shellToast.show(message, kind)
            }
        }
    }

    Component {
        id: communityManagementComponent
        CommunityManagementPage {
            onFeedback: function(message, kind) {
                shellToast.show(message, kind)
            }
        }
    }

    Component {
        id: dataStatisticsComponent
        DataStatisticsPage {
            onFeedback: function(message, kind) {
                shellToast.show(message, kind)
            }
        }
    }

    Component {
        id: placeholderComponent
        PlaceholderPage {
            pageTitle: root.currentMenuTitle
            description: root.currentMenuDescription
            iconSource: root.currentMenuIcon
        }
    }

    ToastMessage {
        id: shellToast
    }
}
