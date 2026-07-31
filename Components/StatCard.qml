import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root

    property string title: ""
    property string value: "0"
    property string subtitle: ""
    property string iconSource: ""
    property color accentColor: "#718A63"

    implicitWidth: 230
    implicitHeight: 118
    radius: 18
    color: "#F4FFFDF7"
    border.width: 1
    border.color: "#D8D2C3"
    clip: true

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        anchors.topMargin: 12
        anchors.bottomMargin: 12
        spacing: 4

        RowLayout {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            Layout.preferredHeight: 34
            Layout.minimumHeight: 34
            Layout.maximumHeight: 34
            spacing: 8

            Text {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                text: root.title
                color: "#667064"
                font.pixelSize: 13
                maximumLineCount: 1
                elide: Text.ElideRight
            }

            Rectangle {
                Layout.preferredWidth: 34
                Layout.preferredHeight: 34
                radius: 10
                color: Qt.rgba(root.accentColor.r, root.accentColor.g, root.accentColor.b, 0.14)

                Image {
                    anchors.centerIn: parent
                    width: 19
                    height: 19
                    source: root.iconSource
                    fillMode: Image.PreserveAspectFit
                    mipmap: true
                }
            }
        }

        Text {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            text: root.value
            color: "#384238"
            font.pixelSize: 25
            font.weight: Font.Bold
            maximumLineCount: 1
            elide: Text.ElideRight
        }

        Text {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            text: root.subtitle
            color: "#8A9386"
            font.pixelSize: 11
            maximumLineCount: 1
            elide: Text.ElideRight
        }
    }
}
