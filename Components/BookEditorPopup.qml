import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

Popup {
    id: root

    property bool editMode: false
    property int bookId: 0
    property string selectedCoverPath: "qrc:/Resource/Images/default_book_cover.png"
    property var editorCategories: {
        const result = []
        const source = AdminBookListModel.categories
        for (let i = 0; i < source.length; ++i) {
            result.push({
                "id": source[i].id,
                "name": source[i].id === 0 ? "未分类" : source[i].name
            })
        }
        return result
    }

    signal submitRequested(var bookData)

    function setComboValue(combo, value) {
        for (let i = 0; i < combo.count; ++i) {
            if (combo.valueAt(i) === value) {
                combo.currentIndex = i
                return
            }
        }
        combo.currentIndex = 0
    }

    function openForCreate() {
        editMode = false
        bookId = 0
        isbnField.text = ""
        titleField.text = ""
        authorField.text = ""
        publisherField.text = ""
        publishDateField.text = ""
        locationField.text = ""
        totalCountField.text = "1"
        descriptionField.text = ""
        selectedCoverPath = "qrc:/Resource/Images/default_book_cover.png"
        categoryCombo.currentIndex = 0
        statusCombo.currentIndex = 0
        open()
    }

    function openForEdit(bookData) {
        editMode = true
        bookId = bookData.bookId
        isbnField.text = bookData.isbn || ""
        titleField.text = bookData.title || ""
        authorField.text = bookData.author || ""
        publisherField.text = bookData.publisher || ""
        publishDateField.text = bookData.publishDate || ""
        locationField.text = bookData.location || ""
        totalCountField.text = String(bookData.totalCount)
        descriptionField.text = bookData.description || ""
        selectedCoverPath = bookData.coverPath || "qrc:/Resource/Images/default_book_cover.png"
        setComboValue(categoryCombo, bookData.categoryId || 0)
        setComboValue(statusCombo, bookData.bookStatus || "available")
        open()
    }

    function submitForm() {
        submitRequested({
            "isbn": isbnField.text,
            "title": titleField.text,
            "author": authorField.text,
            "publisher": publisherField.text,
            "publishDate": publishDateField.text,
            "categoryId": categoryCombo.currentValue === undefined ? 0 : categoryCombo.currentValue,
            "description": descriptionField.text,
            "coverPath": selectedCoverPath,
            "location": locationField.text,
            "totalCount": totalCountField.text,
            "status": statusCombo.currentValue || "available"
        })
    }

    parent: Overlay.overlay
    width: Math.min(880, parent ? parent.width - 46 : 880)
    height: Math.min(690, parent ? parent.height - 34 : 690)
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    modal: true
    focus: true
    padding: 0
    closePolicy: Popup.CloseOnEscape

    background: Rectangle {
        radius: 20
        color: "#FFFDF7"
        border.width: 1
        border.color: "#D8D2C3"
    }

    contentItem: ColumnLayout {
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 68
            Layout.leftMargin: 24
            Layout.rightMargin: 18

            ColumnLayout {
                spacing: 2
                Text {
                    text: root.editMode ? "编辑图书" : "新增图书"
                    color: "#384238"
                    font.pixelSize: 19
                    font.weight: Font.Bold
                }
                Text {
                    text: root.editMode ? "修改馆藏信息、封面、库存和上下架状态" : "录入新的馆藏图书和初始库存"
                    color: "#8A9386"
                    font.pixelSize: 11
                }
            }

            Item { Layout.fillWidth: true }

            Button {
                id: editorCloseButton
                Layout.preferredWidth: 36
                Layout.preferredHeight: 36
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
                    color: editorCloseButton.down ? "#E3ECD9" : "transparent"
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: "#E5DFD2"
        }

        Flickable {
            id: editorFlickable
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentWidth: width
            contentHeight: formColumn.implicitHeight + 34
            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AsNeeded
            }

            ColumnLayout {
                id: formColumn
                x: 24
                y: 18
                width: editorFlickable.width - 48
                spacing: 16

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 20

                    Rectangle {
                        Layout.preferredWidth: 142
                        Layout.preferredHeight: 190
                        radius: 14
                        color: "#EEF3EFE6"
                        border.width: 1
                        border.color: "#D8D2C3"
                        clip: true

                        Image {
                            anchors.fill: parent
                            anchors.margins: 8
                            source: root.selectedCoverPath
                            fillMode: Image.PreserveAspectFit
                            asynchronous: true
                            cache: false
                            mipmap: true
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Text {
                            text: "图书封面"
                            color: "#52605A"
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                        }

                        Text {
                            Layout.fillWidth: true
                            text: "选择本地 JPG、PNG、WEBP 或 BMP。保存后图片会复制到应用数据目录，数据库只记录本地文件地址。"
                            color: "#8A9386"
                            font.pixelSize: 11
                            wrapMode: Text.Wrap
                        }

                        AppButton {
                            text: "选择本地封面"
                            iconSource: "qrc:/Resource/Icons/icon_upload.svg"
                            backgroundColor: "#FFF8F4EA"
                            pressedColor: "#E3ECD9"
                            textColor: "#526947"
                            borderColor: "#A6B89A"
                            borderWidth: 1
                            onClicked: coverFileDialog.open()
                        }

                        AppButton {
                            text: "恢复默认封面"
                            backgroundColor: "#FFFDF7"
                            pressedColor: "#F0EBDD"
                            textColor: "#667064"
                            borderColor: "#D8D2C3"
                            borderWidth: 1
                            onClicked: root.selectedCoverPath = "qrc:/Resource/Images/default_book_cover.png"
                        }

                        Item { Layout.fillHeight: true }
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 18
                    rowSpacing: 14

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Text { text: "ISBN *"; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                        AppTextField {
                            id: isbnField
                            Layout.fillWidth: true
                            placeholderText: "例如 9787300000001"
                            maximumLength: 32
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Text { text: "书名 *"; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                        AppTextField {
                            id: titleField
                            Layout.fillWidth: true
                            placeholderText: "输入图书名称"
                            maximumLength: 160
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Text { text: "作者 *"; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                        AppTextField {
                            id: authorField
                            Layout.fillWidth: true
                            placeholderText: "输入作者"
                            maximumLength: 120
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Text { text: "出版社"; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                        AppTextField {
                            id: publisherField
                            Layout.fillWidth: true
                            placeholderText: "输入出版社"
                            maximumLength: 120
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Text { text: "出版日期"; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                        AppTextField {
                            id: publishDateField
                            Layout.fillWidth: true
                            placeholderText: "yyyy-MM-dd，可留空"
                            maximumLength: 10
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Text { text: "图书分类"; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                        AppComboBox {
                            id: categoryCombo
                            Layout.fillWidth: true
                            model: root.editorCategories
                            textRole: "name"
                            valueRole: "id"
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Text { text: "馆藏位置"; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                        AppTextField {
                            id: locationField
                            Layout.fillWidth: true
                            placeholderText: "例如 A区-01-01"
                            maximumLength: 80
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Text { text: "总库存 *"; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                        AppTextField {
                            id: totalCountField
                            Layout.fillWidth: true
                            placeholderText: "0 - 9999"
                            validator: IntValidator { bottom: 0; top: 9999 }
                            inputMethodHints: Qt.ImhDigitsOnly
                            maximumLength: 4
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Text { text: "馆藏状态"; color: "#52605A"; font.pixelSize: 12; font.weight: Font.DemiBold }
                        AppComboBox {
                            id: statusCombo
                            Layout.fillWidth: true
                            model: [
                                { "name": "上架", "value": "available" },
                                { "name": "下架", "value": "offline" }
                            ]
                            textRole: "name"
                            valueRole: "value"
                        }
                    }

                    Item { Layout.fillWidth: true }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Text {
                        text: "图书简介"
                        color: "#52605A"
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 122
                        radius: 12
                        color: "#FFFDF7"
                        border.width: descriptionField.activeFocus ? 1.5 : 1
                        border.color: descriptionField.activeFocus ? "#718A63" : "#D8D2C3"

                        TextArea {
                            id: descriptionField
                            anchors.fill: parent
                            anchors.margins: 6
                            placeholderText: "输入内容简介、适读人群或馆藏备注"
                            color: "#384238"
                            placeholderTextColor: "#8A9386"
                            font.pixelSize: 13
                            wrapMode: TextArea.Wrap
                            hoverEnabled: false
                            background: null
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: "#E5DFD2"
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 70
            Layout.leftMargin: 24
            Layout.rightMargin: 24
            spacing: 10

            Text {
                text: "* 为必填项；编辑库存时不会允许低于当前未归还册数"
                color: "#8A9386"
                font.pixelSize: 11
            }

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
                text: root.editMode ? "保存修改" : "新增图书"
                iconSource: root.editMode
                            ? "qrc:/Resource/Icons/icon_edit.svg"
                            : "qrc:/Resource/Icons/icon_add.svg"
                loading: AdminCatalogService.busy
                backgroundColor: "#718A63"
                pressedColor: "#526947"
                textColor: "#FFFFFF"
                borderColor: "#526947"
                borderWidth: 1
                onClicked: root.submitForm()
            }
        }
    }

    FileDialog {
        id: coverFileDialog
        title: "选择图书封面"
        fileMode: FileDialog.OpenFile
        nameFilters: [
            "图片文件 (*.jpg *.jpeg *.png *.webp *.bmp)",
            "所有文件 (*)"
        ]
        onAccepted: root.selectedCoverPath = selectedFile.toString()
    }
}
