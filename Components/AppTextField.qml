import QtQuick
import QtQuick.Controls

Item {
    id: root

    property alias text: field.text
    property alias placeholderText: field.placeholderText
    property alias echoMode: field.echoMode
    property alias inputMethodHints: field.inputMethodHints
    property alias validator: field.validator
    property string iconSource: ""
    property string errorText: ""
    property bool readOnly: false
    property int maximumLength: 32767

    signal accepted()

    function focusInput() {
        field.forceActiveFocus()
    }

    implicitWidth: 360
    implicitHeight: errorText.length > 0 ? 70 : 48

    Rectangle {
        id: frame
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 48
        radius: 12
        color: root.readOnly ? "#EEF3EFE6" : "#F4FFFDF7"
        border.width: field.activeFocus || root.errorText.length > 0 ? 1.5 : 1
        border.color: root.errorText.length > 0
                      ? "#C75A55"
                      : (field.activeFocus ? "#718A63" : "#D8D2C3")


        Image {
            id: leadingIcon
            anchors.left: parent.left
            anchors.leftMargin: 15
            anchors.verticalCenter: parent.verticalCenter
            width: 19
            height: 19
            source: root.iconSource
            fillMode: Image.PreserveAspectFit
            visible: root.iconSource.length > 0
            opacity: 0.72
            mipmap: true
        }

        TextField {
            id: field
            anchors.fill: parent
            leftPadding: leadingIcon.visible ? 46 : 15
            rightPadding: 15
            topPadding: 0
            bottomPadding: 0
            color: "#384238"
            placeholderTextColor: "#8A9386"
            selectionColor: "#2aec5f"
            selectedTextColor: "#384238"
            font.pixelSize: 14
            readOnly: root.readOnly
            maximumLength: root.maximumLength
            background: null
            verticalAlignment: TextInput.AlignVCenter
            onAccepted: root.accepted()
        }
    }

    Text {
        anchors.left: parent.left
        anchors.top: frame.bottom
        anchors.topMargin: 5
        text: root.errorText
        color: "#C75A55"
        font.pixelSize: 12
        visible: root.errorText.length > 0
    }
}
