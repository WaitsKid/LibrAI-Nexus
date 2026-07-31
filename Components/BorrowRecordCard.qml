import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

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

    signal returnRequested(int recordId)
    signal renewRequested(int recordId)

    height: 204
    implicitHeight: 204
    radius: 18
    color: "#F2FFFDF7"
    border.width: 1
    border.color: "#D8D2C3"

    RowLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 16

        Rectangle {
            Layout.preferredWidth: 108
            Layout.preferredHeight: 164
            radius: 10
            color: "#EEE9DD"
            border.width: 1
            border.color: "#D8D2C3"
            clip: true

            Image {
                anchors.fill: parent
                source: root.coverPath.length > 0
                        ? root.coverPath
                        : "qrc:/Resource/Images/default_book_cover.png"
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                cache: true
                mipmap: true
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Text {
                    Layout.fillWidth: true
                    text: "《" + root.title + "》"
                    color: "#384238"
                    font.pixelSize: 18
                    font.weight: Font.Bold
                    elide: Text.ElideRight
                }

                StatusBadge {
                    text: root.statusText
                    status: root.statusTone
                }
            }

            Text {
                Layout.fillWidth: true
                text: "作者：" + root.author
                      + (root.location.length > 0 ? "    馆藏位置：" + root.location : "")
                color: "#657064"
                font.pixelSize: 13
                elide: Text.ElideRight
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 30
                rowSpacing: 7

                Text {
                    Layout.fillWidth: true
                    text: "申请时间：" + (root.requestTime.length > 0 ? root.requestTime : "--")
                    color: "#657064"
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }

                Text {
                    Layout.fillWidth: true
                    text: "借出时间：" + (root.borrowTime.length > 0 ? root.borrowTime : "--")
                    color: "#657064"
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }

                Text {
                    Layout.fillWidth: true
                    text: "应还时间：" + (root.dueTime.length > 0 ? root.dueTime : "--")
                    color: root.displayStatus === "overdue" ? "#C75A55" : "#657064"
                    font.pixelSize: 12
                    font.weight: root.displayStatus === "overdue" ? Font.DemiBold : Font.Normal
                    elide: Text.ElideRight
                }

                Text {
                    Layout.fillWidth: true
                    text: root.returnTime.length > 0
                          ? "归还时间：" + root.returnTime
                          : root.displayStatus === "overdue"
                            ? "已逾期：" + root.overdueDays + " 天"
                            : root.displayStatus === "borrowed"
                              ? "剩余时间：" + root.daysRemaining + " 天"
                              : "续借次数：" + root.renewCount + "/1"
                    color: root.displayStatus === "overdue" ? "#C75A55" : "#657064"
                    font.pixelSize: 12
                    font.weight: root.displayStatus === "overdue" ? Font.DemiBold : Font.Normal
                    elide: Text.ElideRight
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: root.rejectReason.length > 0 ? 36 : 0
                visible: root.rejectReason.length > 0
                radius: 9
                color: "#F8E5E2"

                Text {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    text: "管理员处理说明：" + root.rejectReason
                    color: "#A35B50"
                    font.pixelSize: 12
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }
            }

            Item { Layout.fillHeight: true }
        }

        Rectangle {
            Layout.preferredWidth: 148
            Layout.fillHeight: true
            radius: 12
            color: "#D9F8F4EA"
            border.width: 1
            border.color: "#DED5C5"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 10

                Text {
                    Layout.fillWidth: true
                    text: "借阅编号 #" + root.recordId
                    color: "#7A7467"
                    font.pixelSize: 11
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                }

                Item { Layout.fillHeight: true }

                AppButton {
                    Layout.fillWidth: true
                    visible: root.canRenew
                    text: "申请续借"
                    iconSource: "qrc:/Resource/Icons/icon_renew.svg"
                    backgroundColor: "#FFF8F4EA"
                    pressedColor: "#E3ECD9"
                    textColor: "#526947"
                    borderColor: "#A6B89A"
                    borderWidth: 1
                    onClicked: root.renewRequested(root.recordId)
                }

                AppButton {
                    Layout.fillWidth: true
                    visible: root.canReturn
                    text: "申请归还"
                    iconSource: "qrc:/Resource/Icons/icon_return.svg"
                    backgroundColor: "#718A63"
                    pressedColor: "#526947"
                    textColor: "#FFFFFF"
                    borderColor: "#526947"
                    borderWidth: 1
                    onClicked: root.returnRequested(root.recordId)
                }

                Text {
                    Layout.fillWidth: true
                    visible: !root.canRenew && !root.canReturn
                    text: root.displayStatus === "pending" ? "等待管理员审核"
                        : root.displayStatus === "return_pending" ? "等待确认归还"
                        : root.displayStatus === "renew_pending" ? "等待续借审核"
                        : root.displayStatus === "returned" ? "本次借阅已结束"
                        : root.displayStatus === "rejected" ? "本次申请未通过"
                        : root.displayStatus === "overdue" ? "请尽快申请归还"
                        : ""
                    color: root.displayStatus === "overdue" ? "#C75A55" : "#8A9386"
                    font.pixelSize: 12
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
            }
        }
    }
}
