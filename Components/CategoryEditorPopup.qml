import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: root

    property bool editMode: false
    property int categoryId: 0

    signal submitRequested(int categoryId, string name, string description, bool editMode)

    function openForCreate() {
        editMode = false
        categoryId = 0
        nameField.text = ""
        descriptionField.text = ""
        open()
    }

    function openForEdit(categoryData) {
        editMode = true
        categoryId = categoryData.categoryId
        nameField.text = categoryData.name || ""
        descriptionField.text = categoryData.description || ""
        open()
    }

    parent: Overlay.overlay
    width: Math.min(560, parent ? parent.width - 40 : 560)
    height: 420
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
                text: root.editMode ? "编辑分类" : "新增分类"
                color: "#384238"
                font.pixelSize: 18
                font.weight: Font.Bold
            }
            Item { Layout.fillWidth: true }
            Button {
                id: categoryCloseButton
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
                    color: categoryCloseButton.down ? "#E3ECD9" : "transparent"
                }
            }
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: "#E5DFD2" }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: 22
            Layout.rightMargin: 22
            Layout.topMargin: 20
            Layout.bottomMargin: 18
            spacing: 14

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6
                Text { text: "分类名称 *"; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                AppTextField {
                    id: nameField
                    Layout.fillWidth: true
                    placeholderText: "例如：嵌入式开发"
                    maximumLength: 50
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6
                Text { text: "分类说明"; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 120
                    radius: 12
                    color: "#FFFDF7"
                    border.width: descriptionField.activeFocus ? 1.5 : 1
                    border.color: descriptionField.activeFocus ? "#718A63" : "#D8D2C3"
                    TextArea {
                        id: descriptionField
                        anchors.fill: parent
                        anchors.margins: 6
                        placeholderText: "填写该分类收录范围，最多 255 个字符"
                        color: "#384238"
                        placeholderTextColor: "#8A9386"
                        font.pixelSize: 13
                        wrapMode: TextArea.Wrap
                        hoverEnabled: false
                        background: null
                    }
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
                    text: root.editMode ? "保存修改" : "新增分类"
                    loading: AdminCatalogService.busy
                    backgroundColor: "#718A63"
                    pressedColor: "#526947"
                    textColor: "#FFFFFF"
                    borderColor: "#526947"
                    borderWidth: 1
                    onClicked: root.submitRequested(root.categoryId,
                                                    nameField.text,
                                                    descriptionField.text,
                                                    root.editMode)
                }
            }
        }
    }
}
