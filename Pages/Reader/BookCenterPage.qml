import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    signal feedback(string message, string kind)

    function applyCurrentFilters() {
        BookListModel.applyFilters(
            searchField.text,
            categoryCombo.currentValue === undefined ? 0 : categoryCombo.currentValue,
            availabilityCombo.currentValue || "all",
            sortCombo.currentValue || "popular"
        )
    }

    function openDetails(row) {
        const data = BookListModel.get(row)
        if (!data || data.bookId === undefined)
            return
        detailDrawer.bookData = data
        LibraryService.recordView(data.bookId)
        detailDrawer.open()
    }

    Component.onCompleted: BookListModel.refresh()

    Connections {
        target: BookListModel

        function onRefreshFailed(message) {
            root.feedback(message, "danger")
        }
    }

    Connections {
        target: LibraryService

        function onActionSucceeded(message) {
            root.feedback(message, "success")
        }

        function onActionFailed(message) {
            root.feedback(message, "danger")
        }

        function onFavoriteStateChanged(bookId, isFavorite) {
            if ((detailDrawer.bookData.bookId || 0) === bookId) {
                const updatedData = Object.assign({}, detailDrawer.bookData)
                updatedData.isFavorite = isFavorite
                detailDrawer.bookData = updatedData
            }
            BookListModel.refresh()
        }
    }

    Connections {
        target: BookService

        function onBorrowRequestSucceeded(bookId, bookTitle) {
            root.feedback("《" + bookTitle + "》的借阅申请已提交。", "success")
            detailDrawer.close()
            BookListModel.refresh()
        }

        function onBorrowRequestFailed(message) {
            root.feedback(message, "danger")
        }
    }


    Connections {
        target: ShopService

        function onActionSucceeded(message) {
            root.feedback(message, "success")
        }

        function onActionFailed(message) {
            root.feedback(message, "danger")
        }
    }

    Connections {
        target: ReservationService

        function onActionSucceeded(message) {
            root.feedback(message, "success")
            detailDrawer.close()
            BookListModel.refresh()
        }

        function onActionFailed(message) {
            root.feedback(message, "danger")
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 26
        anchors.rightMargin: 26
        anchors.topMargin: 22
        anchors.bottomMargin: 22
        spacing: 16

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 112
            radius: 18
            color: "#EFFFFDF7"
            border.width: 1
            border.color: "#D8D2C3"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    AppTextField {
                        id: searchField
                        Layout.fillWidth: true
                        Layout.preferredHeight: 48
                        iconSource: "qrc:/Resource/Icons/icon_search.svg"
                        placeholderText: "搜索书名、作者、ISBN 或出版社"
                        onAccepted: root.applyCurrentFilters()
                    }

                    AppComboBox {
                        id: categoryCombo
                        Layout.preferredWidth: 166
                        model: BookListModel.categories
                        textRole: "name"
                        valueRole: "id"
                    }

                    AppComboBox {
                        id: availabilityCombo
                        Layout.preferredWidth: 138
                        model: [
                            { "name": "全部库存", "value": "all" },
                            { "name": "当前可借", "value": "available" },
                            { "name": "暂时借完", "value": "unavailable" }
                        ]
                        textRole: "name"
                        valueRole: "value"
                    }

                    AppComboBox {
                        id: sortCombo
                        Layout.preferredWidth: 138
                        model: [
                            { "name": "热门优先", "value": "popular" },
                            { "name": "最新入库", "value": "latest" },
                            { "name": "书名排序", "value": "title" }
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
                        onClicked: BookListModel.refresh()
                    }
                }

                RowLayout {
                    Layout.fillWidth: true

                    Text {
                        text: "共找到 " + BookListModel.count + " 本图书"
                        color: "#52605A"
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }

                    Item { Layout.fillWidth: true }

                    Text {
                        text: "借阅申请将在管理员审核通过后扣减库存"
                        color: "#8A9386"
                        font.pixelSize: 11
                    }
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            GridView {
                id: bookGrid
                anchors.fill: parent
                clip: true
                model: BookListModel
                cellWidth: Math.max(232, width / Math.max(1, Math.floor(width / 232)))
                cellHeight: 362
                boundsBehavior: Flickable.StopAtBounds

                delegate: Item {
                    id: delegateItem

                    required property int index
                    required property int bookId
                    required property string coverPath
                    required property string title
                    required property string author
                    required property string categoryName
                    required property string location
                    required property int totalCount
                    required property int availableCount
                    required property int borrowCount
                    required property real salePrice
                    required property bool saleEnabled
                    required property string activeBorrowStatus
                    required property string activeReservationStatus
                    required property bool canBorrow
                    required property bool canReserve
                    required property bool isFavorite

                    width: bookGrid.cellWidth
                    height: bookGrid.cellHeight

                    BookCard {
                        anchors.fill: parent
                        anchors.leftMargin: 6
                        anchors.rightMargin: 10
                        anchors.topMargin: 2
                        anchors.bottomMargin: 8
                        bookId: delegateItem.bookId
                        coverPath: delegateItem.coverPath
                        title: delegateItem.title
                        author: delegateItem.author
                        categoryName: delegateItem.categoryName
                        location: delegateItem.location
                        totalCount: delegateItem.totalCount
                        availableCount: delegateItem.availableCount
                        borrowCount: delegateItem.borrowCount
                        salePrice: delegateItem.salePrice
                        saleEnabled: delegateItem.saleEnabled
                        activeBorrowStatus: delegateItem.activeBorrowStatus
                        activeReservationStatus: delegateItem.activeReservationStatus
                        canBorrow: delegateItem.canBorrow
                        canReserve: delegateItem.canReserve
                        isFavorite: delegateItem.isFavorite

                        onDetailsRequested: root.openDetails(delegateItem.index)
                        onBorrowRequested: BookService.requestBorrow(delegateItem.bookId)
                        onReservationRequested: ReservationService.requestReservation(delegateItem.bookId)
                        onFavoriteRequested: LibraryService.toggleFavorite(delegateItem.bookId)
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
                visible: !BookListModel.busy && BookListModel.count === 0

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 190
                    height: 150
                    source: searchField.text.length > 0
                            ? "qrc:/Resource/EmptyStates/empty_search.png"
                            : "qrc:/Resource/EmptyStates/empty_books.png"
                    fillMode: Image.PreserveAspectFit
                    opacity: 0.9
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: searchField.text.length > 0 ? "没有找到匹配的图书" : "当前没有可展示的图书"
                    color: "#384238"
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                }

                Text {
                    width: parent.width
                    text: "调整搜索条件后重新查询，或者确认数据库中已经导入图书数据。"
                    color: "#8A9386"
                    font.pixelSize: 12
                    wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignHCenter
                }
            }

            Rectangle {
                anchors.fill: parent
                visible: BookListModel.busy
                color: "#B8FFFDF7"

                Column {
                    anchors.centerIn: parent
                    spacing: 10

                    BusyIndicator {
                        anchors.horizontalCenter: parent.horizontalCenter
                        running: BookListModel.busy
                        width: 42
                        height: 42
                    }

                    Text {
                        text: "正在加载馆藏图书..."
                        color: "#52605A"
                        font.pixelSize: 13
                    }
                }
            }
        }
    }

    BookDetailDrawer {
        id: detailDrawer
        onBorrowRequested: function(bookId) {
            BookService.requestBorrow(bookId)
        }
        onReservationRequested: function(bookId) {
            ReservationService.requestReservation(bookId)
        }
        onFavoriteRequested: function(bookId) {
            LibraryService.toggleFavorite(bookId)
        }
        onCartRequested: function(bookId) {
            ShopService.addToCart(bookId)
        }
    }
}
