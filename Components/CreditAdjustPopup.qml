import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: root
    property int userId: 0
    property string readerName: ""
    property int currentScore: 100
    signal submitRequested(int userId, int score, string reason)

    function openForUser(userData) {
        userId = userData.userId
        readerName = userData.name || ""
        currentScore = userData.creditScore
        scoreField.text = String(currentScore)
        reasonArea.text = ""
        open()
    }

    parent: Overlay.overlay
    width: Math.min(540, parent ? parent.width - 40 : 540)
    height: 400
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    modal: true; focus: true; padding: 0; closePolicy: Popup.CloseOnEscape
    background: Rectangle { radius: 18; color: "#FFFDF7"; border.width: 1; border.color: "#D8D2C3" }

    contentItem: ColumnLayout {
        spacing: 0
        RowLayout {
            Layout.fillWidth: true; Layout.preferredHeight: 66; Layout.leftMargin: 22; Layout.rightMargin: 18
            Text { text: "调整信用分"; color: "#384238"; font.pixelSize: 18; font.weight: Font.Bold }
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
            Text { text: "读者：" + root.readerName + "　当前信用分：" + root.currentScore; color: "#667064"; font.pixelSize: 13 }
            ColumnLayout {
                Layout.fillWidth: true; spacing: 6
                Text { text: "调整后信用分（0～100）*"; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                AppTextField { id: scoreField; Layout.fillWidth: true; iconSource: "qrc:/Resource/Icons/icon_ranking.svg"; validator: IntValidator { bottom: 0; top: 100 } }
            }
            ColumnLayout {
                Layout.fillWidth: true; spacing: 6
                Text { text: "调整原因 *"; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: 100; radius: 12
                    color: "#FFFDF7"; border.width: reasonArea.activeFocus ? 1.5 : 1; border.color: reasonArea.activeFocus ? "#718A63" : "#D8D2C3"
                    TextArea {
                        id: reasonArea; anchors.fill: parent; anchors.margins: 6
                        placeholderText: "例如：逾期归还扣 10 分，主动纠正恢复 5 分"
                        color: "#384238"; placeholderTextColor: "#8A9386"; font.pixelSize: 13; wrapMode: TextArea.Wrap; hoverEnabled: false; background: null
                    }
                }
            }
            Item { Layout.fillHeight: true }
            RowLayout {
                Layout.fillWidth: true; spacing: 10
                Item { Layout.fillWidth: true }
                AppButton { text: "取消"; backgroundColor: "#FFF8F4EA"; pressedColor: "#E3ECD9"; textColor: "#526947"; borderColor: "#A6B89A"; borderWidth: 1; onClicked: root.close() }
                AppButton {
                    text: "保存信用分"; loading: AdminUserService.busy
                    backgroundColor: "#718A63"; pressedColor: "#526947"; textColor: "#FFFFFF"; borderColor: "#526947"; borderWidth: 1
                    onClicked: root.submitRequested(root.userId, Number(scoreField.text), reasonArea.text)
                }
            }
        }
    }
}
