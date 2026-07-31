import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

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

    signal confirmReturnRequested(int recordId, string title)

    implicitHeight: 226
    radius: 18
    color: "#EFFFFDF7"
    border.width: 1
    border.color: root.displayStatus === "overdue" ? "#D9AAA3" : "#D8D2C3"
    clip: true

    RowLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 16

        Rectangle {
            Layout.preferredWidth: 100
            Layout.fillHeight: true
            radius: 11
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
            Layout.minimumWidth: 0
            spacing: 7

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Text {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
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
                Layout.minimumWidth: 0
                text: root.author
                      + (root.isbn.length > 0 ? "  ·  ISBN " + root.isbn : "")
                      + (root.location.length > 0 ? "  ·  " + root.location : "")
                color: "#788174"
                font.pixelSize: 12
                elide: Text.ElideRight
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 38
                radius: 10
                color: "#EEF3EFE6"

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 11
                    anchors.rightMargin: 11
                    spacing: 9

                    Image {
                        Layout.preferredWidth: 17
                        Layout.preferredHeight: 17
                        source: "qrc:/Resource/Icons/icon_account.svg"
                        fillMode: Image.PreserveAspectFit
                    }

                    Text {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        text: "读者：" + root.userName + "（" + root.userAccount + "）"
                        color: "#526052"
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }

                    Text {
                        text: "处理人：" + (root.operatorName.length > 0 ? root.operatorName : "--")
                        color: "#7A7467"
                        font.pixelSize: 11
                        elide: Text.ElideRight
                        Layout.maximumWidth: 180
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                columns: 3
                columnSpacing: 18
                rowSpacing: 6

                Text {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: "申请：" + (root.requestTime.length > 0 ? root.requestTime : "--")
                    color: "#657064"
                    font.pixelSize: 11
                    elide: Text.ElideRight
                }
                Text {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: "批准：" + (root.approveTime.length > 0 ? root.approveTime : "--")
                    color: "#657064"
                    font.pixelSize: 11
                    elide: Text.ElideRight
                }
                Text {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: "借出：" + (root.borrowTime.length > 0 ? root.borrowTime : "--")
                    color: "#657064"
                    font.pixelSize: 11
                    elide: Text.ElideRight
                }
                Text {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: "应还：" + (root.dueTime.length > 0 ? root.dueTime : "--")
                    color: root.overdueDays > 0 && root.returnTime.length === 0 ? "#C75A55" : "#657064"
                    font.pixelSize: 11
                    font.weight: root.overdueDays > 0 && root.returnTime.length === 0 ? Font.DemiBold : Font.Normal
                    elide: Text.ElideRight
                }
                Text {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: "归还：" + (root.returnTime.length > 0 ? root.returnTime : "--")
                    color: "#657064"
                    font.pixelSize: 11
                    elide: Text.ElideRight
                }
                Text {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: "续借 " + root.renewCount + "/1"
                          + (root.overdueDays > 0 ? "  ·  逾期 " + root.overdueDays + " 天" : "")
                    color: root.overdueDays > 0 ? "#C75A55" : "#657064"
                    font.pixelSize: 11
                    font.weight: root.overdueDays > 0 ? Font.DemiBold : Font.Normal
                    elide: Text.ElideRight
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: root.rejectReason.length > 0 ? 32 : 0
                visible: root.rejectReason.length > 0
                radius: 8
                color: "#F8E5E2"

                Text {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    text: "处理说明：" + root.rejectReason
                    color: "#A35B50"
                    font.pixelSize: 11
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }
            }

            Item { Layout.fillHeight: true }
        }

        Rectangle {
            Layout.preferredWidth: 146
            Layout.fillHeight: true
            radius: 12
            color: "#D9F8F4EA"
            border.width: 1
            border.color: "#DED5C5"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 9

                Text {
                    Layout.fillWidth: true
                    text: "借阅编号 #" + root.recordId
                    color: "#7A7467"
                    font.pixelSize: 11
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 56
                    radius: 10
                    color: root.overdueDays > 0 ? "#F8E5E2" : "#EEF3EFE6"

                    Column {
                        anchors.centerIn: parent
                        spacing: 2

                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: root.overdueDays > 0 ? root.overdueDays : root.renewCount
                            color: root.overdueDays > 0 ? "#C75A55" : "#718A63"
                            font.pixelSize: 20
                            font.weight: Font.Bold
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: root.overdueDays > 0 ? "逾期天数" : "续借次数"
                            color: "#7A7467"
                            font.pixelSize: 10
                        }
                    }
                }

                Item { Layout.fillHeight: true }

                AppButton {
                    Layout.fillWidth: true
                    visible: root.canAdminReturn
                    text: "确认归还"
                    iconSource: "qrc:/Resource/Icons/icon_return.svg"
                    backgroundColor: "#718A63"
                    pressedColor: "#526947"
                    textColor: "#FFFFFF"
                    borderColor: "#526947"
                    borderWidth: 1
                    loading: BorrowService.busy
                    onClicked: root.confirmReturnRequested(root.recordId, root.title)
                }

                Text {
                    Layout.fillWidth: true
                    visible: !root.canAdminReturn
                    text: root.displayStatus === "returned" ? "借阅流程已完成"
                        : root.displayStatus === "rejected" ? "申请已结束"
                        : root.displayStatus === "pending" ? "请前往借阅审核"
                        : root.displayStatus === "renew_pending" ? "续借等待审核"
                        : "无需归还操作"
                    color: "#8A9386"
                    font.pixelSize: 11
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
            }
        }
    }
}
