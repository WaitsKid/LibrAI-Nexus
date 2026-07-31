import QtQuick
import QtQuick.Controls

CheckBox {
    id: root

    property alias label: labelText.text

    implicitHeight: 28
    spacing: 9

    indicator: Rectangle {
        implicitWidth: 19
        implicitHeight: 19
        x: 0
        y: (root.height - height) / 2
        radius: 5
        color: root.checked ? "#718A63" : "#F4FFFDF7"
        border.width: 1
        border.color: root.checked ? "#718A63" : "#D8D2C3"

        Text {
            anchors.centerIn: parent
            text: "✓"
            color: "white"
            font.pixelSize: 13
            font.weight: Font.Bold
            visible: root.checked
        }
    }

    contentItem: Text {
        id: labelText
        leftPadding: root.indicator.width + root.spacing
        verticalAlignment: Text.AlignVCenter
        color: "#667064"
        font.pixelSize: 13
    }
}
