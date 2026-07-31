import QtQuick
import QtQuick.Controls

Popup {
    id: root

    property string message: ""
    property string kind: "info"

    parent: Overlay.overlay
    width: Math.min(430, messageText.implicitWidth + 76)
    height: Math.max(54, messageText.implicitHeight + 26)
    x: parent ? parent.width - width - 26 : 0
    y: 26
    padding: 0
    modal: false
    focus: false
    closePolicy: Popup.NoAutoClose

    function show(text, type) {
        message = text
        kind = type || "info"
        open()
        closeTimer.restart()
    }

    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: SettingsManager.animationsEnabled ? 150 : 0 }
        NumberAnimation { property: "y"; from: 8; to: 26; duration: SettingsManager.animationsEnabled ? 170 : 0; easing.type: Easing.OutCubic }
    }

    exit: Transition {
        NumberAnimation { property: "opacity"; from: 1; to: 0; duration: SettingsManager.animationsEnabled ? 130 : 0 }
    }

    background: Rectangle {
        radius: 12
        color: "#F4FFFDF7"
        border.width: 1
        border.color: root.kind === "success" ? "#4E8A62"
                    : root.kind === "warning" ? "#B87935"
                    : root.kind === "danger" ? "#C75A55"
                    : "#6689A6"
    }

    contentItem: Row {
        anchors.fill: parent
        anchors.leftMargin: 17
        anchors.rightMargin: 17
        spacing: 12

        Rectangle {
            width: 28
            height: 28
            radius: 14
            anchors.verticalCenter: parent.verticalCenter
            color: root.kind === "success" ? "#E5F1E7"
                 : root.kind === "warning" ? "#FAEEDC"
                 : root.kind === "danger" ? "#F8E5E2"
                 : "#E4EDF3"

            Text {
                anchors.centerIn: parent
                text: root.kind === "success" ? "✓"
                    : root.kind === "warning" ? "!"
                    : root.kind === "danger" ? "×"
                    : "i"
                color: root.kind === "success" ? "#4E8A62"
                     : root.kind === "warning" ? "#B87935"
                     : root.kind === "danger" ? "#C75A55"
                     : "#6689A6"
                font.pixelSize: 15
                font.weight: Font.Bold
            }
        }

        Text {
            id: messageText
            width: Math.min(330, implicitWidth)
            anchors.verticalCenter: parent.verticalCenter
            text: root.message
            color: "#384238"
            font.pixelSize: 13
            wrapMode: Text.Wrap
        }
    }

    Timer {
        id: closeTimer
        interval: 3200
        onTriggered: root.close()
    }
}
