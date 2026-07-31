import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    signal feedback(string message, string kind)

    property int pendingDeleteNotificationId: 0
    property string pendingDeleteTitle: ""

    function requestDelete(notificationId, title) {
        pendingDeleteNotificationId = notificationId
        pendingDeleteTitle = title
        deleteConfirm.messageText = "确认删除消息“" + title + "”吗？删除后无法恢复，但不会影响对应的借阅或社区记录。"
        deleteConfirm.open()
    }

    function loadCurrent() {
        NotificationListModel.applyFilters(String(categoryCombo.currentValue || "all"),
                                           String(readCombo.currentValue || "all"))
    }

    Component.onCompleted: loadCurrent()

    Connections {
        target: NotificationListModel

        function onRefreshFailed(message) {
            root.feedback(message, "danger")
        }
    }

    Connections {
        target: NotificationService

        function onActionSucceeded(message) {
            root.feedback(message, "success")
        }

        function onActionFailed(message) {
            root.feedback(message, "danger")
        }

        function onNotificationsChanged() {
            root.loadCurrent()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 26
        anchors.rightMargin: 26
        anchors.topMargin: 22
        anchors.bottomMargin: 22
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: false
            Layout.minimumHeight: 104
            Layout.preferredHeight: 104
            Layout.maximumHeight: 104
            spacing: 12

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 18
                color: "#EFFFFDF7"
                border.width: 1
                border.color: "#D8D2C3"

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 14

                    Rectangle {
                        Layout.preferredWidth: 58
                        Layout.preferredHeight: 58
                        radius: 17
                        color: "#E4EDF3"

                        Image {
                            anchors.centerIn: parent
                            width: 30
                            height: 30
                            source: "qrc:/Resource/Icons/icon_notifications.svg"
                            fillMode: Image.PreserveAspectFit
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4

                        Text {
                            text: "消息中心"
                            color: "#384238"
                            font.pixelSize: 20
                            font.weight: Font.Bold
                        }

                        Text {
                            Layout.fillWidth: true
                            text: "统一查看借阅审批、归还、续借、社区互动和系统通知"
                            color: "#788276"
                            font.pixelSize: 13
                            elide: Text.ElideRight
                        }
                    }
                }
            }

            Rectangle {
                Layout.preferredWidth: 235
                Layout.fillHeight: true
                radius: 18
                color: NotificationListModel.unreadCount > 0 ? "#F8EBD8" : "#E5F1E7"
                border.width: 1
                border.color: NotificationListModel.unreadCount > 0 ? "#E0BE8D" : "#B7CEB9"

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 13

                    Text {
                        text: NotificationListModel.unreadCount
                        color: NotificationListModel.unreadCount > 0 ? "#B87935" : "#4E8A62"
                        font.pixelSize: 30
                        font.weight: Font.Bold
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Text {
                            text: "未读消息"
                            color: "#435043"
                            font.pixelSize: 14
                            font.weight: Font.Bold
                        }

                        Text {
                            text: NotificationListModel.unreadCount > 0 ? "还有消息等待查看" : "消息均已处理"
                            color: "#788276"
                            font.pixelSize: 11
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: false
            Layout.minimumHeight: 68
            Layout.preferredHeight: 68
            Layout.maximumHeight: 68
            radius: 16
            color: "#EFFFFDF7"
            border.width: 1
            border.color: "#D8D2C3"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                spacing: 10

                AppComboBox {
                    id: categoryCombo
                    Layout.preferredWidth: 160
                    model: [
                        { "name": "全部分类", "value": "all" },
                        { "name": "借阅业务", "value": "borrow" },
                        { "name": "社区互动", "value": "community" },
                        { "name": "系统通知", "value": "system" }
                    ]
                    textRole: "name"
                    valueRole: "value"
                }

                AppComboBox {
                    id: readCombo
                    Layout.preferredWidth: 142
                    model: [
                        { "name": "全部状态", "value": "all" },
                        { "name": "仅未读", "value": "unread" },
                        { "name": "仅已读", "value": "read" }
                    ]
                    textRole: "name"
                    valueRole: "value"
                }

                AppButton {
                    text: "筛选"
                    iconSource: "qrc:/Resource/Icons/icon_filter.svg"
                    onClicked: root.loadCurrent()
                }

                AppButton {
                    text: "刷新"
                    iconSource: "qrc:/Resource/Icons/icon_refresh.svg"
                    loading: NotificationListModel.busy
                    backgroundColor: "#FFF8F4EA"
                    pressedColor: "#E3ECD9"
                    textColor: "#526947"
                    borderColor: "#A6B89A"
                    borderWidth: 1
                    onClicked: root.loadCurrent()
                }

                Item { Layout.fillWidth: true }

                AppButton {
                    text: "全部已读"
                    iconSource: "qrc:/Resource/Icons/icon_success.svg"
                    enabled: !NotificationService.busy && NotificationListModel.unreadCount > 0
                    loading: NotificationService.busy
                    onClicked: NotificationService.markAllRead()
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 120
            clip: true

            ListView {
                id: notificationList
                anchors.fill: parent
                clip: true
                spacing: 11
                model: NotificationListModel
                visible: NotificationListModel.count > 0
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { }

                delegate: Item {
                    id: notificationDelegate

                    required property int notificationId
                    required property string categoryText
                    required property string title
                    required property string content
                    required property string actorName
                    required property bool isRead
                    required property string createdText
                    required property string iconSource
                    required property string tone

                    width: notificationList.width - 12
                    height: card.implicitHeight

                    NotificationCard {
                        id: card
                        anchors.fill: parent
                        notificationId: notificationDelegate.notificationId
                        categoryText: notificationDelegate.categoryText
                        title: notificationDelegate.title
                        content: notificationDelegate.content
                        actorName: notificationDelegate.actorName
                        isRead: notificationDelegate.isRead
                        createdText: notificationDelegate.createdText
                        iconSource: notificationDelegate.iconSource
                        tone: notificationDelegate.tone

                        onMarkReadRequested: function(targetNotificationId) {
                            NotificationService.markRead(targetNotificationId)
                        }

                        onDeleteRequested: function(targetNotificationId, targetTitle) {
                            root.requestDelete(targetNotificationId, targetTitle)
                        }
                    }
                }
            }

            Column {
                anchors.centerIn: parent
                width: 370
                spacing: 12
                visible: !NotificationListModel.busy && NotificationListModel.count === 0

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 190
                    height: 140
                    source: "qrc:/Resource/EmptyStates/empty_notifications.png"
                    fillMode: Image.PreserveAspectFit
                }

                Text {
                    width: parent.width
                    text: categoryCombo.currentIndex > 0 || readCombo.currentIndex > 0
                          ? "当前筛选条件下没有消息"
                          : "暂时没有站内消息"
                    color: "#526052"
                    font.pixelSize: 16
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                }
            }

            BusyIndicator {
                anchors.centerIn: parent
                running: NotificationListModel.busy
                visible: running
            }
        }
    }

    ConfirmActionPopup {
        id: deleteConfirm
        titleText: "删除消息"
        confirmText: "确认删除"
        destructive: true
        onConfirmed: {
            if (root.pendingDeleteNotificationId > 0)
                NotificationService.deleteNotification(root.pendingDeleteNotificationId)
            root.pendingDeleteNotificationId = 0
            root.pendingDeleteTitle = ""
        }
    }
}
