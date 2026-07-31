import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Button {
    id: root

    property string iconSource: ""
    property bool loading: false
    property int hPadding: 20
    property int contentSpacing: 7
    property int fontPixelSize: 14

    property color backgroundColor: "#718A63"
    property color pressedColor: "#526947"
    property color textColor: "#FFFFFF"
    property color borderColor: "transparent"
    property int borderWidth: 0
    property int cornerRadius: 12

    enabled: !loading
    hoverEnabled: false
    implicitHeight: 44
    implicitWidth: Math.max(112, contentRow.implicitWidth + hPadding * 2)
    leftPadding: hPadding
    rightPadding: hPadding
    topPadding: 0
    bottomPadding: 0

    contentItem: RowLayout {
        id: contentRow
        spacing: root.contentSpacing
        clip: true

        BusyIndicator {
            Layout.preferredWidth: 18
            Layout.preferredHeight: 18
            running: root.loading
            visible: root.loading
        }

        Image {
            Layout.preferredWidth: 18
            Layout.preferredHeight: 18
            source: root.iconSource
            fillMode: Image.PreserveAspectFit
            visible: !root.loading && root.iconSource.length > 0
            mipmap: true
        }

        Text {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            Layout.alignment: Qt.AlignVCenter
            text: root.text
            color: root.textColor
            font.pixelSize: root.fontPixelSize
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            maximumLineCount: 1
            elide: Text.ElideRight
        }
    }

    background: Rectangle {
        implicitWidth: root.implicitWidth
        implicitHeight: root.implicitHeight
        radius: root.cornerRadius
        color: root.down ? root.pressedColor : root.backgroundColor
        opacity: root.enabled ? 1.0 : 0.55
        border.width: root.borderWidth
        border.color: root.borderColor
    }
}
