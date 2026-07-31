import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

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

    signal approveRequested(int recordId)
    signal rejectRequested(int recordId, string title, string requestTypeText)

    implicitHeight: 218
    radius: 18
    color: "#EFFFFDF7"
    border.width: 1
    border.color: requestType === "borrow" ? "#C9D7BE"
                 : requestType === "return" ? "#BFD3DB"
                 : "#DFCDAF"

    RowLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 16

        Rectangle {
            Layout.preferredWidth: 104
            Layout.fillHeight: true
            radius: 10
            color: "#EEE9DD"
            clip: true

            Image {
                anchors.fill: parent
                source: root.coverPath
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                cache: true
                mipmap: true
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumWidth: 0
            spacing: 6

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Text {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: root.title
                    color: "#384238"
                    font.pixelSize: 18
                    font.weight: Font.Bold
                    elide: Text.ElideRight
                }

                StatusBadge {
                    text: root.requestTypeText
                    status: root.requestType === "return" ? "info" : "warning"
                }
            }

            Text {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                text: root.author + (root.location.length > 0 ? "  ·  馆藏位置 " + root.location : "  ·  馆藏位置 --")
                color: "#788174"
                font.pixelSize: 13
                elide: Text.ElideRight
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 40
                radius: 10
                color: "#EEF3EFE6"

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 12

                    Image {
                        Layout.preferredWidth: 18
                        Layout.preferredHeight: 18
                        source: "qrc:/Resource/Icons/icon_account.svg"
                        fillMode: Image.PreserveAspectFit
                    }

                    Text {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        text: "读者：" + root.userName + "（" + root.userAccount + "）"
                        color: "#526052"
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }

                    Text {
                        text: "可借库存 " + root.availableCount + " / " + root.totalCount
                        color: root.availableCount > 0 ? "#4E8A62" : "#C75A55"
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                columns: 3
                columnSpacing: 18
                rowSpacing: 5

                Text {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: "申请编号：#" + root.recordId
                    color: "#657064"
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }
                Text {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: "提交时间：" + (root.requestTime.length > 0 ? root.requestTime : "--")
                    color: "#657064"
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }
                Text {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: "续借次数：" + root.renewCount + "/1"
                    color: "#657064"
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }
                Text {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: "借出时间：" + (root.borrowTime.length > 0 ? root.borrowTime : "--")
                    color: "#657064"
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }
                Text {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: "应还时间：" + (root.dueTime.length > 0 ? root.dueTime : "--")
                    color: root.overdueDays > 0 ? "#C75A55" : "#657064"
                    font.pixelSize: 12
                    font.weight: root.overdueDays > 0 ? Font.DemiBold : Font.Normal
                    elide: Text.ElideRight
                }
                Text {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: root.overdueDays > 0 ? "逾期天数：" + root.overdueDays + " 天" : "逾期天数：0 天"
                    color: root.overdueDays > 0 ? "#C75A55" : "#657064"
                    font.pixelSize: 12
                    font.weight: root.overdueDays > 0 ? Font.DemiBold : Font.Normal
                    elide: Text.ElideRight
                }
            }

            Item { Layout.fillHeight: true }
        }

        ColumnLayout {
            Layout.preferredWidth: 128
            Layout.alignment: Qt.AlignVCenter
            spacing: 10

            AppButton {
                Layout.fillWidth: true
                text: root.requestType === "return" ? "确认归还" : "批准申请"
                iconSource: "qrc:/Resource/Icons/icon_success.svg"
                backgroundColor: "#718A63"
                pressedColor: "#526947"
                textColor: "#FFFFFF"
                borderColor: "#526947"
                borderWidth: 1
                loading: BorrowService.busy
                onClicked: root.approveRequested(root.recordId)
            }

            AppButton {
                Layout.fillWidth: true
                text: "拒绝"
                iconSource: "qrc:/Resource/Icons/icon_close.svg"
                backgroundColor: "#FFF8F4EA"
                pressedColor: "#F2D8D3"
                textColor: "#A6534D"
                borderColor: "#D9AAA3"
                borderWidth: 1
                enabled: !BorrowService.busy
                onClicked: root.rejectRequested(root.recordId, root.title, root.requestTypeText)
            }
        }
    }
}
