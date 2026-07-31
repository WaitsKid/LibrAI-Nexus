import QtQuick
import QtQuick.Controls

Rectangle {
    id: root

    property string coverSource: ""
    property string title: ""
    property string author: ""
    property string category: ""

    signal clicked()

    width: 176
    height: 270
    radius: 18
    color: "#F4FFFDF7"
    border.width: 1
    border.color: "#D8D2C3"


    Image {
        id: cover
        anchors.top: parent.top
        anchors.topMargin: 12
        anchors.horizontalCenter: parent.horizontalCenter
        width: 112
        height: 154
        source: root.coverSource.length > 0 ? root.coverSource : "qrc:/Resource/Images/default_book_cover.png"
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        mipmap: true

        Rectangle {
            anchors.fill: parent
            color: "transparent"
            border.width: 1
            border.color: "#D8D2C3"
            radius: 8
        }
    }

    Text {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 14
        anchors.rightMargin: 14
        anchors.top: cover.bottom
        anchors.topMargin: 12
        text: root.title
        color: "#384238"
        font.pixelSize: 14
        font.weight: Font.DemiBold
        maximumLineCount: 1
        elide: Text.ElideRight
    }

    Text {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 14
        anchors.rightMargin: 14
        anchors.top: cover.bottom
        anchors.topMargin: 36
        text: root.author
        color: "#667064"
        font.pixelSize: 12
        maximumLineCount: 1
        elide: Text.ElideRight
    }

    Rectangle {
        anchors.left: parent.left
        anchors.leftMargin: 14
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 13
        width: categoryText.implicitWidth + 16
        height: 25
        radius: 12
        color: "#E3ECD9"

        Text {
            id: categoryText
            anchors.centerIn: parent
            text: root.category
            color: "#718A63"
            font.pixelSize: 11
            font.weight: Font.DemiBold
        }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
