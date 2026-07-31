import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Drawer {
    id: root

    property var bookData: ({})

    signal borrowRequested(int bookId)
    signal reservationRequested(int bookId)
    signal favoriteRequested(int bookId)
    signal cartRequested(int bookId)

    readonly property string activeStatus: bookData.activeBorrowStatus || ""
    readonly property string activeReservationStatus: bookData.activeReservationStatus || ""
    readonly property bool canBorrow: bookData.canBorrow === true
    readonly property bool canReserve: bookData.canReserve === true
    readonly property bool isFavorite: bookData.isFavorite === true
    readonly property bool saleEnabled: bookData.saleEnabled === true
    readonly property real salePrice: Number(bookData.salePrice || 0)

    function statusText() {
        if (activeStatus === "pending")
            return "该图书的借阅申请正在等待审核"
        if (activeStatus === "borrowed")
            return "你当前正在借阅这本图书"
        if (activeStatus === "return_pending")
            return "该图书正在等待归还审核"
        if (activeStatus === "renew_pending")
            return "该图书正在等待续借审核"
        if (activeReservationStatus === "waiting")
            return "你已加入预约队列，请等待馆藏归还"
        if (activeReservationStatus === "notified")
            return "预约图书已经到馆，请前往预约中心转为借阅申请"
        if (root.canReserve)
            return "当前没有可借库存，可以加入预约队列"
        if ((bookData.availableCount || 0) <= 0)
            return "当前没有可借库存"
        return "库存充足，可以提交借阅申请"
    }

    edge: Qt.RightEdge
    modal: true
    dim: true
    width: Math.min(500, parent ? parent.width * 0.44 : 500)
    height: parent ? parent.height : 720
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    background: Rectangle {
        color: "#FFFDF7"
        border.width: 1
        border.color: "#D8D2C3"
    }

    contentItem: ColumnLayout {
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 72
            color: "#F5F0E4"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 22
                anchors.rightMargin: 18
                spacing: 12

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Text {
                        text: "图书详情"
                        color: "#384238"
                        font.pixelSize: 19
                        font.weight: Font.Bold
                    }

                    Text {
                        text: bookData.isbn ? "ISBN " + bookData.isbn : "查看完整馆藏信息"
                        color: "#8A9386"
                        font.pixelSize: 11
                    }
                }

                Button {
                    id: closeButton
                    Layout.preferredWidth: 38
                    Layout.preferredHeight: 38
                    flat: true
                    hoverEnabled: false
                    onClicked: root.close()

                    contentItem: Image {
                        source: "qrc:/Resource/Icons/icon_close.svg"
                        fillMode: Image.PreserveAspectFit
                        opacity: 0.74
                    }

                    background: Rectangle {
                        radius: 10
                        color: closeButton.down ? "#E3ECD9" : "transparent"
                    }
                }
            }
        }

        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

            ColumnLayout {
                width: root.width
                spacing: 18

                Item { Layout.preferredHeight: 4 }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 24
                    Layout.rightMargin: 24
                    spacing: 20

                    Image {
                        Layout.preferredWidth: 136
                        Layout.preferredHeight: 194
                        source: bookData.coverPath || "qrc:/Resource/Images/default_book_cover.png"
                        fillMode: Image.PreserveAspectCrop
                        asynchronous: true
                        mipmap: true

                        Rectangle {
                            anchors.fill: parent
                            radius: 9
                            color: "transparent"
                            border.width: 1
                            border.color: "#D8D2C3"
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignTop
                        spacing: 9

                        Text {
                            Layout.fillWidth: true
                            text: bookData.title || "未命名图书"
                            color: "#384238"
                            font.pixelSize: 20
                            font.weight: Font.Bold
                            wrapMode: Text.Wrap
                        }

                        Text {
                            Layout.fillWidth: true
                            text: "作者：" + (bookData.author || "未知")
                            color: "#667064"
                            font.pixelSize: 13
                            wrapMode: Text.Wrap
                        }

                        StatusBadge {
                            text: (bookData.availableCount || 0) > 0
                                  ? "可借 " + bookData.availableCount + " / " + bookData.totalCount
                                  : "当前已借完"
                            status: (bookData.availableCount || 0) > 0 ? "success" : "warning"
                        }

                        Text {
                            Layout.fillWidth: true
                            text: "分类：" + (bookData.categoryName || "未分类")
                            color: "#667064"
                            font.pixelSize: 12
                        }

                        Text {
                            Layout.fillWidth: true
                            text: "位置：" + (bookData.location || "暂未设置")
                            color: "#667064"
                            font.pixelSize: 12
                        }

                        Text {
                            Layout.fillWidth: true
                            text: "累计借阅：" + (bookData.borrowCount || 0) + " 次"
                            color: "#667064"
                            font.pixelSize: 12
                        }

                        Text {
                            Layout.fillWidth: true
                            visible: root.saleEnabled
                            text: "购买价：¥" + root.salePrice.toFixed(2)
                            color: "#A66038"
                            font.pixelSize: 14
                            font.weight: Font.Bold
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.leftMargin: 24
                    Layout.rightMargin: 24
                    implicitHeight: publicationColumn.implicitHeight + 28
                    radius: 14
                    color: "#F5F0E4"
                    border.width: 1
                    border.color: "#E5DFD2"

                    ColumnLayout {
                        id: publicationColumn
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: 14
                        spacing: 7

                        Text {
                            Layout.fillWidth: true
                            text: "出版社：" + (bookData.publisher || "暂未填写")
                            color: "#52605A"
                            font.pixelSize: 12
                            wrapMode: Text.Wrap
                        }

                        Text {
                            Layout.fillWidth: true
                            text: "出版日期：" + (bookData.publishDate || "暂未填写")
                            color: "#52605A"
                            font.pixelSize: 12
                        }

                        Text {
                            Layout.fillWidth: true
                            text: "ISBN：" + (bookData.isbn || "暂未填写")
                            color: "#52605A"
                            font.pixelSize: 12
                            wrapMode: Text.WrapAnywhere
                        }
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 24
                    Layout.rightMargin: 24
                    spacing: 8

                    Text {
                        text: "内容简介"
                        color: "#384238"
                        font.pixelSize: 16
                        font.weight: Font.Bold
                    }

                    Text {
                        Layout.fillWidth: true
                        text: bookData.description || "暂无图书简介。"
                        color: "#667064"
                        font.pixelSize: 13
                        lineHeight: 1.45
                        wrapMode: Text.Wrap
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.leftMargin: 24
                    Layout.rightMargin: 24
                    implicitHeight: borrowStateText.implicitHeight + 26
                    radius: 13
                    color: (root.canBorrow || root.canReserve) ? "#E5F1E7" : "#FAEEDC"

                    Text {
                        id: borrowStateText
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.leftMargin: 14
                        anchors.rightMargin: 14
                        text: root.statusText()
                        color: (root.canBorrow || root.canReserve) ? "#4E8A62" : "#9A6B32"
                        font.pixelSize: 12
                        wrapMode: Text.Wrap
                    }
                }

                Item { Layout.preferredHeight: 12 }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 82
            color: "#FFFDF7"
            border.width: 1
            border.color: "#E5DFD2"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 22
                anchors.rightMargin: 22
                spacing: 10

                AppButton {
                    Layout.preferredWidth: 72
                    text: "关闭"
                    backgroundColor: "#FFF8F4EA"
                    pressedColor: "#E3ECD9"
                    textColor: "#526947"
                    borderColor: "#A6B89A"
                    borderWidth: 1
                    onClicked: root.close()
                }

                AppButton {
                    Layout.preferredWidth: 104
                    text: root.isFavorite ? "已收藏" : "加入收藏"
                    iconSource: root.isFavorite
                                ? "qrc:/Resource/Icons/icon_favorited.svg"
                                : "qrc:/Resource/Icons/icon_favorite.svg"
                    enabled: !LibraryService.busy
                    backgroundColor: root.isFavorite ? "#F5E3D4" : "#FFF8F4EA"
                    pressedColor: "#EED5C1"
                    textColor: root.isFavorite ? "#A66038" : "#526947"
                    borderColor: root.isFavorite ? "#D59A72" : "#A6B89A"
                    borderWidth: 1
                    onClicked: root.favoriteRequested(bookData.bookId || 0)
                }

                AppButton {
                    Layout.preferredWidth: 140
                    text: root.saleEnabled ? "加入购物车" : "暂不能购买"
                    hPadding: 8
                    fontPixelSize: 13
                    iconSource: "qrc:/Resource/Icons/icon_cart.svg"
                    enabled: root.saleEnabled && !ShopService.busy
                    loading: ShopService.busy
                    backgroundColor: "#FFF3E8"
                    pressedColor: "#F0D8C1"
                    textColor: "#A66038"
                    borderColor: "#D59A72"
                    borderWidth: 1
                    onClicked: root.cartRequested(bookData.bookId || 0)
                }

                AppButton {
                    Layout.fillWidth: true
                    text: root.canReserve ? "加入预约队列"
                                          : (root.canBorrow ? "提交借阅申请" : "当前不可申请")
                    enabled: (root.canBorrow || root.canReserve)
                             && !BookService.busy
                             && !ReservationService.busy
                    loading: BookService.busy || ReservationService.busy
                    backgroundColor: "#718A63"
                    pressedColor: "#526947"
                    textColor: "#FFFFFF"
                    borderColor: "#526947"
                    borderWidth: 1
                    onClicked: root.canReserve
                               ? root.reservationRequested(bookData.bookId || 0)
                               : root.borrowRequested(bookData.bookId || 0)
                }
            }
        }
    }
}
