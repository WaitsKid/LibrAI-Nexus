import QtQuick
import QtQuick.Controls

ComboBox {
    id: root

    property color backgroundColor: "#FFFDF7"
    property color pressedColor: "#E3ECD9"
    property color textColor: "#384238"
    property color borderColor: "#D8D2C3"

    implicitWidth: 168
    implicitHeight: 46
    hoverEnabled: false
    leftPadding: 14
    rightPadding: 42

    contentItem: Text {
        leftPadding: 0
        rightPadding: 0
        text: root.displayText
        color: root.textColor
        font.pixelSize: 13
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    indicator: Image {
        width: 16
        height: 16
        anchors.right: parent.right
        anchors.rightMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        source: "qrc:/Resource/Icons/icon_arrow_down.svg"
        fillMode: Image.PreserveAspectFit
        opacity: 0.72
        rotation: root.popup.visible ? 180 : 0
    }

    background: Rectangle {
        radius: 12
        color: root.down ? root.pressedColor : root.backgroundColor
        border.width: 1
        border.color: root.activeFocus ? "#718A63" : root.borderColor
    }

    delegate: ItemDelegate {
        required property var modelData
        required property int index

        width: root.width
        height: 42
        hoverEnabled: false
        highlighted: root.highlightedIndex === index

        contentItem: Text {
            text: root.textRole.length > 0 ? modelData[root.textRole] : modelData
            color: "#384238"
            font.pixelSize: 13
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }

        background: Rectangle {
            color: parent.highlighted || root.currentIndex === parent.index
                   ? "#E3ECD9"
                   : "#FFFDF7"
        }
    }

    popup: Popup {
        y: root.height + 5
        width: root.width
        implicitHeight: Math.min(contentItem.implicitHeight + 8, 260)
        padding: 4

        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: root.popup.visible ? root.delegateModel : null
            currentIndex: root.highlightedIndex
            ScrollIndicator.vertical: ScrollIndicator { }
        }

        background: Rectangle {
            radius: 12
            color: "#FFFDF7"
            border.width: 1
            border.color: "#D8D2C3"
        }
    }
}
