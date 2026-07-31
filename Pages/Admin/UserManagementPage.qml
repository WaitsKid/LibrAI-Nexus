import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    signal feedback(string message, string kind)

    function refreshAll() {
        AdminUserListModel.refresh()
    }

    function applyFilters() {
        const statusValues = ["all", "active", "disabled", "blacklisted"]
        const borrowValues = ["all", "borrowing", "overdue", "none"]
        const sortValues = ["latest", "name", "creditLow", "borrowCount"]
        AdminUserListModel.applyFilters(searchField.text,
                                        statusValues[statusCombo.currentIndex],
                                        borrowValues[borrowCombo.currentIndex],
                                        sortValues[sortCombo.currentIndex])
    }

    Component.onCompleted: applyFilters()

    Connections {
        target: AdminUserListModel
        function onRefreshFailed(message) { root.feedback(message, "danger") }
    }

    Connections {
        target: AdminUserService
        function onOperationFailed(message) { root.feedback(message, "danger") }
        function onReaderUpdated(userId, message) {
            userEditor.close()
            root.feedback(message, "success")
            root.refreshAll()
        }
        function onReaderStatusUpdated(userId, status, message) {
            statusEditor.close()
            root.feedback(message, "success")
            root.refreshAll()
        }
        function onCreditScoreUpdated(userId, score, message) {
            creditEditor.close()
            root.feedback(message, "success")
            root.refreshAll()
        }
        function onMemberLevelUpdated(userId, memberLevel, message) {
            membershipEditor.close()
            root.feedback(message, "success")
            root.refreshAll()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 24
        anchors.rightMargin: 24
        anchors.topMargin: 20
        anchors.bottomMargin: 20
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            Layout.minimumHeight: 132
            Layout.preferredHeight: 132
            Layout.maximumHeight: 132
            spacing: 12

            StatCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: "读者总数"
                value: String(AdminUserListModel.totalReaders)
                subtitle: "当前注册读者账号"
                iconSource: "qrc:/Resource/Icons/icon_user_manage.svg"
                accentColor: "#718A63"
            }
            StatCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: "正常账号"
                value: String(AdminUserListModel.activeReaders)
                subtitle: "可正常登录和使用"
                iconSource: "qrc:/Resource/Icons/icon_success.svg"
                accentColor: "#4E8A62"
            }
            StatCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: "已禁用"
                value: String(AdminUserListModel.disabledReaders)
                subtitle: "暂时禁止登录"
                iconSource: "qrc:/Resource/Icons/icon_warning.svg"
                accentColor: "#B87935"
            }
            StatCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: "黑名单"
                value: String(AdminUserListModel.blacklistedReaders)
                subtitle: "严重违规账号"
                iconSource: "qrc:/Resource/Icons/icon_error.svg"
                accentColor: "#C75A55"
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.minimumHeight: 126
            Layout.preferredHeight: 126
            Layout.maximumHeight: 126
            radius: 18
            color: "#EFFFFDF7"
            border.width: 1
            border.color: "#D8D2C3"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    AppTextField {
                        id: searchField
                        Layout.fillWidth: true
                        iconSource: "qrc:/Resource/Icons/icon_search.svg"
                        placeholderText: "搜索账号、姓名、班级、邮箱或电话"
                        onAccepted: root.applyFilters()
                    }
                    AppButton {
                        text: "查询"
                        iconSource: "qrc:/Resource/Icons/icon_search.svg"
                        backgroundColor: "#718A63"
                        pressedColor: "#526947"
                        textColor: "#FFFFFF"
                        borderColor: "#526947"
                        borderWidth: 1
                        onClicked: root.applyFilters()
                    }
                    AppButton {
                        text: "刷新"
                        iconSource: "qrc:/Resource/Icons/icon_refresh.svg"
                        backgroundColor: "#FFF8F4EA"
                        pressedColor: "#E3ECD9"
                        textColor: "#526947"
                        borderColor: "#A6B89A"
                        borderWidth: 1
                        onClicked: root.refreshAll()
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    Text { text: "账号状态"; color: "#667064"; font.pixelSize: 12 }
                    AppComboBox {
                        id: statusCombo
                        Layout.preferredWidth: 160
                        model: ["全部状态", "正常", "已禁用", "黑名单"]
                        onActivated: root.applyFilters()
                    }
                    Text { text: "借阅情况"; color: "#667064"; font.pixelSize: 12 }
                    AppComboBox {
                        id: borrowCombo
                        Layout.preferredWidth: 170
                        model: ["全部读者", "当前有借阅", "存在逾期", "当前无借阅"]
                        onActivated: root.applyFilters()
                    }
                    Text { text: "排序"; color: "#667064"; font.pixelSize: 12 }
                    AppComboBox {
                        id: sortCombo
                        Layout.preferredWidth: 170
                        model: ["最新注册", "姓名顺序", "信用分从低到高", "累计借阅从高到低"]
                        onActivated: root.applyFilters()
                    }
                    Item { Layout.fillWidth: true }
                    Text {
                        text: "当前显示 " + AdminUserListModel.count + " 位读者"
                        color: "#8A9386"
                        font.pixelSize: 11
                    }
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0

            ListView {
                id: userList
                anchors.fill: parent
                clip: true
                model: AdminUserListModel
                spacing: 10
                boundsBehavior: Flickable.StopAtBounds

                delegate: Item {
                    id: delegateItem
                    required property int index
                    required property int userId
                    required property string account
                    required property string name
                    required property string className
                    required property string email
                    required property string phone
                    required property string avatar
                    required property string userStatus
                    required property int creditScore
                    required property string memberLevel
                    required property string createdAt
                    required property string lastLoginAt
                    required property string blacklistReason
                    required property int currentBorrowCount
                    required property int pendingCount
                    required property int overdueCount
                    required property int totalBorrowCount

                    width: userList.width
                    height: 216

                    AdminUserCard {
                        anchors.fill: parent
                        userId: delegateItem.userId
                        account: delegateItem.account
                        name: delegateItem.name
                        className: delegateItem.className
                        email: delegateItem.email
                        phone: delegateItem.phone
                        avatar: delegateItem.avatar
                        userStatus: delegateItem.userStatus
                        creditScore: delegateItem.creditScore
                        memberLevel: delegateItem.memberLevel
                        createdAt: delegateItem.createdAt
                        lastLoginAt: delegateItem.lastLoginAt
                        blacklistReason: delegateItem.blacklistReason
                        currentBorrowCount: delegateItem.currentBorrowCount
                        pendingCount: delegateItem.pendingCount
                        overdueCount: delegateItem.overdueCount
                        totalBorrowCount: delegateItem.totalBorrowCount

                        onEditRequested: userEditor.openForUser(AdminUserListModel.get(delegateItem.index))
                        onStatusRequested: statusEditor.openForUser(AdminUserListModel.get(delegateItem.index))
                        onCreditRequested: creditEditor.openForUser(AdminUserListModel.get(delegateItem.index))
                        onMembershipRequested: membershipEditor.openForUser(AdminUserListModel.get(delegateItem.index))
                        onDetailRequested: readerDetail.openForReader(AdminUserListModel.get(delegateItem.index))
                    }
                }

                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
            }

            Column {
                anchors.centerIn: parent
                width: Math.min(430, parent.width - 40)
                spacing: 12
                visible: !AdminUserListModel.busy && AdminUserListModel.count === 0

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 150
                    height: 120
                    source: "qrc:/Resource/EmptyStates/empty_search.png"
                    fillMode: Image.PreserveAspectFit
                    opacity: 0.9
                }
                Text {
                    width: parent.width
                    text: "没有符合当前条件的读者"
                    color: "#52605A"
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                }
                Text {
                    width: parent.width
                    text: "调整搜索内容或筛选条件后重新查询"
                    color: "#8A9386"
                    font.pixelSize: 12
                    horizontalAlignment: Text.AlignHCenter
                }
            }

            BusyIndicator {
                anchors.centerIn: parent
                running: AdminUserListModel.busy
                visible: running
            }
        }
    }

    AdminReaderDetailDrawer {
        id: readerDetail
        onFeedback: function(message, kind) { root.feedback(message, kind) }
    }

    UserEditorPopup {
        id: userEditor
        onSubmitRequested: function(userId, name, className, email, phone) {
            AdminUserService.updateReaderProfile(userId, name, className, email, phone)
        }
    }

    UserStatusPopup {
        id: statusEditor
        onSubmitRequested: function(userId, status, reason) {
            AdminUserService.setReaderStatus(userId, status, reason)
        }
    }

    CreditAdjustPopup {
        id: creditEditor
        onSubmitRequested: function(userId, score, reason) {
            AdminUserService.setCreditScore(userId, score, reason)
        }
    }

    MembershipEditorPopup {
        id: membershipEditor
        onSubmitRequested: function(userId, memberLevel, reason) {
            AdminUserService.setMemberLevel(userId, memberLevel, reason)
        }
    }
}
