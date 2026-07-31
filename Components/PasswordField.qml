import QtQuick
import QtQuick.Controls

Item {
    id: root

    property alias text: field.text
    property alias placeholderText: field.placeholderText
    property string errorText: ""
    property bool passwordVisible: false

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
        color: "#F4FFFDF7"
        border.width: field.activeFocus || root.errorText.length > 0 ? 1.5 : 1
        border.color: root.errorText.length > 0
                      ? "#C75A55"
                      : (field.activeFocus ? "#718A63" : "#D8D2C3")

        Image {
            anchors.left: parent.left
            anchors.leftMargin: 15
            anchors.verticalCenter: parent.verticalCenter
            width: 19
            height: 19
            source: "qrc:/Resource/Icons/icon_password.svg"
            fillMode: Image.PreserveAspectFit
            opacity: 0.72
            mipmap: true
        }

        TextField {
            id: field
            anchors.fill: parent
            leftPadding: 46
            rightPadding: 48
            topPadding: 0
            bottomPadding: 0
            color: "#384238"
            placeholderTextColor: "#8A9386"
            selectionColor: "#E3ECD9"
            selectedTextColor: "#384238"
            font.pixelSize: 14
            echoMode: root.passwordVisible ? TextInput.Normal : TextInput.Password
            background: null
            verticalAlignment: TextInput.AlignVCenter
            onAccepted: root.accepted()
        }

        Button {
            id: eyeButton
            anchors.right: parent.right
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            width: 36
            height: 36
            flat: true
            padding: 8
            onClicked: root.passwordVisible = !root.passwordVisible

            contentItem: Image {
                source: root.passwordVisible
                        ? "qrc:/Resource/Icons/icon_eye_open.svg"
                        : "qrc:/Resource/Icons/icon_eye_closed.svg"
                fillMode: Image.PreserveAspectFit
                opacity: 0.68
                mipmap: true
            }
            background: Rectangle {
                radius: 8
                color: eyeButton.down ? "#E3ECD9" : "transparent"
            }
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
