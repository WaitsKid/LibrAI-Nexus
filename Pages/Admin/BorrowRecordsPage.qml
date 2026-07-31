import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

Item {
    id: root

    signal feedback(string message, string kind)

    property int pendingReturnRecordId: 0
    property string pendingReturnTitle: ""

    function loadCurrent() {
        BorrowListModel.loadRecords(
            statusCombo.currentValue || "all",
            searchField.text,
            startDateField.text,
            endDateField.text,
            sortCombo.currentValue || "latest"
        )
    }

    function resetFilters() {
        searchField.text = ""
        statusCombo.currentIndex = 0
        sortCombo.currentIndex = 0
        startDateField.text = ""
        endDateField.text = ""
        root.loadCurrent()
    }

    Component.onCompleted: root.loadCurrent()

    Connections {
        target: BorrowListModel

        function onRefreshFailed(message) {
            root.feedback(message, "danger")
        }

        function onExportSucceeded(filePath, message) {
            root.feedback(message + " 保存位置：" + filePath, "success")
        }

        function onExportFailed(message) {
            root.feedback(message, "danger")
        }
    }

    Connections {
        target: BorrowService

        function onActionSucceeded(message) {
            root.feedback(message, "success")
            root.loadCurrent()
            BookListModel.refresh()
            AdminBookListModel.refresh()
        }

        function onActionFailed(message) {
            root.feedback(message, "danger")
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
            Layout.minimumHeight: 108
            Layout.preferredHeight: 108
            Layout.maximumHeight: 108
            spacing: 12

            StatCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 0
                title: "全部记录"
                value: String(BorrowListModel.recordTotalCount)
                subtitle: "历史借阅申请总数"
                iconSource: "qrc:/Resource/Icons/icon_borrow_records.svg"
                accentColor: "#718A63"
            }

            StatCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 0
                title: "当前借出"
                value: String(BorrowListModel.recordActiveCount)
                subtitle: "借阅中及处理中记录"
                iconSource: "qrc:/Resource/Icons/icon_borrow.svg"
                accentColor: "#4E8A62"
            }

            StatCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 0
                title: "当前逾期"
                value: String(BorrowListModel.recordOverdueCount)
                subtitle: "按当前日期动态计算"
                iconSource: "qrc:/Resource/Icons/icon_warning.svg"
                accentColor: "#C75A55"
            }

            StatCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 0
                title: "已归还"
                value: String(BorrowListModel.recordReturnedCount)
                subtitle: "已完成的借阅记录"
                iconSource: "qrc:/Resource/Icons/icon_success.svg"
                accentColor: "#6689A6"
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.minimumHeight: 132
            Layout.preferredHeight: 132
            Layout.maximumHeight: 132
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
                        placeholderText: "搜索读者姓名、账号、书名、作者或 ISBN"
                        onAccepted: root.loadCurrent()
                    }

                    AppComboBox {
                        id: statusCombo
                        Layout.preferredWidth: 164
                        model: [
                            { "name": "全部状态", "value": "all" },
                            { "name": "待审核", "value": "pending" },
                            { "name": "借阅中", "value": "borrowed" },
                            { "name": "已逾期", "value": "overdue" },
                            { "name": "归还待确认", "value": "return_pending" },
                            { "name": "续借待审核", "value": "renew_pending" },
                            { "name": "已归还", "value": "returned" },
                            { "name": "已拒绝", "value": "rejected" }
                        ]
                        textRole: "name"
                        valueRole: "value"
                    }

                    AppComboBox {
                        id: sortCombo
                        Layout.preferredWidth: 150
                        model: [
                            { "name": "最近更新", "value": "latest" },
                            { "name": "最早申请", "value": "oldest" },
                            { "name": "应还日期", "value": "due" },
                            { "name": "逾期优先", "value": "overdue" }
                        ]
                        textRole: "name"
                        valueRole: "value"
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    AppTextField {
                        id: startDateField
                        Layout.preferredWidth: 172
                        iconSource: "qrc:/Resource/Icons/icon_calendar.svg"
                        placeholderText: "开始日期 yyyy-MM-dd"
                        maximumLength: 10
                        onAccepted: root.loadCurrent()
                    }

                    Text {
                        text: "至"
                        color: "#7A7467"
                        font.pixelSize: 12
                    }

                    AppTextField {
                        id: endDateField
                        Layout.preferredWidth: 172
                        iconSource: "qrc:/Resource/Icons/icon_calendar.svg"
                        placeholderText: "结束日期 yyyy-MM-dd"
                        maximumLength: 10
                        onAccepted: root.loadCurrent()
                    }

                    Text {
                        text: "当前结果 " + BorrowListModel.count + " 条"
                        color: "#7A7467"
                        font.pixelSize: 11
                    }

                    Item { Layout.fillWidth: true }

                    AppButton {
                        text: "重置"
                        iconSource: "qrc:/Resource/Icons/icon_close.svg"
                        backgroundColor: "#FFF8F4EA"
                        pressedColor: "#E3ECD9"
                        textColor: "#526947"
                        borderColor: "#A6B89A"
                        borderWidth: 1
                        onClicked: root.resetFilters()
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

                    AppButton {
                        text: "导出 CSV"
                        iconSource: "qrc:/Resource/Icons/icon_export.svg"
                        backgroundColor: "#6689A6"
                        pressedColor: "#4E708E"
                        textColor: "#FFFFFF"
                        borderColor: "#4E708E"
                        borderWidth: 1
                        enabled: BorrowListModel.count > 0 && !BorrowListModel.busy
                        onClicked: exportDialog.open()
                    }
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
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                delegate: Item {
                    id: recordDelegate

                    required property int recordId
                    required property string userName
                    required property string userAccount
                    required property string isbn
                    required property string title
                    required property string author
                    required property string coverPath
                    required property string location
                    required property string requestTime
                    required property string approveTime
                    required property string borrowTime
                    required property string dueTime
                    required property string returnTime
                    required property string displayStatus
                    required property string statusText
                    required property string statusTone
                    required property int renewCount
                    required property string rejectReason
                    required property int overdueDays
                    required property string operatorName
                    required property bool canAdminReturn

                    width: recordList.width - 12
                    height: 226

                    AdminBorrowRecordCard {
                        anchors.fill: parent
                        recordId: recordDelegate.recordId
                        userName: recordDelegate.userName
                        userAccount: recordDelegate.userAccount
                        isbn: recordDelegate.isbn
                        title: recordDelegate.title
                        author: recordDelegate.author
                        coverPath: recordDelegate.coverPath
                        location: recordDelegate.location
                        requestTime: recordDelegate.requestTime
                        approveTime: recordDelegate.approveTime
                        borrowTime: recordDelegate.borrowTime
                        dueTime: recordDelegate.dueTime
                        returnTime: recordDelegate.returnTime
                        displayStatus: recordDelegate.displayStatus
                        statusText: recordDelegate.statusText
                        statusTone: recordDelegate.statusTone
                        renewCount: recordDelegate.renewCount
                        rejectReason: recordDelegate.rejectReason
                        overdueDays: recordDelegate.overdueDays
                        operatorName: recordDelegate.operatorName
                        canAdminReturn: recordDelegate.canAdminReturn

                        onConfirmReturnRequested: function(recordId, title) {
                            root.pendingReturnRecordId = recordId
                            root.pendingReturnTitle = title
                            returnConfirm.messageText = "确定将《" + title
                                    + "》标记为已归还吗？系统会立即恢复一册可借库存，并向读者发送通知。"
                            returnConfirm.open()
                        }
                    }
                }
            }

            Column {
                anchors.centerIn: parent
                width: Math.min(420, parent.width - 40)
                spacing: 12
                visible: !BorrowListModel.busy && BorrowListModel.count === 0

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 176
                    height: 132
                    source: searchField.text.length > 0
                            || statusCombo.currentIndex > 0
                            || startDateField.text.length > 0
                            || endDateField.text.length > 0
                            ? "qrc:/Resource/EmptyStates/empty_search.png"
                            : "qrc:/Resource/EmptyStates/empty_borrows.png"
                    fillMode: Image.PreserveAspectFit
                    mipmap: true
                }

                Text {
                    width: parent.width
                    text: "没有符合当前条件的借阅记录"
                    color: "#52605A"
                    font.pixelSize: 16
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                }

                Text {
                    width: parent.width
                    text: "调整状态、日期或搜索关键词后重新查询。"
                    color: "#8A9386"
                    font.pixelSize: 12
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
            }

            BusyIndicator {
                anchors.centerIn: parent
                running: BorrowListModel.busy
                visible: running
            }
        }
    }

    ConfirmActionPopup {
        id: returnConfirm
        titleText: "管理员确认归还"
        confirmText: "确认归还"
        destructive: false
        onConfirmed: {
            if (root.pendingReturnRecordId > 0)
                BorrowService.adminConfirmReturn(root.pendingReturnRecordId)
        }
    }

    FileDialog {
        id: exportDialog
        title: "导出当前筛选的借阅记录"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "csv"
        nameFilters: ["CSV 文件 (*.csv)"]
        onAccepted: BorrowListModel.exportCurrentRecords(selectedFile.toString())
    }
}
