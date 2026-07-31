import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    signal feedback(string message, string kind)

    function loadCurrent() {
        BorrowListModel.loadMine(
            statusCombo.currentValue || "all",
            searchField.text
        )
    }

    Component.onCompleted: root.loadCurrent()

    Connections {
        target: BorrowListModel

        function onRefreshFailed(message) {
            root.feedback(message, "danger")
        }
    }

    Connections {
        target: BorrowService

        function onActionSucceeded(message) {
            root.feedback(message, "success")
            root.loadCurrent()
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
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            Layout.minimumHeight: 94
            Layout.preferredHeight: 94
            Layout.maximumHeight: 94
            spacing: 12

            Repeater {
                model: [
                    { "title": "待审核", "value": BorrowListModel.pendingCount, "hint": "等待管理员处理", "tone": "#B87935", "background": "#F8EBD8" },
                    { "title": "借阅中", "value": BorrowListModel.activeCount, "hint": "正常借阅记录", "tone": "#4E8A62", "background": "#E5F1E7" },
                    { "title": "已逾期", "value": BorrowListModel.overdueCount, "hint": "请尽快归还", "tone": "#C75A55", "background": "#F8E5E2" },
                    { "title": "已结束", "value": BorrowListModel.finishedCount, "hint": "归还或拒绝记录", "tone": "#6689A6", "background": "#E4EDF3" }
                ]

                Rectangle {
                    required property var modelData

                    Layout.fillWidth: true
                    Layout.minimumHeight: 94
                    Layout.preferredHeight: 94
                    Layout.maximumHeight: 94
                    radius: 16
                    color: "#EFFFFDF7"
                    border.width: 1
                    border.color: "#D8D2C3"

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 15
                        spacing: 12

                        Rectangle {
                            Layout.preferredWidth: 48
                            Layout.preferredHeight: 48
                            radius: 14
                            color: modelData.background

                            Text {
                                anchors.centerIn: parent
                                text: modelData.value
                                color: modelData.tone
                                font.pixelSize: 20
                                font.weight: Font.Bold
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2

                            Text {
                                text: modelData.title
                                color: "#384238"
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                            }
                            Text {
                                Layout.fillWidth: true
                                text: modelData.hint
                                color: "#8A9386"
                                font.pixelSize: 11
                                elide: Text.ElideRight
                            }
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.minimumHeight: 72
            Layout.preferredHeight: 72
            Layout.maximumHeight: 72
            radius: 16
            color: "#EFFFFDF7"
            border.width: 1
            border.color: "#D8D2C3"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                spacing: 10

                AppTextField {
                    id: searchField
                    Layout.fillWidth: true
                    Layout.preferredHeight: 46
                    iconSource: "qrc:/Resource/Icons/icon_search.svg"
                    placeholderText: "搜索书名或作者"
                    onAccepted: root.loadCurrent()
                }

                AppComboBox {
                    id: statusCombo
                    Layout.preferredWidth: 164
                    model: [
                        { "name": "全部记录", "value": "all" },
                        { "name": "待审核", "value": "pending" },
                        { "name": "借阅中", "value": "active" },
                        { "name": "已逾期", "value": "overdue" },
                        { "name": "已结束", "value": "finished" }
                    ]
                    textRole: "name"
                    valueRole: "value"
                }

                AppButton {
                    text: "查询"
                    iconSource: "qrc:/Resource/Icons/icon_search.svg"
                    backgroundColor: "#718A63"
                    pressedColor: "#526947"
                    textColor: "#FFFFFF"
                    borderColor: "#526947"
                    borderWidth: 1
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
                    loading: BorrowListModel.busy
                    onClicked: root.loadCurrent()
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0

            ListView {
                id: recordList
                anchors.fill: parent
                clip: true
                spacing: 12
                model: BorrowListModel
                visible: BorrowListModel.count > 0
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { }

                delegate: Item {
                    id: recordDelegate

                    required property int recordId
                    required property string title
                    required property string author
                    required property string coverPath
                    required property string location
                    required property string requestTime
                    required property string borrowTime
                    required property string dueTime
                    required property string returnTime
                    required property string rawStatus
                    required property string displayStatus
                    required property string statusText
                    required property string statusTone
                    required property int renewCount
                    required property string rejectReason
                    required property int daysRemaining
                    required property int overdueDays
                    required property bool canReturn
                    required property bool canRenew

                    width: recordList.width - 12
                    height: 204

                    BorrowRecordCard {
                        anchors.fill: parent
                        recordId: recordDelegate.recordId
                        title: recordDelegate.title
                        author: recordDelegate.author
                        coverPath: recordDelegate.coverPath
                        location: recordDelegate.location
                        requestTime: recordDelegate.requestTime
                        borrowTime: recordDelegate.borrowTime
                        dueTime: recordDelegate.dueTime
                        returnTime: recordDelegate.returnTime
                        rawStatus: recordDelegate.rawStatus
                        displayStatus: recordDelegate.displayStatus
                        statusText: recordDelegate.statusText
                        statusTone: recordDelegate.statusTone
                        renewCount: recordDelegate.renewCount
                        rejectReason: recordDelegate.rejectReason
                        daysRemaining: recordDelegate.daysRemaining
                        overdueDays: recordDelegate.overdueDays
                        canReturn: recordDelegate.canReturn
                        canRenew: recordDelegate.canRenew

                        onReturnRequested: function(targetRecordId) {
                            BorrowService.requestReturn(targetRecordId)
                        }
                        onRenewRequested: function(targetRecordId) {
                            BorrowService.requestRenew(targetRecordId)
                        }
                    }
                }
            }

            Column {
                anchors.centerIn: parent
                width: 360
                spacing: 12
                visible: !BorrowListModel.busy && BorrowListModel.count === 0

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
                    text: searchField.text.length > 0 || statusCombo.currentIndex > 0
                          ? "没有找到符合条件的借阅记录"
                          : "你还没有借阅记录"
                    color: "#526052"
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                }

                Text {
                    width: parent.width
                    text: "前往图书中心选择图书并提交借阅申请"
                    color: "#8A9386"
                    font.pixelSize: 12
                    horizontalAlignment: Text.AlignHCenter
                }
            }

            BusyIndicator {
                anchors.centerIn: parent
                running: BorrowListModel.busy
                visible: running
                width: 48
                height: 48
            }
        }
    }
}
