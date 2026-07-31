import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    signal feedback(string message, string kind)

    property int maxBorrowValue: 5
    property int borrowDaysValue: 30
    property int renewDaysValue: 15
    property int renewCountValue: 1
    property int pickupDaysValue: 2
    property int creditValue: 60

    function ruleValue(key, fallbackValue) {
        const value = ReservationService.rules[key]
        return value === undefined || value === null ? fallbackValue : Number(value)
    }

    function loadCurrent() {
        ReservationService.refreshAdmin(statusCombo.currentValue || "active", searchField.text)
    }

    function syncRuleEditors() {
        root.maxBorrowValue = root.ruleValue("maxActiveBorrows", 5)
        root.borrowDaysValue = root.ruleValue("borrowDays", 30)
        root.renewDaysValue = root.ruleValue("renewDays", 15)
        root.renewCountValue = root.ruleValue("maxRenewals", 1)
        root.pickupDaysValue = root.ruleValue("pickupDays", 2)
        root.creditValue = root.ruleValue("minCreditScore", 60)
    }

    Component.onCompleted: root.loadCurrent()

    Connections {
        target: ReservationService

        function onActionSucceeded(message) {
            root.feedback(message, "success")
        }

        function onActionFailed(message) {
            root.feedback(message, "danger")
        }

        function onRulesChanged() {
            root.syncRuleEditors()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 26
        anchors.rightMargin: 26
        anchors.topMargin: 20
        anchors.bottomMargin: 20
        spacing: 14

        Rectangle {
            Layout.fillWidth: true
            Layout.minimumHeight: 154
            Layout.preferredHeight: 154
            Layout.maximumHeight: 154
            radius: 17
            color: "#EFFFFDF7"
            border.width: 1
            border.color: "#D8D2C3"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Text { text: "借阅与预约规则"; color: "#384238"; font.pixelSize: 16; font.weight: Font.Bold }
                        Text { text: "用于演示业务约束，保存后借阅审批与预约流程即时读取"; color: "#8A9386"; font.pixelSize: 11 }
                    }

                    AppButton {
                        text: "保存规则"
                        iconSource: "qrc:/Resource/Icons/icon_success.svg"
                        loading: ReservationService.busy
                        onClicked: ReservationService.saveRules(
                                       root.maxBorrowValue,
                                       root.borrowDaysValue,
                                       root.renewDaysValue,
                                       root.renewCountValue,
                                       root.pickupDaysValue,
                                       root.creditValue)
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Repeater {
                        model: [
                            { "label": "最多在借", "min": 1, "max": 20, "suffix": " 本", "target": "maxBorrow" },
                            { "label": "基础借期", "min": 1, "max": 180, "suffix": " 天", "target": "borrowDays" },
                            { "label": "续借天数", "min": 1, "max": 90, "suffix": " 天", "target": "renewDays" },
                            { "label": "续借次数", "min": 0, "max": 5, "suffix": " 次", "target": "renewCount" },
                            { "label": "取书期限", "min": 1, "max": 14, "suffix": " 天", "target": "pickupDays" },
                            { "label": "最低信用", "min": 0, "max": 100, "suffix": " 分", "target": "credit" }
                        ]

                        Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.preferredHeight: 62
                            radius: 12
                            color: "#F5F0E4"
                            border.width: 1
                            border.color: "#E5DFD2"

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                anchors.topMargin: 6
                                anchors.bottomMargin: 6
                                spacing: 2

                                Text {
                                    text: modelData.label
                                    color: "#667064"
                                    font.pixelSize: 10
                                }

                                SpinBox {
                                    id: generatedSpin
                                    Layout.fillWidth: true
                                    from: modelData.min
                                    to: modelData.max
                                    editable: true
                                    value: modelData.target === "maxBorrow" ? root.maxBorrowValue
                                         : modelData.target === "borrowDays" ? root.borrowDaysValue
                                         : modelData.target === "renewDays" ? root.renewDaysValue
                                         : modelData.target === "renewCount" ? root.renewCountValue
                                         : modelData.target === "pickupDays" ? root.pickupDaysValue
                                         : root.creditValue
                                    textFromValue: function(value) { return value + modelData.suffix }
                                    valueFromText: function(text) { return parseInt(text) || modelData.min }
                                    onValueModified: {
                                        if (modelData.target === "maxBorrow") root.maxBorrowValue = value
                                        else if (modelData.target === "borrowDays") root.borrowDaysValue = value
                                        else if (modelData.target === "renewDays") root.renewDaysValue = value
                                        else if (modelData.target === "renewCount") root.renewCountValue = value
                                        else if (modelData.target === "pickupDays") root.pickupDaysValue = value
                                        else root.creditValue = value
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.minimumHeight: 66
            Layout.preferredHeight: 66
            Layout.maximumHeight: 66
            radius: 15
            color: "#EFFFFDF7"
            border.width: 1
            border.color: "#D8D2C3"

            RowLayout {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 10

                AppTextField {
                    id: searchField
                    Layout.fillWidth: true
                    placeholderText: "搜索读者、账号、书名或作者"
                    iconSource: "qrc:/Resource/Icons/icon_search.svg"
                    onAccepted: root.loadCurrent()
                }

                AppComboBox {
                    id: statusCombo
                    Layout.preferredWidth: 160
                    model: [
                        { "name": "进行中", "value": "active" },
                        { "name": "排队中", "value": "waiting" },
                        { "name": "已通知", "value": "notified" },
                        { "name": "历史记录", "value": "history" },
                        { "name": "全部状态", "value": "all" }
                    ]
                    textRole: "name"
                    valueRole: "value"
                    onActivated: root.loadCurrent()
                }

                StatusBadge {
                    text: "排队 " + ReservationService.adminWaitingCount
                    status: "warning"
                }

                StatusBadge {
                    text: "已通知 " + ReservationService.adminReadyCount
                    status: "success"
                }

                AppButton {
                    text: "查询"
                    iconSource: "qrc:/Resource/Icons/icon_search.svg"
                    onClicked: root.loadCurrent()
                }

                AppButton {
                    text: "刷新"
                    iconSource: "qrc:/Resource/Icons/icon_refresh.svg"
                    backgroundColor: "#FFF8F4EA"
                    pressedColor: "#E3ECD9"
                    textColor: "#526947"
                    borderColor: "#A6B89A"
                    borderWidth: 1
                    onClicked: root.loadCurrent()
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 180
            radius: 16
            color: "#DFFFFDF7"
            border.width: 1
            border.color: "#D8D2C3"
            clip: true

            ListView {
                id: adminReservationList
                anchors.fill: parent
                anchors.margins: 10
                clip: true
                spacing: 10
                model: ReservationService.adminReservations
                boundsBehavior: Flickable.StopAtBounds

                delegate: Item {
                    required property var modelData
                    width: adminReservationList.width
                    height: 174

                    AdminReservationCard {
                        anchors.fill: parent
                        reservationId: modelData.reservationId || 0
                        userName: modelData.userName || ""
                        userAccount: modelData.userAccount || ""
                        creditScore: modelData.creditScore || 0
                        title: modelData.title || ""
                        author: modelData.author || ""
                        coverPath: modelData.coverPath || ""
                        location: modelData.location || ""
                        availableCount: modelData.availableCount || 0
                        totalCount: modelData.totalCount || 0
                        rawStatus: modelData.status || ""
                        statusText: modelData.statusText || ""
                        statusTone: modelData.statusTone || "info"
                        queuePosition: modelData.queuePosition || 0
                        createdAt: modelData.createdAt || ""
                        expiresAt: modelData.expiresAt || ""
                        cancelReason: modelData.cancelReason || ""
                        canMarkReady: modelData.canMarkReady === true
                        canCancel: modelData.canCancel === true

                        onReadyRequested: function(reservationId) {
                            ReservationService.adminMarkReady(reservationId)
                        }
                        onCancelRequested: function(reservationId) {
                            ReservationService.adminCancel(reservationId, "管理员手动取消")
                        }
                    }
                }

                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
            }

            Column {
                anchors.centerIn: parent
                width: 380
                spacing: 10
                visible: !ReservationService.busy
                         && ReservationService.adminReservations.length === 0

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 166
                    height: 124
                    source: "qrc:/Resource/EmptyStates/empty_borrows.png"
                    fillMode: Image.PreserveAspectFit
                }

                Text {
                    width: parent.width
                    text: "当前没有符合条件的预约记录"
                    color: "#526052"
                    font.pixelSize: 16
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                }
            }

            Rectangle {
                anchors.fill: parent
                visible: ReservationService.busy
                color: "#B8FFFDF7"

                BusyIndicator {
                    anchors.centerIn: parent
                    running: ReservationService.busy
                    width: 46
                    height: 46
                }
            }
        }
    }
}
