import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    clip: true

    property int userId: 0
    property string account: ""
    property string name: ""
    property string className: ""
    property string email: ""
    property string phone: ""
    property string avatar: ""
    property string userStatus: "active"
    property int creditScore: 100
    property string memberLevel: "normal"
    property string createdAt: ""
    property string lastLoginAt: ""
    property string blacklistReason: ""
    property int currentBorrowCount: 0
    property int pendingCount: 0
    property int overdueCount: 0
    property int totalBorrowCount: 0

    signal editRequested()
    signal statusRequested()
    signal creditRequested()
    signal membershipRequested()
    signal detailRequested()

    implicitHeight: 216
    radius: 18
    color: "#F4FFFDF7"
    border.width: 1
    border.color: "#D8D2C3"

    function statusText() {
        if (userStatus === "blacklisted") return "黑名单"
        if (userStatus === "disabled") return "已禁用"
        return "正常"
    }

    function statusTone() {
        if (userStatus === "blacklisted") return "danger"
        if (userStatus === "disabled") return "warning"
        return "success"
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 16

        ColumnLayout {
            Layout.preferredWidth: 92
            Layout.fillHeight: true
            spacing: 9

            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: 70
                Layout.preferredHeight: 70
                radius: 35
                color: "#E3ECD9"
                clip: true

                Image {
                    anchors.fill: parent
                    anchors.margins: 3
                    source: root.avatar.length > 0 ? root.avatar : "qrc:/Resource/Images/default_avatar.png"
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                    cache: true
                }
            }

            Text {
                Layout.fillWidth: true
                text: root.account
                color: "#667064"
                font.pixelSize: 11
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
            }

            StatusBadge {
                Layout.alignment: Qt.AlignHCenter
                text: root.statusText()
                status: root.statusTone()
            }

            Item { Layout.fillHeight: true }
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
                    Layout.minimumWidth: 0
                    text: root.name
                    color: "#384238"
                    font.pixelSize: 18
                    font.weight: Font.Bold
                    elide: Text.ElideRight
                }

                Rectangle {
                    visible: root.memberLevel === "vip"
                    Layout.preferredWidth: visible ? 66 : 0
                    Layout.preferredHeight: 30
                    radius: 10
                    color: "#FFF1D8"
                    border.width: 1
                    border.color: "#D8B168"

                    RowLayout {
                        anchors.centerIn: parent
                        spacing: 4
                        Image {
                            Layout.preferredWidth: 15
                            Layout.preferredHeight: 15
                            source: "qrc:/Resource/Icons/icon_vip.svg"
                            fillMode: Image.PreserveAspectFit
                        }
                        Text {
                            text: "VIP"
                            color: "#9A682A"
                            font.pixelSize: 11
                            font.weight: Font.Bold
                        }
                    }
                }

                Rectangle {
                    Layout.preferredWidth: 96
                    Layout.preferredHeight: 32
                    radius: 10
                    color: root.creditScore >= 80 ? "#E5F1E7" : (root.creditScore >= 60 ? "#FAEEDC" : "#F8E5E2")
                    border.width: 1
                    border.color: root.creditScore >= 80 ? "#8FB29A" : (root.creditScore >= 60 ? "#D3A66F" : "#D7928B")
                    Text {
                        anchors.centerIn: parent
                        text: "信用 " + root.creditScore
                        color: root.creditScore >= 80 ? "#4E8A62" : (root.creditScore >= 60 ? "#9B672E" : "#A64743")
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 3
                columnSpacing: 22
                rowSpacing: 8

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1
                    Text { text: "班级 / 部门"; color: "#8A9386"; font.pixelSize: 10 }
                    Text { Layout.fillWidth: true; text: root.className.length > 0 ? root.className : "未填写"; color: "#52605A"; font.pixelSize: 12; elide: Text.ElideRight }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1
                    Text { text: "邮箱"; color: "#8A9386"; font.pixelSize: 10 }
                    Text { Layout.fillWidth: true; text: root.email.length > 0 ? root.email : "未填写"; color: "#52605A"; font.pixelSize: 12; elide: Text.ElideRight }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1
                    Text { text: "联系电话"; color: "#8A9386"; font.pixelSize: 10 }
                    Text { Layout.fillWidth: true; text: root.phone.length > 0 ? root.phone : "未填写"; color: "#52605A"; font.pixelSize: 12; elide: Text.ElideRight }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1
                    Text { text: "当前借阅 / 待审核"; color: "#8A9386"; font.pixelSize: 10 }
                    Text { text: root.currentBorrowCount + " / " + root.pendingCount; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1
                    Text { text: "逾期 / 累计借阅"; color: "#8A9386"; font.pixelSize: 10 }
                    Text { text: root.overdueCount + " / " + root.totalBorrowCount; color: root.overdueCount > 0 ? "#C75A55" : "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1
                    Text { text: "最近登录"; color: "#8A9386"; font.pixelSize: 10 }
                    Text { Layout.fillWidth: true; text: root.lastLoginAt; color: "#52605A"; font.pixelSize: 12; elide: Text.ElideRight }
                }
            }

            Text {
                Layout.fillWidth: true
                visible: root.userStatus !== "active" && root.blacklistReason.length > 0
                text: "状态原因：" + root.blacklistReason
                color: root.userStatus === "blacklisted" ? "#A64743" : "#9B672E"
                font.pixelSize: 11
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true
                text: "注册时间：" + root.createdAt
                color: "#8A9386"
                font.pixelSize: 10
                elide: Text.ElideRight
            }

            Item { Layout.fillHeight: true }
        }

        GridLayout {
            Layout.preferredWidth: 232
            Layout.alignment: Qt.AlignVCenter
            columns: 2
            columnSpacing: 8
            rowSpacing: 9

            AppButton {
                Layout.fillWidth: true
                text: "编辑资料"
                iconSource: "qrc:/Resource/Icons/icon_edit.svg"
                backgroundColor: "#FFF8F4EA"
                pressedColor: "#E3ECD9"
                textColor: "#526947"
                borderColor: "#A6B89A"
                borderWidth: 1
                onClicked: root.editRequested()
            }

            AppButton {
                Layout.fillWidth: true
                text: "借阅与书评"
                iconSource: "qrc:/Resource/Icons/icon_borrow_records.svg"
                backgroundColor: "#E8EFF5"
                pressedColor: "#D8E4EE"
                textColor: "#4E708E"
                borderColor: "#8EA8BE"
                borderWidth: 1
                onClicked: root.detailRequested()
            }

            AppButton {
                Layout.fillWidth: true
                text: "调整信用"
                iconSource: "qrc:/Resource/Icons/icon_ranking.svg"
                backgroundColor: "#FAEEDC"
                pressedColor: "#EED8B9"
                textColor: "#9B672E"
                borderColor: "#D3A66F"
                borderWidth: 1
                onClicked: root.creditRequested()
            }

            AppButton {
                Layout.fillWidth: true
                text: "账号状态"
                iconSource: "qrc:/Resource/Icons/icon_role.svg"
                backgroundColor: root.userStatus === "active" ? "#F8E5E2" : "#E5F1E7"
                pressedColor: root.userStatus === "active" ? "#EBCDC8" : "#D5E8D8"
                textColor: root.userStatus === "active" ? "#A64743" : "#4E8A62"
                borderColor: root.userStatus === "active" ? "#D7928B" : "#8FB29A"
                borderWidth: 1
                onClicked: root.statusRequested()
            }

            AppButton {
                Layout.columnSpan: 2
                Layout.fillWidth: true
                text: root.memberLevel === "vip" ? "管理 VIP 会员" : "设置 VIP 会员"
                iconSource: "qrc:/Resource/Icons/icon_vip.svg"
                backgroundColor: root.memberLevel === "vip" ? "#FFF1D8" : "#FFF8F4EA"
                pressedColor: "#EED8B9"
                textColor: "#9A682A"
                borderColor: "#D3A66F"
                borderWidth: 1
                onClicked: root.membershipRequested()
            }
        }
    }
}
