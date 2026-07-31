import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    signal feedback(string message, string kind)

    property int currentTab: 0
    readonly property var currentModel: currentTab === 0
                                        ? LibraryService.favoriteBooks
                                        : LibraryService.recentBooks

    function openDetails(bookData) {
        if (!bookData || (bookData.bookId || 0) <= 0)
            return
        detailDrawer.bookData = bookData
        LibraryService.recordView(bookData.bookId)
        detailDrawer.open()
    }

    function updateSelectedFavorite(bookId, isFavorite) {
        if ((detailDrawer.bookData.bookId || 0) !== bookId)
            return
        const updatedData = Object.assign({}, detailDrawer.bookData)
        updatedData.isFavorite = isFavorite
        detailDrawer.bookData = updatedData
    }

    Component.onCompleted: LibraryService.refresh()

    Connections {
        target: LibraryService

        function onActionSucceeded(message) {
            root.feedback(message, "success")
        }

        function onActionFailed(message) {
            root.feedback(message, "danger")
        }

        function onFavoriteStateChanged(bookId, isFavorite) {
            root.updateSelectedFavorite(bookId, isFavorite)
        }
    }

    Connections {
        target: BookService

        function onBorrowRequestSucceeded(bookId, bookTitle) {
            root.feedback("《" + bookTitle + "》的借阅申请已提交。", "success")
            detailDrawer.close()
            LibraryService.refresh()
        }

        function onBorrowRequestFailed(message) {
            root.feedback(message, "danger")
        }
    }

    Connections {
        target: ReservationService

        function onActionSucceeded(message) {
            root.feedback(message, "success")
            detailDrawer.close()
            LibraryService.refresh()
        }

        function onActionFailed(message) {
            root.feedback(message, "danger")
        }
    }

    Item {
        id: pageLayout
        anchors.fill: parent
        anchors.leftMargin: 26
        anchors.rightMargin: 26
        anchors.topMargin: 22
        anchors.bottomMargin: 22

        RowLayout {
            id: overviewRow
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: 104
            spacing: 12

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 18
                color: "#EFFFFDF7"
                border.width: 1
                border.color: "#D8D2C3"

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 14

                    Rectangle {
                        Layout.preferredWidth: 58
                        Layout.preferredHeight: 58
                        radius: 17
                        color: "#F2E4D8"

                        Image {
                            anchors.centerIn: parent
                            width: 30
                            height: 30
                            source: "qrc:/Resource/Icons/icon_favorited.svg"
                            fillMode: Image.PreserveAspectFit
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4

                        Text {
                            text: "我的书架"
                            color: "#384238"
                            font.pixelSize: 20
                            font.weight: Font.Bold
                        }

                        Text {
                            Layout.fillWidth: true
                            text: "收藏感兴趣的图书，并保留最近查看记录"
                            color: "#788276"
                            font.pixelSize: 13
                            elide: Text.ElideRight
                        }
                    }
                }
            }

            Rectangle {
                Layout.preferredWidth: 190
                Layout.fillHeight: true
                radius: 18
                color: "#E5F1E7"
                border.width: 1
                border.color: "#B7CEB9"

                Column {
                    anchors.centerIn: parent
                    spacing: 2

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: LibraryService.favoriteCount
                        color: "#4E8A62"
                        font.pixelSize: 30
                        font.weight: Font.Bold
                    }

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "收藏图书"
                        color: "#526052"
                        font.pixelSize: 12
                    }
                }
            }

            Rectangle {
                Layout.preferredWidth: 190
                Layout.fillHeight: true
                radius: 18
                color: "#E8EEF3"
                border.width: 1
                border.color: "#B9C9D5"

                Column {
                    anchors.centerIn: parent
                    spacing: 2

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: LibraryService.recentCount
                        color: "#5E7F99"
                        font.pixelSize: 30
                        font.weight: Font.Bold
                    }

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "最近浏览"
                        color: "#526052"
                        font.pixelSize: 12
                    }
                }
            }
        }

        Rectangle {
            id: tabBar
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: overviewRow.bottom
            anchors.topMargin: 14
            height: 62
            radius: 16
            color: "#EFFFFDF7"
            border.width: 1
            border.color: "#D8D2C3"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                spacing: 8

                AppButton {
                    Layout.preferredWidth: 134
                    text: "我的收藏"
                    iconSource: "qrc:/Resource/Icons/icon_favorited.svg"
                    backgroundColor: root.currentTab === 0 ? "#718A63" : "#FFF8F4EA"
                    pressedColor: "#526947"
                    textColor: root.currentTab === 0 ? "#FFFFFF" : "#526947"
                    borderColor: root.currentTab === 0 ? "#526947" : "#A6B89A"
                    borderWidth: 1
                    onClicked: root.currentTab = 0
                }

                AppButton {
                    Layout.preferredWidth: 134
                    text: "最近浏览"
                    iconSource: "qrc:/Resource/Icons/icon_eye_open.svg"
                    backgroundColor: root.currentTab === 1 ? "#6689A6" : "#FFF8F4EA"
                    pressedColor: "#4E708E"
                    textColor: root.currentTab === 1 ? "#FFFFFF" : "#526947"
                    borderColor: root.currentTab === 1 ? "#4E708E" : "#A6B89A"
                    borderWidth: 1
                    onClicked: root.currentTab = 1
                }

                Item { Layout.fillWidth: true }

                Text {
                    text: root.currentTab === 0
                          ? "共收藏 " + LibraryService.favoriteCount + " 本图书"
                          : "保留最近 30 本查看记录"
                    color: "#788276"
                    font.pixelSize: 12
                }

                AppButton {
                    visible: root.currentTab === 1 && LibraryService.recentCount > 0
                    text: "清空记录"
                    iconSource: "qrc:/Resource/Icons/icon_delete.svg"
                    enabled: !LibraryService.busy
                    backgroundColor: "#FFF3F0"
                    pressedColor: "#F0D6D1"
                    textColor: "#A64743"
                    borderColor: "#D6AAA3"
                    borderWidth: 1
                    onClicked: clearRecentConfirm.open()
                }

                AppButton {
                    text: "刷新"
                    iconSource: "qrc:/Resource/Icons/icon_refresh.svg"
                    loading: LibraryService.busy
                    backgroundColor: "#FFF8F4EA"
                    pressedColor: "#E3ECD9"
                    textColor: "#526947"
                    borderColor: "#A6B89A"
                    borderWidth: 1
                    onClicked: LibraryService.refresh()
                }
            }
        }

        Item {
            id: shelfArea
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: tabBar.bottom
            anchors.bottom: parent.bottom
            anchors.topMargin: 14
            clip: true

            GridView {
                id: shelfGrid
                anchors.fill: parent
                clip: true
                model: root.currentModel
                cellWidth: Math.max(232, width / Math.max(1, Math.floor(width / 232)))
                cellHeight: root.currentTab === 0 ? 362 : 400
                boundsBehavior: Flickable.StopAtBounds
                visible: root.currentModel.length > 0

                delegate: Item {
                    id: shelfDelegate

                    required property var modelData

                    width: shelfGrid.cellWidth
                    height: shelfGrid.cellHeight

                    BookCard {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.leftMargin: 6
                        anchors.rightMargin: 10
                        anchors.topMargin: 2
                        height: 352
                        bookId: shelfDelegate.modelData.bookId || 0
                        coverPath: shelfDelegate.modelData.coverPath || ""
                        title: shelfDelegate.modelData.title || ""
                        author: shelfDelegate.modelData.author || ""
                        categoryName: shelfDelegate.modelData.categoryName || ""
                        location: shelfDelegate.modelData.location || ""
                        totalCount: shelfDelegate.modelData.totalCount || 0
                        availableCount: shelfDelegate.modelData.availableCount || 0
                        borrowCount: shelfDelegate.modelData.borrowCount || 0
                        activeBorrowStatus: shelfDelegate.modelData.activeBorrowStatus || ""
                        activeReservationStatus: shelfDelegate.modelData.activeReservationStatus || ""
                        canBorrow: shelfDelegate.modelData.canBorrow === true
                        canReserve: shelfDelegate.modelData.canReserve === true
                        isFavorite: shelfDelegate.modelData.isFavorite === true

                        onDetailsRequested: root.openDetails(shelfDelegate.modelData)
                        onBorrowRequested: BookService.requestBorrow(shelfDelegate.modelData.bookId || 0)
                        onReservationRequested: ReservationService.requestReservation(shelfDelegate.modelData.bookId || 0)
                        onFavoriteRequested: LibraryService.toggleFavorite(shelfDelegate.modelData.bookId || 0)
                    }

                    Rectangle {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        anchors.leftMargin: 6
                        anchors.rightMargin: 10
                        height: 34
                        radius: 10
                        visible: root.currentTab === 1
                        color: "#E8EEF3"
                        border.width: 1
                        border.color: "#C5D1DA"

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 6
                            spacing: 6

                            Text {
                                Layout.fillWidth: true
                                text: "最近查看 " + (shelfDelegate.modelData.listTime || "")
                                      + " · 累计 " + (shelfDelegate.modelData.viewCount || 1) + " 次"
                                color: "#5E7180"
                                font.pixelSize: 10
                                elide: Text.ElideRight
                            }

                            Button {
                                id: removeRecentButton
                                Layout.preferredWidth: 28
                                Layout.preferredHeight: 26
                                flat: true
                                enabled: !LibraryService.busy
                                onClicked: LibraryService.removeRecent(shelfDelegate.modelData.bookId || 0)

                                contentItem: Image {
                                    source: "qrc:/Resource/Icons/icon_close.svg"
                                    fillMode: Image.PreserveAspectFit
                                    opacity: 0.68
                                }

                                background: Rectangle {
                                    radius: 8
                                    color: removeRecentButton.down ? "#D7E1E8" : "transparent"
                                }

                                ToolTip.visible: hovered
                                ToolTip.text: "移除记录"
                            }
                        }
                    }
                }

                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
            }

            Column {
                anchors.centerIn: parent
                width: Math.min(420, parent.width - 40)
                spacing: 12
                visible: !LibraryService.busy && root.currentModel.length === 0

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 190
                    height: 145
                    source: "qrc:/Resource/EmptyStates/empty_books.png"
                    fillMode: Image.PreserveAspectFit
                    opacity: 0.9
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: root.currentTab === 0 ? "书架里还没有收藏" : "还没有最近浏览记录"
                    color: "#384238"
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                }

                Text {
                    width: parent.width
                    text: root.currentTab === 0
                          ? "在图书中心点击收藏按钮，感兴趣的图书会出现在这里。"
                          : "打开图书详情后，系统会自动记录最近浏览。"
                    color: "#8A9386"
                    font.pixelSize: 12
                    wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignHCenter
                }
            }

            Rectangle {
                anchors.fill: parent
                visible: LibraryService.busy
                color: "#B8FFFDF7"

                BusyIndicator {
                    anchors.centerIn: parent
                    running: LibraryService.busy
                    width: 42
                    height: 42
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
    }

    ConfirmActionPopup {
        id: clearRecentConfirm
        titleText: "清空最近浏览"
        messageText: "确认清空全部最近浏览记录吗？收藏内容不会受到影响。"
        confirmText: "确认清空"
        destructive: true
        onConfirmed: LibraryService.clearRecent()
    }
}
