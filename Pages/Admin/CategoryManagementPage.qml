import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    signal feedback(string message, string kind)

    property var pendingCategoryData: ({})

    function refreshAll() {
        CategoryListModel.refresh()
        AdminBookListModel.refresh()
    }

    Component.onCompleted: refreshAll()

    Connections {
        target: CategoryListModel
        function onRefreshFailed(message) {
            root.feedback(message, "danger")
        }
    }

    Connections {
        target: AdminCatalogService

        function onOperationFailed(message) {
            root.feedback(message, "danger")
        }

        function onCategoryCreated(categoryId, message) {
            categoryEditor.close()
            root.feedback(message, "success")
            root.refreshAll()
        }

        function onCategoryUpdated(categoryId, message) {
            categoryEditor.close()
            root.feedback(message, "success")
            root.refreshAll()
        }

        function onCategoryDeleted(categoryId, message) {
            root.feedback(message, "success")
            root.refreshAll()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 24
        anchors.rightMargin: 24
        anchors.topMargin: 20
        anchors.bottomMargin: 20
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            Layout.minimumHeight: 118
            Layout.preferredHeight: 118
            Layout.maximumHeight: 118
            spacing: 12

            StatCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: "分类总数"
                value: String(CategoryListModel.totalCategories)
                subtitle: "当前图书分类"
                iconSource: "qrc:/Resource/Icons/icon_category_manage.svg"
                accentColor: "#718A63"
            }

            StatCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: "已分类图书"
                value: String(CategoryListModel.totalBooks)
                subtitle: "不含未分类和已删除图书"
                iconSource: "qrc:/Resource/Icons/icon_books.svg"
                accentColor: "#6689A6"
            }

            StatCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: "空分类"
                value: String(CategoryListModel.emptyCategories)
                subtitle: "可以直接删除"
                iconSource: "qrc:/Resource/Icons/icon_success.svg"
                accentColor: "#4E8A62"
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.minimumHeight: 82
            Layout.preferredHeight: 82
            Layout.maximumHeight: 82
            radius: 18
            color: "#EFFFFDF7"
            border.width: 1
            border.color: "#D8D2C3"

            RowLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 10

                AppTextField {
                    id: searchField
                    Layout.fillWidth: true
                    iconSource: "qrc:/Resource/Icons/icon_search.svg"
                    placeholderText: "搜索分类名称或说明"
                    onAccepted: CategoryListModel.applyFilter(text)
                }

                AppButton {
                    text: "查询"
                    iconSource: "qrc:/Resource/Icons/icon_search.svg"
                    backgroundColor: "#718A63"
                    pressedColor: "#526947"
                    textColor: "#FFFFFF"
                    borderColor: "#526947"
                    borderWidth: 1
                    onClicked: CategoryListModel.applyFilter(searchField.text)
                }

                AppButton {
                    text: "刷新"
                    iconSource: "qrc:/Resource/Icons/icon_refresh.svg"
                    backgroundColor: "#FFF8F4EA"
                    pressedColor: "#E3ECD9"
                    textColor: "#526947"
                    borderColor: "#A6B89A"
                    borderWidth: 1
                    onClicked: root.refreshAll()
                }

                AppButton {
                    text: "新增分类"
                    iconSource: "qrc:/Resource/Icons/icon_add.svg"
                    backgroundColor: "#718A63"
                    pressedColor: "#526947"
                    textColor: "#FFFFFF"
                    borderColor: "#526947"
                    borderWidth: 1
                    onClicked: categoryEditor.openForCreate()
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0

            ListView {
                id: categoryList
                anchors.fill: parent
                clip: true
                model: CategoryListModel
                spacing: 10
                boundsBehavior: Flickable.StopAtBounds

                delegate: Item {
                    id: delegateItem

                    required property int index
                    required property int categoryId
                    required property string name
                    required property string description
                    required property int bookCount
                    required property string createdAt

                    width: categoryList.width
                    height: 116

                    CategoryManageCard {
                        anchors.fill: parent
                        categoryId: delegateItem.categoryId
                        name: delegateItem.name
                        description: delegateItem.description
                        bookCount: delegateItem.bookCount
                        createdAt: delegateItem.createdAt

                        onEditRequested: categoryEditor.openForEdit(CategoryListModel.get(delegateItem.index))
                        onDeleteRequested: {
                            root.pendingCategoryData = CategoryListModel.get(delegateItem.index)
                            deleteConfirm.messageText = "确定删除空分类“" + delegateItem.name + "”吗？该操作不能撤销。"
                            deleteConfirm.open()
                        }
                    }
                }

                ScrollBar.vertical: ScrollBar {
                    policy: ScrollBar.AsNeeded
                }
            }

            Column {
                anchors.centerIn: parent
                width: Math.min(420, parent.width - 40)
                spacing: 12
                visible: !CategoryListModel.busy && CategoryListModel.count === 0

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 150
                    height: 120
                    source: searchField.text.length > 0
                            ? "qrc:/Resource/EmptyStates/empty_search.png"
                            : "qrc:/Resource/EmptyStates/empty_books.png"
                    fillMode: Image.PreserveAspectFit
                    opacity: 0.9
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: searchField.text.length > 0 ? "没有匹配的分类" : "当前还没有图书分类"
                    color: "#384238"
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                }

                Text {
                    width: parent.width
                    text: "点击“新增分类”创建分类；包含图书的分类必须先调整图书分类后才能删除。"
                    color: "#8A9386"
                    font.pixelSize: 12
                    wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignHCenter
                }
            }

            Rectangle {
                anchors.fill: parent
                visible: CategoryListModel.busy
                color: "#B8FFFDF7"

                Column {
                    anchors.centerIn: parent
                    spacing: 10
                    BusyIndicator {
                        anchors.horizontalCenter: parent.horizontalCenter
                        running: CategoryListModel.busy
                        width: 42
                        height: 42
                    }
                    Text {
                        text: "正在加载分类数据..."
                        color: "#52605A"
                        font.pixelSize: 13
                    }
                }
            }
        }
    }

    CategoryEditorPopup {
        id: categoryEditor
        onSubmitRequested: function(categoryId, name, description, editMode) {
            if (editMode)
                AdminCatalogService.updateCategory(categoryId, name, description)
            else
                AdminCatalogService.createCategory(name, description)
        }
    }

    ConfirmActionPopup {
        id: deleteConfirm
        titleText: "确认删除分类"
        confirmText: "删除分类"
        destructive: true
        onConfirmed: AdminCatalogService.deleteCategory(root.pendingCategoryData.categoryId)
    }
}
