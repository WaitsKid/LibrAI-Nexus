import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property int bookId: 0
    property string isbn: ""
    property string title: ""
    property string author: ""
    property string publisher: ""
    property string publishDate: ""
    property string categoryName: "未分类"
    property string description: ""
    property string coverPath: "qrc:/Resource/Images/default_book_cover.png"
    property string location: ""
    property int totalCount: 0
    property int availableCount: 0
    property int borrowCount: 0
    property int checkedOutCount: 0
    property string bookStatus: "available"
    property bool selected: false

    signal editRequested()
    signal stockRequested()
    signal statusRequested()
    signal deleteRequested()
    signal selectionToggled(bool selected)

    implicitHeight: 204
    radius: 18
    color: "#F4FFFDF7"
    border.width: 1
    border.color: "#D8D2C3"

    RowLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 16

        CheckBox {
            id: selectCheck
            Layout.preferredWidth: 28
            Layout.preferredHeight: 36
            Layout.alignment: Qt.AlignTop
            checked: root.selected
            onToggled: root.selectionToggled(checked)
            indicator: Rectangle {
                implicitWidth: 22
                implicitHeight: 22
                x: 3
                y: 7
                radius: 6
                color: selectCheck.checked ? "#718A63" : "#FFFDF7"
                border.width: 1
                border.color: selectCheck.checked ? "#526947" : "#A6B89A"
                Text {
                    anchors.centerIn: parent
                    visible: selectCheck.checked
                    text: "✓"
                    color: "#FFFFFF"
                    font.pixelSize: 14
                    font.weight: Font.Bold
                }
            }
            contentItem: Item { }
        }

        Rectangle {
            Layout.preferredWidth: 104
            Layout.fillHeight: true
            radius: 12
            color: "#EEF3EFE6"
            clip: true

            Image {
                anchors.fill: parent
                anchors.margins: 7
                source: root.coverPath
                fillMode: Image.PreserveAspectFit
                asynchronous: true
                cache: true
                mipmap: true
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Text {
                    Layout.fillWidth: true
                    text: root.title
                    color: "#384238"
                    font.pixelSize: 17
                    font.weight: Font.Bold
                    elide: Text.ElideRight
                }

                StatusBadge {
                    text: root.bookStatus === "available" ? "已上架" : "已下架"
                    status: root.bookStatus === "available" ? "success" : "warning"
                }
            }

            Text {
                Layout.fillWidth: true
                text: root.author + (root.publisher.length > 0 ? " · " + root.publisher : "")
                color: "#667064"
                font.pixelSize: 12
                elide: Text.ElideRight
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 4
                columnSpacing: 20
                rowSpacing: 7

                ColumnLayout {
                    spacing: 1
                    Text { text: "ISBN"; color: "#8A9386"; font.pixelSize: 10 }
                    Text { text: root.isbn; color: "#52605A"; font.pixelSize: 12; elide: Text.ElideRight; Layout.maximumWidth: 150 }
                }
                ColumnLayout {
                    spacing: 1
                    Text { text: "分类"; color: "#8A9386"; font.pixelSize: 10 }
                    Text { text: root.categoryName; color: "#52605A"; font.pixelSize: 12; elide: Text.ElideRight; Layout.maximumWidth: 120 }
                }
                ColumnLayout {
                    spacing: 1
                    Text { text: "馆藏位置"; color: "#8A9386"; font.pixelSize: 10 }
                    Text { text: root.location.length > 0 ? root.location : "未填写"; color: "#52605A"; font.pixelSize: 12; elide: Text.ElideRight; Layout.maximumWidth: 120 }
                }
                ColumnLayout {
                    spacing: 1
                    Text { text: "出版日期"; color: "#8A9386"; font.pixelSize: 10 }
                    Text { text: root.publishDate.length > 0 ? root.publishDate : "未填写"; color: "#52605A"; font.pixelSize: 12 }
                }

                ColumnLayout {
                    spacing: 1
                    Text { text: "可借 / 总库存"; color: "#8A9386"; font.pixelSize: 10 }
                    Text {
                        text: root.availableCount + " / " + root.totalCount
                        color: root.availableCount > 0 ? "#4E8A62" : "#C75A55"
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                    }
                }
                ColumnLayout {
                    spacing: 1
                    Text { text: "未归还"; color: "#8A9386"; font.pixelSize: 10 }
                    Text { text: root.checkedOutCount + " 册"; color: root.checkedOutCount > 0 ? "#B87935" : "#52605A"; font.pixelSize: 12 }
                }
                ColumnLayout {
                    spacing: 1
                    Text { text: "累计借阅"; color: "#8A9386"; font.pixelSize: 10 }
                    Text { text: root.borrowCount + " 次"; color: "#52605A"; font.pixelSize: 12 }
                }
                Item { Layout.fillWidth: true }
            }

            Text {
                Layout.fillWidth: true
                text: root.description.length > 0 ? root.description : "暂无图书简介"
                color: "#8A9386"
                font.pixelSize: 11
                maximumLineCount: 2
                elide: Text.ElideRight
                wrapMode: Text.Wrap
            }

            Item { Layout.fillHeight: true }
        }

        GridLayout {
            Layout.preferredWidth: 232
            Layout.alignment: Qt.AlignVCenter
            columns: 2
            columnSpacing: 8
            rowSpacing: 9

            AppButton {
                Layout.fillWidth: true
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
                Layout.fillWidth: true
                text: "库存"
                iconSource: "qrc:/Resource/Icons/icon_import.svg"
                backgroundColor: "#FFF8F4EA"
                pressedColor: "#E3ECD9"
                textColor: "#526947"
                borderColor: "#A6B89A"
                borderWidth: 1
                onClicked: root.stockRequested()
            }

            AppButton {
                Layout.fillWidth: true
                text: root.bookStatus === "available" ? "下架" : "上架"
                iconSource: root.bookStatus === "available"
                            ? "qrc:/Resource/Icons/icon_download.svg"
                            : "qrc:/Resource/Icons/icon_upload.svg"
                backgroundColor: root.bookStatus === "available" ? "#FAEEDC" : "#E5F1E7"
                pressedColor: root.bookStatus === "available" ? "#EED8B9" : "#D5E8D8"
                textColor: root.bookStatus === "available" ? "#9B672E" : "#4E8A62"
                borderColor: root.bookStatus === "available" ? "#D3A66F" : "#8FB29A"
                borderWidth: 1
                onClicked: root.statusRequested()
            }

            AppButton {
                Layout.fillWidth: true
                text: "删除"
                iconSource: "qrc:/Resource/Icons/icon_delete.svg"
                backgroundColor: "#F8E5E2"
                pressedColor: "#EBCDC8"
                textColor: "#A64743"
                borderColor: "#D7928B"
                borderWidth: 1
                onClicked: root.deleteRequested()
            }
        }
    }
}
