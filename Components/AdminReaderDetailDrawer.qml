import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Drawer {
    id: root

    signal feedback(string message, string kind)

    property int selectedTab: 0
    property int requestedUserId: 0
    property var initialReader: ({})

    function openForReader(readerData) {
        initialReader = readerData || ({})
        requestedUserId = Number(initialReader.userId || 0)
        selectedTab = 0
        open()
        AdminReaderDetailService.loadReader(requestedUserId)
    }

    function statusText(status) {
        if (status === "overdue") return "已逾期"
        if (status === "borrowed") return "借阅中"
        if (status === "returned") return "已归还"
        if (status === "pending") return "待审核"
        if (status === "rejected") return "已拒绝"
        if (status === "return_pending") return "归还待确认"
        if (status === "renew_pending") return "续借待审核"
        return status || "未知"
    }

    function statusColor(status) {
        if (status === "overdue" || status === "rejected") return "#A64743"
        if (status === "returned") return "#4E8A62"
        if (status === "pending" || status === "return_pending" || status === "renew_pending") return "#9B672E"
        return "#526947"
    }

    function postTypeText(type) {
        if (type === "note") return "读书笔记"
        if (type === "experience") return "借阅心得"
        return "书评"
    }

    function postStatusText(status) {
        if (status === "hidden") return "违规隐藏"
        if (status === "deleted") return "用户删除"
        return "正常发布"
    }

    function metric(primaryValue, fallbackValue) {
        if (primaryValue !== undefined && primaryValue !== null)
            return String(primaryValue)
        if (fallbackValue !== undefined && fallbackValue !== null)
            return String(fallbackValue)
        return "0"
    }

    parent: Overlay.overlay
    edge: Qt.RightEdge
    width: Math.min(780, parent ? parent.width * 0.72 : 780)
    height: parent ? parent.height : 720
    modal: true
    interactive: true
    padding: 0
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    onClosed: {
        requestedUserId = 0
        initialReader = ({})
        AdminReaderDetailService.clear()
    }

    Connections {
        target: AdminReaderDetailService
        function onLoadFailed(message) { root.feedback(message, "danger") }
    }

    background: Rectangle {
        color: "#FFFDF7"
        border.width: 1
        border.color: "#D8D2C3"
    }

    contentItem: Item {
        ColumnLayout {
            anchors.fill: parent
            spacing: 0

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 82
            color: "#EAF1E5"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 22
                anchors.rightMargin: 14
                spacing: 14

                Rectangle {
                    Layout.preferredWidth: 52
                    Layout.preferredHeight: 52
                    radius: 26
                    color: "#D8E5D0"
                    clip: true

                    Image {
                        anchors.fill: parent
                        anchors.margins: 2
                        source: (AdminReaderDetailService.reader.avatar || root.initialReader.avatar || "").length > 0
                                ? (AdminReaderDetailService.reader.avatar || root.initialReader.avatar)
                                : "qrc:/Resource/Images/default_avatar.png"
                        fillMode: Image.PreserveAspectCrop
                        asynchronous: true
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Text {
                        Layout.fillWidth: true
                        text: (AdminReaderDetailService.reader.name || root.initialReader.name || "读者") + " · 借阅与书评详情"
                        color: "#384238"
                        font.pixelSize: 20
                        font.weight: Font.Bold
                        elide: Text.ElideRight
                    }
                    Text {
                        Layout.fillWidth: true
                        text: "账号 " + (AdminReaderDetailService.reader.account || root.initialReader.account || "—")
                              + "  ·  " + (AdminReaderDetailService.reader.className || root.initialReader.className || "未填写班级")
                        color: "#667064"
                        font.pixelSize: 12
                        elide: Text.ElideRight
                    }
                }

                AppButton {
                    text: "刷新"
                    iconSource: "qrc:/Resource/Icons/icon_refresh.svg"
                    backgroundColor: "#FFF8F4EA"
                    pressedColor: "#D8E4CE"
                    textColor: "#526947"
                    borderColor: "#A6B89A"
                    borderWidth: 1
                    enabled: root.requestedUserId > 0 && !AdminReaderDetailService.busy
                    onClicked: AdminReaderDetailService.loadReader(root.requestedUserId)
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
                        opacity: 0.75
                    }
                    background: Rectangle {
                        radius: 10
                        color: closeButton.down ? "#D8E4CE" : "transparent"
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 116
            color: "#F8F4E9"
            border.width: 1
            border.color: "#E5DFD2"

            GridLayout {
                anchors.fill: parent
                anchors.margins: 14
                columns: 4
                columnSpacing: 10
                rowSpacing: 8

                Repeater {
                    model: [
                        { label: "信用分", value: root.metric(AdminReaderDetailService.reader.creditScore, root.initialReader.creditScore) },
                        { label: "累计借阅", value: root.metric(AdminReaderDetailService.reader.totalBorrowCount, root.initialReader.totalBorrowCount) },
                        { label: "当前借阅", value: root.metric(AdminReaderDetailService.reader.currentBorrowCount, root.initialReader.currentBorrowCount) },
                        { label: "社区内容", value: root.metric(AdminReaderDetailService.reader.postCount, 0) }
                    ]

                    delegate: Rectangle {
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: 12
                        color: "#FFFDF7"
                        border.width: 1
                        border.color: "#DDD6C8"
                        Column {
                            anchors.centerIn: parent
                            spacing: 3
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: modelData.value
                                color: "#526947"
                                font.pixelSize: 21
                                font.weight: Font.Bold
                            }
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: modelData.label
                                color: "#8A9386"
                                font.pixelSize: 11
                            }
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 62
            Layout.leftMargin: 18
            Layout.rightMargin: 18
            spacing: 10

            AppButton {
                Layout.fillWidth: true
                text: "借阅历史  " + AdminReaderDetailService.borrowHistory.length
                iconSource: "qrc:/Resource/Icons/icon_borrow_records.svg"
                backgroundColor: root.selectedTab === 0 ? "#718A63" : "#FFF8F4EA"
                pressedColor: root.selectedTab === 0 ? "#526947" : "#E3ECD9"
                textColor: root.selectedTab === 0 ? "#FFFFFF" : "#526947"
                borderColor: "#718A63"
                borderWidth: 1
                onClicked: root.selectedTab = 0
            }

            AppButton {
                Layout.fillWidth: true
                text: "书评与动态  " + AdminReaderDetailService.communityPosts.length
                iconSource: "qrc:/Resource/Icons/icon_community.svg"
                backgroundColor: root.selectedTab === 1 ? "#718A63" : "#FFF8F4EA"
                pressedColor: root.selectedTab === 1 ? "#526947" : "#E3ECD9"
                textColor: root.selectedTab === 1 ? "#FFFFFF" : "#526947"
                borderColor: "#718A63"
                borderWidth: 1
                onClicked: root.selectedTab = 1
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0
            currentIndex: root.selectedTab

            Item {
                ListView {
                    id: borrowList
                    anchors.fill: parent
                    anchors.margins: 16
                    clip: true
                    spacing: 10
                    model: AdminReaderDetailService.borrowHistory
                    boundsBehavior: Flickable.StopAtBounds

                    delegate: Rectangle {
                        required property var modelData
                        width: borrowList.width
                        height: 154
                        radius: 15
                        color: "#F9F6EC"
                        border.width: 1
                        border.color: "#DDD6C8"
                        clip: true

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 13
                            spacing: 13

                            Rectangle {
                                Layout.preferredWidth: 78
                                Layout.fillHeight: true
                                radius: 10
                                color: "#EEF3E6"
                                clip: true
                                Image {
                                    anchors.fill: parent
                                    anchors.margins: 5
                                    source: modelData.coverPath || "qrc:/Resource/Images/default_book_cover.png"
                                    fillMode: Image.PreserveAspectFit
                                    asynchronous: true
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                spacing: 5
                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        Layout.fillWidth: true
                                        text: modelData.title || "未知图书"
                                        color: "#384238"
                                        font.pixelSize: 15
                                        font.weight: Font.Bold
                                        elide: Text.ElideRight
                                    }
                                    Text {
                                        text: root.statusText(modelData.status)
                                        color: root.statusColor(modelData.status)
                                        font.pixelSize: 12
                                        font.weight: Font.DemiBold
                                    }
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: (modelData.author || "未知作者") + "  ·  ISBN " + (modelData.isbn || "—")
                                    color: "#667064"
                                    font.pixelSize: 11
                                    elide: Text.ElideRight
                                }
                                GridLayout {
                                    Layout.fillWidth: true
                                    columns: 3
                                    columnSpacing: 14
                                    rowSpacing: 4
                                    Text { text: "申请 " + modelData.requestTime; color: "#8A9386"; font.pixelSize: 10 }
                                    Text { text: "借出 " + modelData.borrowTime; color: "#8A9386"; font.pixelSize: 10 }
                                    Text { text: "应还 " + modelData.dueTime; color: modelData.overdueDays > 0 ? "#A64743" : "#8A9386"; font.pixelSize: 10 }
                                    Text { text: "归还 " + modelData.returnTime; color: "#8A9386"; font.pixelSize: 10 }
                                    Text { text: "续借 " + modelData.renewCount + " 次"; color: "#8A9386"; font.pixelSize: 10 }
                                    Text { text: modelData.overdueDays > 0 ? "逾期 " + modelData.overdueDays + " 天" : "未产生逾期"; color: modelData.overdueDays > 0 ? "#A64743" : "#4E8A62"; font.pixelSize: 10 }
                                }
                                Text {
                                    Layout.fillWidth: true
                                    visible: (modelData.rejectReason || "").length > 0
                                    text: "处理说明：" + modelData.rejectReason
                                    color: "#9B672E"
                                    font.pixelSize: 10
                                    elide: Text.ElideRight
                                }
                                Item { Layout.fillHeight: true }
                            }
                        }
                    }

                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                }

                Text {
                    anchors.centerIn: parent
                    visible: !AdminReaderDetailService.busy && AdminReaderDetailService.borrowHistory.length === 0
                    text: "该读者暂无借阅记录"
                    color: "#8A9386"
                    font.pixelSize: 14
                }
            }

            Item {
                ListView {
                    id: postList
                    anchors.fill: parent
                    anchors.margins: 16
                    clip: true
                    spacing: 10
                    model: AdminReaderDetailService.communityPosts
                    boundsBehavior: Flickable.StopAtBounds

                    delegate: Rectangle {
                        required property var modelData
                        width: postList.width
                        height: Math.max(174, postText.implicitHeight + 118)
                        radius: 15
                        color: "#F9F6EC"
                        border.width: 1
                        border.color: "#DDD6C8"
                        clip: true

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 14
                            spacing: 7

                            RowLayout {
                                Layout.fillWidth: true
                                Text {
                                    text: root.postTypeText(modelData.postType)
                                    color: "#526947"
                                    font.pixelSize: 11
                                    font.weight: Font.DemiBold
                                }
                                Text {
                                    text: "· " + (modelData.bookTitle || "未知图书")
                                    color: "#667064"
                                    font.pixelSize: 11
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                }
                                Text {
                                    text: root.postStatusText(modelData.status)
                                    color: modelData.status === "published" ? "#4E8A62" : "#A64743"
                                    font.pixelSize: 11
                                    font.weight: Font.DemiBold
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                text: modelData.title || "无标题"
                                color: "#384238"
                                font.pixelSize: 16
                                font.weight: Font.Bold
                                elide: Text.ElideRight
                            }

                            Text {
                                id: postText
                                Layout.fillWidth: true
                                text: modelData.content || ""
                                color: "#52605A"
                                font.pixelSize: 12
                                wrapMode: Text.Wrap
                                maximumLineCount: 4
                                elide: Text.ElideRight
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "评分 " + modelData.rating + " / 5"; color: "#9B672E"; font.pixelSize: 10 }
                                Text { text: "点赞 " + modelData.likeCount; color: "#8A9386"; font.pixelSize: 10 }
                                Text { text: "评论 " + modelData.commentCount; color: "#8A9386"; font.pixelSize: 10 }
                                Item { Layout.fillWidth: true }
                                Text { text: modelData.createdAt; color: "#8A9386"; font.pixelSize: 10 }
                            }

                            Text {
                                Layout.fillWidth: true
                                visible: (modelData.deleteReason || "").length > 0
                                text: "处理原因：" + modelData.deleteReason
                                color: "#A64743"
                                font.pixelSize: 10
                                elide: Text.ElideRight
                            }
                        }
                    }

                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                }

                Text {
                    anchors.centerIn: parent
                    visible: !AdminReaderDetailService.busy && AdminReaderDetailService.communityPosts.length === 0
                    text: "该读者暂无书评或阅读动态"
                    color: "#8A9386"
                    font.pixelSize: 14
                }
            }
        }

        }

        Rectangle {
            anchors.fill: parent
            visible: AdminReaderDetailService.busy
            color: "#A8FFFDF7"
            z: 10
            BusyIndicator {
                anchors.centerIn: parent
                running: parent.visible
            }
        }
    }
}
