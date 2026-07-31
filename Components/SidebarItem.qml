import QtQuick
import QtQuick.Controls

Button {
    id: root

    property string iconSource: ""
    property bool selected: false
    property bool collapsed: false

    implicitHeight: 48
    leftPadding: collapsed ? 0 : 14
    rightPadding: collapsed ? 0 : 14

    contentItem: Row {
        spacing: 12
        anchors.verticalCenter: parent.verticalCenter

        Image {
            width: 21
            height: 21
            source: root.iconSource
            fillMode: Image.PreserveAspectFit
            anchors.verticalCenter: parent.verticalCenter
            opacity: root.selected ? 1.0 : 0.72
            mipmap: true
        }

        Text {
            text: root.text
            color: root.selected ? "#718A63" : "#667064"
            font.pixelSize: 14
            font.weight: root.selected ? Font.DemiBold : Font.Normal
            anchors.verticalCenter: parent.verticalCenter
            visible: !root.collapsed
        }
    }

    hoverEnabled: false

    background: Rectangle {
        radius: 12
        color: root.selected ? "#E3ECD9" : "transparent"

        Rectangle {
            width: 3
            height: 22
            radius: 2
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            color: "#718A63"
            visible: root.selected
        }
    }

}
