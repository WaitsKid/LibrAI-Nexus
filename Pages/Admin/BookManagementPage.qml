import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs

Item {
    id: root

    signal feedback(string message, string kind)

    property var pendingBookData: ({})
    property var selectedBooks: ({})
    property int selectedCount: 0
    property string pendingBatchStatus: "available"

    function applyCurrentFilters() {
        clearSelection()
        AdminBookListModel.applyFilters(
            searchField.text,
            categoryCombo.currentValue === undefined ? 0 : categoryCombo.currentValue,
            statusCombo.currentValue || "all",
            sortCombo.currentValue || "latest"
        )
    }

    function refreshAll() {
        clearSelection()
        AdminBookListModel.refresh()
        CategoryListModel.refresh()
    }

    function isSelected(bookId) {
        return selectedBooks[String(bookId)] === true
    }

    function setSelected(bookId, selected) {
        const key = String(bookId)
        const next = Object.assign({}, selectedBooks)
        if (selected)
            next[key] = true
        else
            delete next[key]
        selectedBooks = next
        selectedCount = Object.keys(next).length
    }

    function clearSelection() {
        selectedBooks = ({})
        selectedCount = 0
    }

    function selectAllVisible() {
        const next = ({})
        for (let index = 0; index < AdminBookListModel.count; ++index) {
            const row = AdminBookListModel.get(index)
            if (row.bookId > 0)
                next[String(row.bookId)] = true
        }
        selectedBooks = next
        selectedCount = Object.keys(next).length
    }

    function selectedIds() {
        const values = []
        const keys = Object.keys(selectedBooks)
        for (let index = 0; index < keys.length; ++index)
            values.push(Number(keys[index]))
        return values
    }

    function requestBatchStatus(status) {
        if (selectedCount <= 0) {
            feedback("请先勾选需要批量处理的图书。", "warning")
            return
        }
        pendingBatchStatus = status
        batchStatusConfirm.titleText = status === "available" ? "批量上架" : "批量下架"
        batchStatusConfirm.confirmText = status === "available" ? "确认上架" : "确认下架"
        batchStatusConfirm.messageText = "将当前选中的 " + selectedCount + " 本图书批量"
                + (status === "available" ? "上架" : "下架") + "。是否继续？"
        batchStatusConfirm.open()
    }

    Component.onCompleted: refreshAll()

    Connections {
        target: AdminBookListModel
        function onRefreshFailed(message) { root.feedback(message, "danger") }
    }

    Connections {
        target: AdminCatalogService

        function onOperationFailed(message) { root.feedback(message, "danger") }

        function onBookCreated(bookId, message) {
            bookEditor.close()
            root.feedback(message, "success")
            root.refreshAll()
        }

        function onBookUpdated(bookId, message) {
            bookEditor.close()
            root.feedback(message, "success")
            root.refreshAll()
        }

        function onBookStockUpdated(bookId, totalCount, availableCount, message) {
            stockEditor.close()
            root.feedback(message, "success")
            root.refreshAll()
        }

        function onBookStatusUpdated(bookId, status, message) {
            root.feedback(message, "success")
            root.refreshAll()
        }

        function onBookDeleted(bookId, message) {
            root.feedback(message, "success")
            root.refreshAll()
        }

        function onBooksStatusUpdated(affectedCount, status, message) {
            root.feedback(message, "success")
            root.refreshAll()
        }

        function onBooksImported(createdCount, updatedCount, skippedCount, message) {
            root.feedback(message, "success")
            root.refreshAll()
        }

        function onBooksExported(count, filePath, message) {
            root.feedback(message, "success")
        }

        function onBookImportTemplateExported(filePath, message) {
            root.feedback(message, "success")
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
                Layout.minimumWidth: 0
                title: "馆藏书目"
                value: String(AdminBookListModel.totalTitles)
                subtitle: "当前未删除的图书种类"
                iconSource: "qrc:/Resource/Icons/icon_books.svg"
                accentColor: "#718A63"
            }
            StatCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 0
                title: "已上架"
                value: String(AdminBookListModel.onlineCount)
                subtitle: "读者端可搜索和申请"
                iconSource: "qrc:/Resource/Icons/icon_success.svg"
                accentColor: "#4E8A62"
            }
            StatCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 0
                title: "已下架"
                value: String(AdminBookListModel.offlineCount)
                subtitle: "仅管理员可见"
                iconSource: "qrc:/Resource/Icons/icon_warning.svg"
                accentColor: "#B87935"
            }
            StatCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 0
                title: "馆藏总册数"
                value: String(AdminBookListModel.totalCopies)
                subtitle: "包含已借出册数"
                iconSource: "qrc:/Resource/Icons/icon_statistics.svg"
                accentColor: "#6689A6"
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.minimumHeight: 182
            Layout.preferredHeight: 182
            Layout.maximumHeight: 182
            radius: 18
            color: "#EFFFFDF7"
            border.width: 1
            border.color: "#D8D2C3"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    AppTextField {
                        id: searchField
                        Layout.fillWidth: true
                        iconSource: "qrc:/Resource/Icons/icon_search.svg"
                        placeholderText: "搜索书名、作者、ISBN、出版社或馆藏位置"
                        onAccepted: root.applyCurrentFilters()
                    }
                    AppComboBox {
                        id: categoryCombo
                        Layout.preferredWidth: 160
                        model: AdminBookListModel.categories
                        textRole: "name"
                        valueRole: "id"
                    }
                    AppComboBox {
                        id: statusCombo
                        Layout.preferredWidth: 126
                        model: [
                            { "name": "全部状态", "value": "all" },
                            { "name": "已上架", "value": "available" },
                            { "name": "已下架", "value": "offline" }
                        ]
                        textRole: "name"
                        valueRole: "value"
                    }
                    AppComboBox {
                        id: sortCombo
                        Layout.preferredWidth: 136
                        model: [
                            { "name": "最近修改", "value": "latest" },
                            { "name": "书名排序", "value": "title" },
                            { "name": "库存紧张", "value": "stock" },
                            { "name": "借阅最多", "value": "borrow" }
                        ]
                        textRole: "name"
                        valueRole: "value"
                    }
                    AppButton {
                        text: "查询"
                        iconSource: "qrc:/Resource/Icons/icon_search.svg"
                        backgroundColor: "#718A63"
                        pressedColor: "#526947"
                        textColor: "#FFFFFF"
                        borderColor: "#526947"
                        borderWidth: 1
                        onClicked: root.applyCurrentFilters()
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
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 9

                    Text {
                        text: "当前 " + AdminBookListModel.count + " 本 · 已选 " + root.selectedCount + " 本"
                        color: "#52605A"
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }
                    AppButton {
                        text: "全选当前"
                        iconSource: "qrc:/Resource/Icons/icon_success.svg"
                        enabled: AdminBookListModel.count > 0
                        backgroundColor: "#FFF8F4EA"
                        pressedColor: "#E3ECD9"
                        textColor: "#526947"
                        borderColor: "#A6B89A"
                        borderWidth: 1
                        onClicked: root.selectAllVisible()
                    }
                    AppButton {
                        text: "清空选择"
                        iconSource: "qrc:/Resource/Icons/icon_close.svg"
                        enabled: root.selectedCount > 0
                        backgroundColor: "#FFF8F4EA"
                        pressedColor: "#E3ECD9"
                        textColor: "#526947"
                        borderColor: "#A6B89A"
                        borderWidth: 1
                        onClicked: root.clearSelection()
                    }
                    AppButton {
                        text: "批量上架"
                        iconSource: "qrc:/Resource/Icons/icon_upload.svg"
                        enabled: root.selectedCount > 0 && !AdminCatalogService.busy
                        backgroundColor: "#E5F1E7"
                        pressedColor: "#D5E8D8"
                        textColor: "#4E8A62"
                        borderColor: "#8FB29A"
                        borderWidth: 1
                        onClicked: root.requestBatchStatus("available")
                    }
                    AppButton {
                        text: "批量下架"
                        iconSource: "qrc:/Resource/Icons/icon_download.svg"
                        enabled: root.selectedCount > 0 && !AdminCatalogService.busy
                        backgroundColor: "#FAEEDC"
                        pressedColor: "#EED8B9"
                        textColor: "#9B672E"
                        borderColor: "#D3A66F"
                        borderWidth: 1
                        onClicked: root.requestBatchStatus("offline")
                    }
                    Item { Layout.fillWidth: true }
                    Text {
                        text: "软删除保留历史借阅记录"
                        color: "#8A9386"
                        font.pixelSize: 11
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 9

                    AppButton {
                        text: "CSV 导入"
                        iconSource: "qrc:/Resource/Icons/icon_import.svg"
                        enabled: !AdminCatalogService.busy
                        backgroundColor: "#E8EFF5"
                        pressedColor: "#D8E4EE"
                        textColor: "#4E708E"
                        borderColor: "#8EA8BE"
                        borderWidth: 1
                        onClicked: importDialog.open()
                    }
                    AppButton {
                        text: "导出当前结果"
                        iconSource: "qrc:/Resource/Icons/icon_export.svg"
                        enabled: AdminBookListModel.count > 0 && !AdminCatalogService.busy
                        backgroundColor: "#E8EFF5"
                        pressedColor: "#D8E4EE"
                        textColor: "#4E708E"
                        borderColor: "#8EA8BE"
                        borderWidth: 1
                        onClicked: exportDialog.open()
                    }
                    AppButton {
                        text: "下载导入模板"
                        iconSource: "qrc:/Resource/Icons/icon_download.svg"
                        enabled: !AdminCatalogService.busy
                        backgroundColor: "#FFF8F4EA"
                        pressedColor: "#E3ECD9"
                        textColor: "#526947"
                        borderColor: "#A6B89A"
                        borderWidth: 1
                        onClicked: templateDialog.open()
                    }
                    Item { Layout.fillWidth: true }
                    AppButton {
                        text: "新增图书"
                        iconSource: "qrc:/Resource/Icons/icon_add.svg"
                        backgroundColor: "#718A63"
                        pressedColor: "#526947"
                        textColor: "#FFFFFF"
                        borderColor: "#526947"
                        borderWidth: 1
                        onClicked: bookEditor.openForCreate()
                    }
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0

            ListView {
                id: bookList
                anchors.fill: parent
                clip: true
                model: AdminBookListModel
                spacing: 12
                boundsBehavior: Flickable.StopAtBounds

                delegate: Item {
                    id: delegateItem
                    required property int index
                    required property int bookId
                    required property string isbn
                    required property string title
                    required property string author
                    required property string publisher
                    required property string publishDate
                    required property int categoryId
                    required property string categoryName
                    required property string description
                    required property string coverPath
                    required property string location
                    required property int totalCount
                    required property int availableCount
                    required property int borrowCount
                    required property string bookStatus
                    required property int checkedOutCount

                    width: bookList.width
                    height: 204

                    AdminBookCard {
                        anchors.fill: parent
                        bookId: delegateItem.bookId
                        isbn: delegateItem.isbn
                        title: delegateItem.title
                        author: delegateItem.author
                        publisher: delegateItem.publisher
                        publishDate: delegateItem.publishDate
                        categoryName: delegateItem.categoryName
                        description: delegateItem.description
                        coverPath: delegateItem.coverPath
                        location: delegateItem.location
                        totalCount: delegateItem.totalCount
                        availableCount: delegateItem.availableCount
                        borrowCount: delegateItem.borrowCount
                        checkedOutCount: delegateItem.checkedOutCount
                        bookStatus: delegateItem.bookStatus
                        selected: root.isSelected(delegateItem.bookId)

                        onSelectionToggled: function(selected) { root.setSelected(delegateItem.bookId, selected) }
                        onEditRequested: bookEditor.openForEdit(AdminBookListModel.get(delegateItem.index))
                        onStockRequested: stockEditor.openForBook(AdminBookListModel.get(delegateItem.index))
                        onStatusRequested: {
                            root.pendingBookData = AdminBookListModel.get(delegateItem.index)
                            statusConfirm.titleText = delegateItem.bookStatus === "available" ? "确认下架" : "确认上架"
                            statusConfirm.messageText = delegateItem.bookStatus === "available"
                                    ? "下架《" + delegateItem.title + "》后，读者端将不再显示该图书，但现有借阅和归还流程不受影响。"
                                    : "上架《" + delegateItem.title + "》后，读者端可以重新搜索并申请借阅。"
                            statusConfirm.confirmText = delegateItem.bookStatus === "available" ? "确认下架" : "确认上架"
                            statusConfirm.destructive = false
                            statusConfirm.open()
                        }
                        onDeleteRequested: {
                            root.pendingBookData = AdminBookListModel.get(delegateItem.index)
                            deleteConfirm.messageText = "确定删除《" + delegateItem.title + "》吗？若仍有待审核、借阅中、归还中或续借中的记录，系统会拒绝删除。"
                            deleteConfirm.open()
                        }
                    }
                }

                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
            }

            Column {
                anchors.centerIn: parent
                width: Math.min(420, parent.width - 40)
                spacing: 12
                visible: !AdminBookListModel.busy && AdminBookListModel.count === 0
                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 170
                    height: 130
                    source: searchField.text.length > 0
                            ? "qrc:/Resource/EmptyStates/empty_search.png"
                            : "qrc:/Resource/EmptyStates/empty_books.png"
                    fillMode: Image.PreserveAspectFit
                    opacity: 0.9
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: searchField.text.length > 0 ? "没有匹配的馆藏图书" : "当前还没有馆藏图书"
                    color: "#384238"
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                }
                Text {
                    width: parent.width
                    text: "可以调整筛选条件，或点击“新增图书”录入第一本馆藏。"
                    color: "#8A9386"
                    font.pixelSize: 12
                    wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignHCenter
                }
            }

            Rectangle {
                anchors.fill: parent
                visible: AdminBookListModel.busy || AdminCatalogService.busy
                color: "#B8FFFDF7"
                Column {
                    anchors.centerIn: parent
                    spacing: 10
                    BusyIndicator {
                        anchors.horizontalCenter: parent.horizontalCenter
                        running: parent.parent.visible
                        width: 42
                        height: 42
                    }
                    Text {
                        text: AdminCatalogService.busy ? "正在处理馆藏数据..." : "正在加载管理员馆藏列表..."
                        color: "#52605A"
                        font.pixelSize: 13
                    }
                }
            }
        }
    }

    FileDialog {
        id: importDialog
        title: "选择图书 CSV 文件"
        fileMode: FileDialog.OpenFile
        nameFilters: ["CSV 文件 (*.csv)", "所有文件 (*)"]
        onAccepted: AdminCatalogService.importBooksCsv(selectedFile.toString())
    }

    FileDialog {
        id: exportDialog
        title: "导出当前图书结果"
        fileMode: FileDialog.SaveFile
        nameFilters: ["CSV 文件 (*.csv)"]
        defaultSuffix: "csv"
        onAccepted: AdminCatalogService.exportBooksCsv(selectedFile.toString(), AdminBookListModel.exportRows())
    }

    FileDialog {
        id: templateDialog
        title: "保存图书导入模板"
        fileMode: FileDialog.SaveFile
        nameFilters: ["CSV 文件 (*.csv)"]
        defaultSuffix: "csv"
        onAccepted: AdminCatalogService.exportBookImportTemplate(selectedFile.toString())
    }

    BookEditorPopup {
        id: bookEditor
        onSubmitRequested: function(bookData) {
            if (bookEditor.editMode)
                AdminCatalogService.updateBook(bookEditor.bookId, bookData)
            else
                AdminCatalogService.createBook(bookData)
        }
    }

    StockAdjustPopup {
        id: stockEditor
        onSubmitRequested: function(bookId, totalCount) {
            AdminCatalogService.updateBookStock(bookId, totalCount)
        }
    }

    ConfirmActionPopup {
        id: statusConfirm
        onConfirmed: {
            const nextStatus = root.pendingBookData.bookStatus === "available" ? "offline" : "available"
            AdminCatalogService.setBookStatus(root.pendingBookData.bookId, nextStatus)
        }
    }

    ConfirmActionPopup {
        id: batchStatusConfirm
        destructive: false
        onConfirmed: AdminCatalogService.setBooksStatus(root.selectedIds(), root.pendingBatchStatus)
    }

    ConfirmActionPopup {
        id: deleteConfirm
        titleText: "确认删除图书"
        confirmText: "删除图书"
        destructive: true
        onConfirmed: AdminCatalogService.deleteBook(root.pendingBookData.bookId)
    }
}
