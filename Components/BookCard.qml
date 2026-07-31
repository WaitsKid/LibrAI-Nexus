import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property int bookId: 0
    property string coverPath: ""
    property string title: ""
    property string author: ""
    property string categoryName: ""
    property string location: ""
    property int totalCount: 0
    property int availableCount: 0
    property int borrowCount: 0
    property real salePrice: 0
    property bool saleEnabled: false
    property string activeBorrowStatus: ""
    property string activeReservationStatus: ""
    property bool canBorrow: false
    property bool canReserve: false
    property bool isFavorite: false

    signal detailsRequested()
    signal borrowRequested()
    signal reservationRequested()
    signal favoriteRequested()

    function requestText() {
        if (activeBorrowStatus === "pending")
            return "等待审核"
        if (activeBorrowStatus === "borrowed")
            return "借阅中"
        if (activeBorrowStatus === "return_pending")
            return "归还审核中"
        if (activeBorrowStatus === "renew_pending")
            return "续借审核中"
        if (activeReservationStatus === "waiting")
            return "预约排队中"
        if (activeReservationStatus === "notified")
            return "预约已到书"
        if (canReserve)
            return "加入预约"
        if (availableCount <= 0)
            return "暂无库存"
        return "申请借阅"
    }

    radius: 18
    color: "#F2FFFDF7"
    border.width: 1
    border.color: "#D8D2C3"
    clip: true

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 7

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 158
            Layout.minimumHeight: 158
            Layout.maximumHeight: 158

            Image {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 108
                height: 154
                source: root.coverPath.length > 0
                        ? root.coverPath
                        : "qrc:/Resource/Images/default_book_cover.png"
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                mipmap: true

                Rectangle {
                    anchors.fill: parent
                    radius: 8
                    color: "transparent"
                    border.width: 1
                    border.color: "#D8D2C3"
                }
            }

            Button {
                id: favoriteButton
                anchors.left: parent.left
                anchors.top: parent.top
                width: 36
                height: 36
                flat: true
                enabled: !LibraryService.busy
                onClicked: root.favoriteRequested()

                contentItem: Image {
                    anchors.centerIn: parent
                    width: 20
                    height: 20
                    source: root.isFavorite
                            ? "qrc:/Resource/Icons/icon_favorited.svg"
                            : "qrc:/Resource/Icons/icon_favorite.svg"
                    fillMode: Image.PreserveAspectFit
                }

                background: Rectangle {
                    radius: 11
                    color: favoriteButton.down ? "#F0DED4" : "#F7F0E5"
                    border.width: 1
                    border.color: root.isFavorite ? "#D59A72" : "#D8D2C3"
                }

                ToolTip.visible: hovered
                ToolTip.text: root.isFavorite ? "取消收藏" : "加入收藏"
            }

            StatusBadge {
                anchors.right: parent.right
                anchors.top: parent.top
                text: root.availableCount > 0 ? "可借 " + root.availableCount : "已借完"
                status: root.availableCount > 0 ? "success" : "warning"
            }
        }

        Text {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            text: root.title
            color: "#384238"
            font.pixelSize: 15
            font.weight: Font.DemiBold
            maximumLineCount: 1
            elide: Text.ElideRight
        }

        Text {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            text: root.author
            color: "#667064"
            font.pixelSize: 12
            maximumLineCount: 1
            elide: Text.ElideRight
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            spacing: 6

            Rectangle {
                Layout.preferredWidth: Math.min(categoryText.implicitWidth + 16,
                                                Math.max(76, root.width * 0.54))
                Layout.preferredHeight: 24
                radius: 12
                color: "#E3ECD9"
                clip: true

                Text {
                    id: categoryText
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    text: root.categoryName
                    color: "#526947"
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }
            }

            Item { Layout.fillWidth: true }

            Text {
                text: "借阅 " + root.borrowCount
                color: "#8A9386"
                font.pixelSize: 11
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            spacing: 6

            Text {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                text: "馆藏位置：" + (root.location.length > 0 ? root.location : "暂未设置")
                color: "#8A9386"
                font.pixelSize: 11
                maximumLineCount: 1
                elide: Text.ElideRight
            }

            Text {
                visible: root.saleEnabled
                text: "¥" + root.salePrice.toFixed(2)
                color: "#A66038"
                font.pixelSize: 12
                font.weight: Font.DemiBold
            }
        }

        Item {
            Layout.fillHeight: true
            Layout.minimumHeight: 0
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            Layout.preferredHeight: 38
            Layout.minimumHeight: 38
            Layout.maximumHeight: 38
            spacing: 8

            AppButton {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.preferredHeight: 38
                text: "查看详情"
                hPadding: 8
                backgroundColor: "#FFF8F4EA"
                pressedColor: "#E3ECD9"
                textColor: "#526947"
                borderColor: "#A6B89A"
                borderWidth: 1
                cornerRadius: 10
                onClicked: root.detailsRequested()
            }

            AppButton {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.preferredHeight: 38
                text: root.requestText()
                hPadding: 6
                enabled: (root.canBorrow || root.canReserve)
                         && !BookService.busy
                         && !ReservationService.busy
                backgroundColor: "#718A63"
                pressedColor: "#526947"
                textColor: "#FFFFFF"
                borderColor: "#526947"
                borderWidth: 1
                cornerRadius: 10
                onClicked: root.canReserve ? root.reservationRequested() : root.borrowRequested()
            }
        }
    }
}
