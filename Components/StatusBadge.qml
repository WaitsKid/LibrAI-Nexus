import QtQuick

Rectangle {
    id: root

    property string text: ""
    property string status: "info"
    property bool showDot: true

    implicitWidth: label.implicitWidth + (showDot ? 30 : 20)
    implicitHeight: 28
    radius: 14

    color: status === "success" ? "#E5F1E7"
         : status === "warning" ? "#FAEEDC"
         : status === "danger" ? "#F8E5E2"
         : "#E4EDF3"

    Row {
        anchors.centerIn: parent
        spacing: 7

        Rectangle {
            width: 7
            height: 7
            radius: 4
            visible: root.showDot
            anchors.verticalCenter: parent.verticalCenter
            color: root.status === "success" ? "#4E8A62"
                 : root.status === "warning" ? "#B87935"
                 : root.status === "danger" ? "#C75A55"
                 : "#6689A6"
        }

        Text {
            id: label
            text: root.text
            color: root.status === "success" ? "#4E8A62"
                 : root.status === "warning" ? "#B87935"
                 : root.status === "danger" ? "#C75A55"
                 : "#6689A6"
            font.pixelSize: 12
            font.weight: Font.DemiBold
        }
    }
}
