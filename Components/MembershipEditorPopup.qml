import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: root

    property int userId: 0
    property string readerName: ""
    property string account: ""
    property string currentLevel: "normal"

    signal submitRequested(int userId, string memberLevel, string reason)

    readonly property var levelValues: ["normal", "vip"]

    function openForUser(userData) {
        userId = userData.userId
        readerName = userData.name || ""
        account = userData.account || ""
        currentLevel = userData.memberLevel || "normal"
        levelCombo.currentIndex = currentLevel === "vip" ? 1 : 0
        reasonArea.text = ""
        open()
    }

    parent: Overlay.overlay
    width: Math.min(540, parent ? parent.width - 40 : 540)
    height: 430
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    modal: true
    focus: true
    padding: 0
    closePolicy: Popup.CloseOnEscape

    background: Rectangle {
        radius: 18
        color: "#FFFDF7"
        border.width: 1
        border.color: "#D8D2C3"
    }

    contentItem: ColumnLayout {
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 66
            Layout.leftMargin: 22
            Layout.rightMargin: 18

            Text {
                text: "设置会员等级"
                color: "#384238"
                font.pixelSize: 18
                font.weight: Font.Bold
            }

            Item { Layout.fillWidth: true }

            Button {
                id: closeButton
                Layout.preferredWidth: 34
                Layout.preferredHeight: 34
                flat: true
                hoverEnabled: false
                onClicked: root.close()

                contentItem: Image {
                    source: "qrc:/Resource/Icons/icon_close.svg"
                    fillMode: Image.PreserveAspectFit
                    opacity: 0.72
                }

                background: Rectangle {
                    radius: 9
                    color: closeButton.down ? "#E3ECD9" : "transparent"
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: "#E5DFD2"
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 22
            spacing: 14

            Text {
                Layout.fillWidth: true
                text: "读者：" + root.readerName + "（" + root.account + "）"
                color: "#667064"
                font.pixelSize: 13
                elide: Text.ElideRight
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 62
                radius: 13
                color: root.currentLevel === "vip" ? "#FFF1D8" : "#F5F0E4"
                border.width: 1
                border.color: root.currentLevel === "vip" ? "#D8B168" : "#D8D2C3"

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 16
                    anchors.rightMargin: 16
                    spacing: 10

                    Image {
                        Layout.preferredWidth: 24
                        Layout.preferredHeight: 24
                        source: "qrc:/Resource/Icons/icon_vip.svg"
                        fillMode: Image.PreserveAspectFit
                    }

                    Text {
                        Layout.fillWidth: true
                        text: root.currentLevel === "vip" ? "当前为 VIP 会员，可享受九折购书优惠" : "当前为普通会员，按原价结算"
                        color: root.currentLevel === "vip" ? "#9A682A" : "#667064"
                        font.pixelSize: 12
                        wrapMode: Text.Wrap
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6

                Text {
                    text: "目标会员等级"
                    color: "#52605A"
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                }

                AppComboBox {
                    id: levelCombo
                    Layout.fillWidth: true
                    model: ["普通会员", "VIP 会员"]
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6

                Text {
                    text: "变更说明（可选）"
                    color: "#52605A"
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 92
                    radius: 12
                    color: "#FFFDF7"
                    border.width: reasonArea.activeFocus ? 1.5 : 1
                    border.color: reasonArea.activeFocus ? "#718A63" : "#D8D2C3"

                    TextArea {
                        id: reasonArea
                        anchors.fill: parent
                        anchors.margins: 6
                        placeholderText: "例如：活动赠送 VIP，或会员资格到期"
                        color: "#384238"
                        placeholderTextColor: "#8A9386"
                        font.pixelSize: 13
                        wrapMode: TextArea.Wrap
                        hoverEnabled: false
                        background: null
                    }
                }
            }

            Item { Layout.fillHeight: true }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Item { Layout.fillWidth: true }

                AppButton {
                    text: "取消"
                    backgroundColor: "#FFF8F4EA"
                    pressedColor: "#E3ECD9"
                    textColor: "#526947"
                    borderColor: "#A6B89A"
                    borderWidth: 1
                    onClicked: root.close()
                }

                AppButton {
                    text: levelCombo.currentIndex === 1 ? "设为 VIP" : "设为普通会员"
                    loading: AdminUserService.busy
                    backgroundColor: levelCombo.currentIndex === 1 ? "#C68A34" : "#718A63"
                    pressedColor: levelCombo.currentIndex === 1 ? "#9A682A" : "#526947"
                    textColor: "#FFFFFF"
                    borderColor: levelCombo.currentIndex === 1 ? "#9A682A" : "#526947"
                    borderWidth: 1
                    onClicked: root.submitRequested(root.userId,
                                                    root.levelValues[levelCombo.currentIndex],
                                                    reasonArea.text)
                }
            }
        }
    }
}
