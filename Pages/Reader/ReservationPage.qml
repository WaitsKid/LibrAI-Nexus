import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    signal feedback(string message, string kind)

    function ruleValue(key, fallbackValue) {
        const value = ReservationService.rules[key]
        return value === undefined || value === null ? fallbackValue : value
    }

    Component.onCompleted: ReservationService.refreshMine()

    Connections {
        target: ReservationService

        function onActionSucceeded(message) {
            root.feedback(message, "success")
        }

        function onActionFailed(message) {
            root.feedback(message, "danger")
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
            Layout.minimumHeight: 88
            Layout.preferredHeight: 88
            Layout.maximumHeight: 88
            spacing: 12

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 16
                color: "#EFFFFDF7"
                border.width: 1
                border.color: "#D8D2C3"

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 12

                    Rectangle {
                        Layout.preferredWidth: 48
                        Layout.preferredHeight: 48
                        radius: 14
                        color: "#FAEEDC"

                        Text {
                            anchors.centerIn: parent
                            text: ReservationService.mineActiveCount
                            color: "#B87935"
                            font.pixelSize: 20
                            font.weight: Font.Bold
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Text { text: "进行中的预约"; color: "#384238"; font.pixelSize: 14; font.weight: Font.DemiBold }
                        Text { text: "排队与已到书记录"; color: "#8A9386"; font.pixelSize: 11 }
                    }
                }
            }

            Repeater {
                model: [
                    { "title": "借阅上限", "value": root.ruleValue("maxActiveBorrows", 5) + " 本", "tone": "#4E8A62", "bg": "#E5F1E7" },
                    { "title": "基础借期", "value": root.ruleValue("borrowDays", 30) + " 天", "tone": "#6689A6", "bg": "#E4EDF3" },
                    { "title": "取书期限", "value": root.ruleValue("pickupDays", 2) + " 天", "tone": "#B87935", "bg": "#FAEEDC" }
                ]

                Rectangle {
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 16
                    color: "#EFFFFDF7"
                    border.width: 1
                    border.color: "#D8D2C3"

                    Column {
                        anchors.centerIn: parent
                        spacing: 4
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: modelData.value
                            color: modelData.tone
                            font.pixelSize: 18
                            font.weight: Font.Bold
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: modelData.title
                            color: "#667064"
                            font.pixelSize: 11
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.minimumHeight: 68
            Layout.preferredHeight: 68
            Layout.maximumHeight: 68
            radius: 15
            color: "#EEF5F0E8"
            border.width: 1
            border.color: "#D8D2C3"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                spacing: 12

                Image {
                    Layout.preferredWidth: 28
                    Layout.preferredHeight: 28
                    source: "qrc:/Resource/Icons/icon_info.svg"
                    fillMode: Image.PreserveAspectFit
                }

                Text {
                    Layout.fillWidth: true
                    text: "无库存图书可加入预约队列；管理员确认到书后，你需要在 "
                          + root.ruleValue("pickupDays", 2)
                          + " 天内转为借阅申请。最低信用分要求："
                          + root.ruleValue("minCreditScore", 60) + " 分。"
                    color: "#52605A"
                    font.pixelSize: 12
                    wrapMode: Text.Wrap
                }

                AppButton {
                    text: "刷新"
                    iconSource: "qrc:/Resource/Icons/icon_refresh.svg"
                    backgroundColor: "#FFF8F4EA"
                    pressedColor: "#E3ECD9"
                    textColor: "#526947"
                    borderColor: "#A6B89A"
                    borderWidth: 1
                    enabled: !ReservationService.busy
                    onClicked: ReservationService.refreshMine()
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
                id: reservationList
                anchors.fill: parent
                anchors.margins: 10
                clip: true
                model: ReservationService.mineReservations
                spacing: 10
                boundsBehavior: Flickable.StopAtBounds

                delegate: Item {
                    required property var modelData
                    width: reservationList.width
                    height: 166

                    ReservationCard {
                        anchors.fill: parent
                        reservationId: modelData.reservationId || 0
                        title: modelData.title || ""
                        author: modelData.author || ""
                        coverPath: modelData.coverPath || ""
                        location: modelData.location || ""
                        availableCount: modelData.availableCount || 0
                        rawStatus: modelData.status || ""
                        statusText: modelData.statusText || ""
                        statusTone: modelData.statusTone || "info"
                        queuePosition: modelData.queuePosition || 0
                        createdAt: modelData.createdAt || ""
                        notifiedAt: modelData.notifiedAt || ""
                        expiresAt: modelData.expiresAt || ""
                        cancelReason: modelData.cancelReason || ""
                        canCancel: modelData.canCancel === true
                        canConvert: modelData.canConvert === true

                        onCancelRequested: function(reservationId) {
                            ReservationService.cancelReservation(reservationId)
                        }
                        onConvertRequested: function(reservationId) {
                            ReservationService.convertToBorrow(reservationId)
                        }
                    }
                }

                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
            }

            Column {
                anchors.centerIn: parent
                width: Math.min(420, parent.width - 40)
                spacing: 12
                visible: !ReservationService.busy
                         && ReservationService.mineReservations.length === 0

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 176
                    height: 132
                    source: "qrc:/Resource/EmptyStates/empty_borrows.png"
                    fillMode: Image.PreserveAspectFit
                    mipmap: true
                }

                Text {
                    width: parent.width
                    text: "暂无预约记录"
                    color: "#526052"
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                }

                Text {
                    width: parent.width
                    text: "在图书中心找到已借完的图书，即可加入预约队列。"
                    color: "#8A9386"
                    font.pixelSize: 12
                    wrapMode: Text.Wrap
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
