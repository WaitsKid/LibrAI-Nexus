import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: root
    property int userId: 0
    property string readerName: ""
    property string account: ""
    property string currentStatus: "active"
    signal submitRequested(int userId, string status, string reason)

    readonly property var statusValues: ["active", "disabled", "blacklisted"]

    function openForUser(userData) {
        userId = userData.userId
        readerName = userData.name || ""
        account = userData.account || ""
        currentStatus = userData.userStatus || "active"
        statusCombo.currentIndex = Math.max(0, statusValues.indexOf(currentStatus))
        reasonArea.text = userData.blacklistReason || ""
        open()
    }

    parent: Overlay.overlay
    width: Math.min(560, parent ? parent.width - 40 : 560)
    height: 440
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    modal: true; focus: true; padding: 0; closePolicy: Popup.CloseOnEscape
    background: Rectangle { radius: 18; color: "#FFFDF7"; border.width: 1; border.color: "#D8D2C3" }

    contentItem: ColumnLayout {
        spacing: 0
        RowLayout {
            Layout.fillWidth: true; Layout.preferredHeight: 66; Layout.leftMargin: 22; Layout.rightMargin: 18
            Text { text: "修改账号状态"; color: "#384238"; font.pixelSize: 18; font.weight: Font.Bold }
            Item { Layout.fillWidth: true }
            Button {
                id: closeButton; Layout.preferredWidth: 34; Layout.preferredHeight: 34; flat: true; hoverEnabled: false
                onClicked: root.close()
                contentItem: Image { source: "qrc:/Resource/Icons/icon_close.svg"; fillMode: Image.PreserveAspectFit; opacity: 0.72 }
                background: Rectangle { radius: 9; color: closeButton.down ? "#E3ECD9" : "transparent" }
            }
        }
        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: "#E5DFD2" }
        ColumnLayout {
            Layout.fillWidth: true; Layout.fillHeight: true; Layout.margins: 22; spacing: 14
            Text {
                Layout.fillWidth: true
                text: "读者：" + root.readerName + "（" + root.account + "）"
                color: "#667064"; font.pixelSize: 13; elide: Text.ElideRight
            }
            ColumnLayout {
                Layout.fillWidth: true; spacing: 6
                Text { text: "目标状态"; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                AppComboBox {
                    id: statusCombo
                    Layout.fillWidth: true
                    model: ["正常", "禁用", "黑名单"]
                }
            }
            ColumnLayout {
                Layout.fillWidth: true; spacing: 6
                Text { text: statusCombo.currentIndex === 0 ? "恢复说明（可选）" : "状态原因 *"; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: 112; radius: 12
                    color: "#FFFDF7"; border.width: reasonArea.activeFocus ? 1.5 : 1; border.color: reasonArea.activeFocus ? "#718A63" : "#D8D2C3"
                    TextArea {
                        id: reasonArea
                        anchors.fill: parent; anchors.margins: 6
                        placeholderText: statusCombo.currentIndex === 0 ? "例如：问题已经处理，恢复正常使用" : "说明禁用或加入黑名单的原因"
                        color: "#384238"; placeholderTextColor: "#8A9386"; font.pixelSize: 13; wrapMode: TextArea.Wrap; hoverEnabled: false; background: null
                    }
                }
            }
            Text {
                Layout.fillWidth: true
                text: "禁用或黑名单账号将无法登录；尚未归还的借阅记录会保留。未审核的普通借阅申请会自动拒绝。"
                color: "#9B672E"; font.pixelSize: 11; wrapMode: Text.Wrap
            }
            Item { Layout.fillHeight: true }
            RowLayout {
                Layout.fillWidth: true; spacing: 10
                Item { Layout.fillWidth: true }
                AppButton { text: "取消"; backgroundColor: "#FFF8F4EA"; pressedColor: "#E3ECD9"; textColor: "#526947"; borderColor: "#A6B89A"; borderWidth: 1; onClicked: root.close() }
                AppButton {
                    text: "确认修改"; loading: AdminUserService.busy
                    backgroundColor: statusCombo.currentIndex === 0 ? "#718A63" : "#C75A55"
                    pressedColor: statusCombo.currentIndex === 0 ? "#526947" : "#A64743"
                    textColor: "#FFFFFF"; borderColor: statusCombo.currentIndex === 0 ? "#526947" : "#A64743"; borderWidth: 1
                    onClicked: root.submitRequested(root.userId, root.statusValues[statusCombo.currentIndex], reasonArea.text)
                }
            }
        }
    }
}
