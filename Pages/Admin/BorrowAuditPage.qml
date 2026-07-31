import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    signal feedback(string message, string kind)

    property int rejectingRecordId: 0
    property string rejectingBookTitle: ""
    property string rejectingTypeText: ""

    function loadCurrent() {
        BorrowListModel.loadAudit(
            typeCombo.currentValue || "all",
            searchField.text
        )
    }

    function openRejectDialog(recordId, bookTitle, requestTypeText) {
        root.rejectingRecordId = recordId
        root.rejectingBookTitle = bookTitle
        root.rejectingTypeText = requestTypeText
        rejectReasonArea.text = ""
        rejectDialog.open()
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
            rejectDialog.close()
            root.feedback(message, "success")
            root.loadCurrent()
            BookListModel.refresh()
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
                    { "title": "借阅申请", "value": BorrowListModel.borrowRequestCount, "hint": "批准后扣减库存", "tone": "#4E8A62", "background": "#E5F1E7" },
                    { "title": "归还确认", "value": BorrowListModel.returnRequestCount, "hint": "确认后恢复库存", "tone": "#6689A6", "background": "#E4EDF3" },
                    { "title": "续借申请", "value": BorrowListModel.renewRequestCount, "hint": "按当前规则延长借期", "tone": "#B87935", "background": "#FAEEDC" }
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
                    placeholderText: "搜索图书、作者、读者姓名或账号"
                    onAccepted: root.loadCurrent()
                }

                AppComboBox {
                    id: typeCombo
                    Layout.preferredWidth: 164
                    model: [
                        { "name": "全部待办", "value": "all" },
                        { "name": "借阅申请", "value": "borrow" },
                        { "name": "归还确认", "value": "return" },
                        { "name": "续借申请", "value": "renew" }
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
                id: auditList
                anchors.fill: parent
                clip: true
                spacing: 12
                model: BorrowListModel
                visible: BorrowListModel.count > 0
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { }

                delegate: Item {
                    id: auditDelegate

                    required property int recordId
                    required property string userName
                    required property string userAccount
                    required property string title
                    required property string author
                    required property string coverPath
                    required property string location
                    required property string requestTime
                    required property string borrowTime
                    required property string dueTime
                    required property string requestType
                    required property string requestTypeText
                    required property int renewCount
                    required property int availableCount
                    required property int totalCount
                    required property int overdueDays

                    width: auditList.width - 12
                    height: 218

                    BorrowAuditCard {
                        anchors.fill: parent
                        recordId: auditDelegate.recordId
                        userName: auditDelegate.userName
                        userAccount: auditDelegate.userAccount
                        title: auditDelegate.title
                        author: auditDelegate.author
                        coverPath: auditDelegate.coverPath
                        location: auditDelegate.location
                        requestTime: auditDelegate.requestTime
                        borrowTime: auditDelegate.borrowTime
                        dueTime: auditDelegate.dueTime
                        requestType: auditDelegate.requestType
                        requestTypeText: auditDelegate.requestTypeText
                        renewCount: auditDelegate.renewCount
                        availableCount: auditDelegate.availableCount
                        totalCount: auditDelegate.totalCount
                        overdueDays: auditDelegate.overdueDays

                        onApproveRequested: function(targetRecordId) {
                            BorrowService.approveAudit(targetRecordId)
                        }
                        onRejectRequested: function(targetRecordId, bookTitle, requestTypeText) {
                            root.openRejectDialog(targetRecordId, bookTitle, requestTypeText)
                        }
                    }
                }
            }

            Column {
                anchors.centerIn: parent
                width: 380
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
                    text: "当前没有待处理的借阅事项"
                    color: "#526052"
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                }

                Text {
                    width: parent.width
                    text: "新的借阅、归还或续借申请会显示在这里"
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

    Dialog {
        id: rejectDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 520
        modal: true
        closePolicy: Popup.CloseOnEscape
        padding: 0

        background: Rectangle {
            radius: 18
            color: "#FFFDF7"
            border.width: 1
            border.color: "#D8D2C3"
        }

        contentItem: ColumnLayout {
            spacing: 14

            Text {
                Layout.fillWidth: true
                Layout.leftMargin: 22
                Layout.rightMargin: 22
                Layout.topMargin: 20
                text: "拒绝" + root.rejectingTypeText
                color: "#384238"
                font.pixelSize: 19
                font.weight: Font.Bold
            }

            Text {
                Layout.fillWidth: true
                Layout.leftMargin: 22
                Layout.rightMargin: 22
                text: "图书：《" + root.rejectingBookTitle + "》"
                color: "#657064"
                font.pixelSize: 13
                elide: Text.ElideRight
            }

            TextArea {
                id: rejectReasonArea
                Layout.fillWidth: true
                Layout.preferredHeight: 128
                Layout.leftMargin: 22
                Layout.rightMargin: 22
                placeholderText: "请输入拒绝原因，读者会在通知和借阅记录中看到"
                wrapMode: TextArea.Wrap
                color: "#384238"
                font.pixelSize: 13
                leftPadding: 12
                rightPadding: 12
                topPadding: 10
                bottomPadding: 10
                background: Rectangle {
                    radius: 12
                    color: "#FAF7EF"
                    border.width: 1
                    border.color: rejectReasonArea.activeFocus ? "#718A63" : "#D8D2C3"
                }
            }

            Text {
                Layout.fillWidth: true
                Layout.leftMargin: 22
                Layout.rightMargin: 22
                text: rejectReasonArea.text.length + "/240"
                color: rejectReasonArea.text.length > 240 ? "#C75A55" : "#8A9386"
                font.pixelSize: 11
                horizontalAlignment: Text.AlignRight
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 22
                Layout.rightMargin: 22
                Layout.bottomMargin: 20
                spacing: 10

                Item { Layout.fillWidth: true }

                AppButton {
                    text: "取消"
                    backgroundColor: "#FFF8F4EA"
                    pressedColor: "#E8E1D3"
                    textColor: "#657064"
                    borderColor: "#CFC7B7"
                    borderWidth: 1
                    onClicked: rejectDialog.close()
                }

                AppButton {
                    text: "确认拒绝"
                    backgroundColor: "#B95F58"
                    pressedColor: "#954841"
                    textColor: "#FFFFFF"
                    borderColor: "#954841"
                    borderWidth: 1
                    loading: BorrowService.busy
                    onClicked: BorrowService.rejectAudit(root.rejectingRecordId, rejectReasonArea.text)
                }
            }
        }
    }
}
