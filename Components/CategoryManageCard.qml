import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root

    property int categoryId: 0
    property string name: ""
    property string description: ""
    property int bookCount: 0
    property string createdAt: ""

    signal editRequested()
    signal deleteRequested()

    implicitHeight: 116
    radius: 16
    color: "#F4FFFDF7"
    border.width: 1
    border.color: "#D8D2C3"

    RowLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 16

        Rectangle {
            Layout.preferredWidth: 54
            Layout.preferredHeight: 54
            radius: 14
            color: "#E3ECD9"

            Image {
                anchors.centerIn: parent
                width: 28
                height: 28
                source: "qrc:/Resource/Icons/icon_category.svg"
                fillMode: Image.PreserveAspectFit
                mipmap: true
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 6

            RowLayout {
                Layout.fillWidth: true
                Text {
                    text: root.name
                    color: "#384238"
                    font.pixelSize: 16
                    font.weight: Font.Bold
                }
                StatusBadge {
                    text: root.bookCount + " 本图书"
                    status: root.bookCount > 0 ? "info" : "success"
                }
                Item { Layout.fillWidth: true }
                Text {
                    text: "创建于 " + root.createdAt
                    color: "#8A9386"
                    font.pixelSize: 10
                    visible: root.createdAt.length > 0
                }
            }

            Text {
                Layout.fillWidth: true
                text: root.description.length > 0 ? root.description : "暂无分类说明"
                color: "#667064"
                font.pixelSize: 12
                maximumLineCount: 2
                wrapMode: Text.Wrap
                elide: Text.ElideRight
            }
        }

        AppButton {
            text: "编辑"
            iconSource: "qrc:/Resource/Icons/icon_edit.svg"
            backgroundColor: "#FFF8F4EA"
            pressedColor: "#E3ECD9"
            textColor: "#526947"
            borderColor: "#A6B89A"
            borderWidth: 1
            onClicked: root.editRequested()
        }

        AppButton {
            text: root.bookCount === 0 ? "删除" : "不可删除"
            iconSource: "qrc:/Resource/Icons/icon_delete.svg"
            enabled: root.bookCount === 0
            backgroundColor: "#F8E5E2"
            pressedColor: "#EBCDC8"
            textColor: "#A64743"
            borderColor: "#D7928B"
            borderWidth: 1
            onClicked: root.deleteRequested()
        }
    }
}
