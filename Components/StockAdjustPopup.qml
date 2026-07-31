import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: root

    property int bookId: 0
    property string bookTitle: ""
    property int currentTotal: 0
    property int checkedOutCount: 0

    signal submitRequested(int bookId, int totalCount)

    function openForBook(bookData) {
        bookId = bookData.bookId
        bookTitle = bookData.title
        currentTotal = bookData.totalCount
        checkedOutCount = bookData.checkedOutCount
        totalField.text = String(bookData.totalCount)
        open()
    }

    parent: Overlay.overlay
    width: Math.min(500, parent ? parent.width - 40 : 500)
    height: 330
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    modal: true
    focus: true
    padding: 0
    closePolicy: Popup.CloseOnEscape

    background: Rectangle {
        radius: 18
        color: "#FFFDF7"
        border.width: 1
        border.color: "#D8D2C3"
    }

    contentItem: ColumnLayout {
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 66
            Layout.leftMargin: 22
            Layout.rightMargin: 18

            Text {
                text: "调整库存"
                color: "#384238"
                font.pixelSize: 18
                font.weight: Font.Bold
            }
            Item { Layout.fillWidth: true }
            Button {
                id: stockCloseButton
                Layout.preferredWidth: 34
                Layout.preferredHeight: 34
                flat: true
                hoverEnabled: false
                onClicked: root.close()
                contentItem: Image {
                    source: "qrc:/Resource/Icons/icon_close.svg"
                    fillMode: Image.PreserveAspectFit
                    opacity: 0.72
                }
                background: Rectangle {
                    radius: 9
                    color: stockCloseButton.down ? "#E3ECD9" : "transparent"
                }
            }
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: "#E5DFD2" }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: 22
            Layout.rightMargin: 22
            Layout.topMargin: 18
            Layout.bottomMargin: 18
            spacing: 14

            Text {
                Layout.fillWidth: true
                text: "《" + root.bookTitle + "》"
                color: "#384238"
                font.pixelSize: 15
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                StatusBadge { text: "当前总库存 " + root.currentTotal; status: "info" }
                StatusBadge { text: "未归还 " + root.checkedOutCount; status: root.checkedOutCount > 0 ? "warning" : "success" }
                Item { Layout.fillWidth: true }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6
                Text {
                    text: "新的总库存"
                    color: "#52605A"
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                }
                AppTextField {
                    id: totalField
                    Layout.fillWidth: true
                    placeholderText: "不能低于未归还册数"
                    validator: IntValidator { bottom: root.checkedOutCount; top: 9999 }
                    inputMethodHints: Qt.ImhDigitsOnly
                    maximumLength: 4
                }
            }

            Item { Layout.fillHeight: true }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                Item { Layout.fillWidth: true }
                AppButton {
                    text: "取消"
                    backgroundColor: "#FFF8F4EA"
                    pressedColor: "#E3ECD9"
                    textColor: "#526947"
                    borderColor: "#A6B89A"
                    borderWidth: 1
                    onClicked: root.close()
                }
                AppButton {
                    text: "保存库存"
                    loading: AdminCatalogService.busy
                    backgroundColor: "#718A63"
                    pressedColor: "#526947"
                    textColor: "#FFFFFF"
                    borderColor: "#526947"
                    borderWidth: 1
                    onClicked: root.submitRequested(root.bookId, Number(totalField.text))
                }
            }
        }
    }
}
