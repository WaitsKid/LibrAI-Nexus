import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: root

    property int userId: 0
    property string account: ""
    signal submitRequested(int userId, string name, string className, string email, string phone)

    function openForUser(userData) {
        userId = userData.userId
        account = userData.account || ""
        nameField.text = userData.name || ""
        classField.text = userData.className || ""
        emailField.text = userData.email || ""
        phoneField.text = userData.phone || ""
        open()
    }

    parent: Overlay.overlay
    width: Math.min(620, parent ? parent.width - 40 : 620)
    height: 510
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    modal: true
    focus: true
    padding: 0
    closePolicy: Popup.CloseOnEscape

    background: Rectangle { radius: 18; color: "#FFFDF7"; border.width: 1; border.color: "#D8D2C3" }

    contentItem: ColumnLayout {
        spacing: 0
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 66
            Layout.leftMargin: 22
            Layout.rightMargin: 18
            Text { text: "编辑读者资料"; color: "#384238"; font.pixelSize: 18; font.weight: Font.Bold }
            Item { Layout.fillWidth: true }
            Button {
                id: closeButton
                Layout.preferredWidth: 34; Layout.preferredHeight: 34
                flat: true; hoverEnabled: false
                onClicked: root.close()
                contentItem: Image { source: "qrc:/Resource/Icons/icon_close.svg"; fillMode: Image.PreserveAspectFit; opacity: 0.72 }
                background: Rectangle { radius: 9; color: closeButton.down ? "#E3ECD9" : "transparent" }
            }
        }
        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: "#E5DFD2" }

        ColumnLayout {
            Layout.fillWidth: true; Layout.fillHeight: true
            Layout.margins: 22
            spacing: 13

            ColumnLayout {
                Layout.fillWidth: true; spacing: 5
                Text { text: "读者账号"; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                AppTextField { Layout.fillWidth: true; text: root.account; readOnly: true; iconSource: "qrc:/Resource/Icons/icon_account.svg" }
            }
            ColumnLayout {
                Layout.fillWidth: true; spacing: 5
                Text { text: "姓名 *"; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                AppTextField { id: nameField; Layout.fillWidth: true; maximumLength: 40; iconSource: "qrc:/Resource/Icons/icon_profile.svg" }
            }
            RowLayout {
                Layout.fillWidth: true; spacing: 12
                ColumnLayout {
                    Layout.fillWidth: true; spacing: 5
                    Text { text: "班级 / 部门"; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                    AppTextField { id: classField; Layout.fillWidth: true; maximumLength: 60; iconSource: "qrc:/Resource/Icons/icon_class.svg" }
                }
                ColumnLayout {
                    Layout.fillWidth: true; spacing: 5
                    Text { text: "联系电话"; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                    AppTextField { id: phoneField; Layout.fillWidth: true; maximumLength: 20; iconSource: "qrc:/Resource/Icons/icon_phone.svg" }
                }
            }
            ColumnLayout {
                Layout.fillWidth: true; spacing: 5
                Text { text: "邮箱"; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                AppTextField { id: emailField; Layout.fillWidth: true; maximumLength: 120; iconSource: "qrc:/Resource/Icons/icon_email.svg" }
            }
            Item { Layout.fillHeight: true }
            RowLayout {
                Layout.fillWidth: true; spacing: 10
                Item { Layout.fillWidth: true }
                AppButton {
                    text: "取消"; backgroundColor: "#FFF8F4EA"; pressedColor: "#E3ECD9"; textColor: "#526947"; borderColor: "#A6B89A"; borderWidth: 1
                    onClicked: root.close()
                }
                AppButton {
                    text: "保存资料"; loading: AdminUserService.busy
                    backgroundColor: "#718A63"; pressedColor: "#526947"; textColor: "#FFFFFF"; borderColor: "#526947"; borderWidth: 1
                    onClicked: root.submitRequested(root.userId, nameField.text, classField.text, emailField.text, phoneField.text)
                }
            }
        }
    }
}
