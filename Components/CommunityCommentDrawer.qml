import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Drawer {
    id: root

    property int postId: 0
    property string postTitle: ""
    property bool adminMode: false
    property var expandedRoots: ({})
    property int replyRootId: 0
    property int replyTargetUserId: 0
    property string replyTargetName: ""
    property int pendingDeleteCommentId: 0
    property int pendingModerateCommentId: 0

    signal feedback(string message, string kind)

    edge: Qt.RightEdge
    width: Math.min(610, parent ? parent.width * 0.48 : 610)
    height: parent ? parent.height : 800
    modal: true
    interactive: true
    padding: 0

    function openForPost(targetPostId, targetTitle) {
        postId = targetPostId
        postTitle = targetTitle
        expandedRoots = ({})
        cancelReply()
        CommunityCommentListModel.refreshForPost(postId, adminMode)
        open()
    }

    function isExpanded(rootId) {
        return expandedRoots[String(rootId)] === true
    }

    function toggleReplies(rootId) {
        let copy = ({})
        for (const key in expandedRoots)
            copy[key] = expandedRoots[key]
        copy[String(rootId)] = !isExpanded(rootId)
        expandedRoots = copy
    }

    function beginReply(rootId, targetUserId, targetName) {
        replyRootId = rootId
        replyTargetUserId = targetUserId
        replyTargetName = targetName
        commentArea.forceActiveFocus()
    }

    function cancelReply() {
        replyRootId = 0
        replyTargetUserId = 0
        replyTargetName = ""
        commentArea.text = ""
    }

    onOpened: {
        if (postId > 0)
            CommunityCommentListModel.refreshForPost(postId, adminMode)
    }

    background: Rectangle {
        color: "#FFFDF7"
        border.width: 1
        border.color: "#D8D2C3"
    }

    Connections {
        target: CommunityCommentListModel

        function onRefreshFailed(message) {
            root.feedback(message, "danger")
        }
    }

    Connections {
        target: CommunityService

        function onCommentAdded(changedPostId) {
            if (root.postId === changedPostId)
                root.cancelReply()
        }

        function onContentChanged() {
            if (root.opened && root.postId > 0)
                CommunityCommentListModel.refreshForPost(root.postId, root.adminMode)
        }
    }

    contentItem: ColumnLayout {
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 74
            Layout.leftMargin: 22
            Layout.rightMargin: 16
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 3

                Text {
                    Layout.fillWidth: true
                    text: root.adminMode ? "社区评论管理" : "评论与回复"
                    color: "#384238"
                    font.pixelSize: 19
                    font.weight: Font.Bold
                    elide: Text.ElideRight
                }

                Text {
                    Layout.fillWidth: true
                    text: root.postTitle
                    color: "#7B8578"
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }
            }

            Button {
                id: refreshButton
                Layout.preferredWidth: 36
                Layout.preferredHeight: 36
                flat: true
                hoverEnabled: false
                onClicked: CommunityCommentListModel.refreshForPost(root.postId, root.adminMode)

                contentItem: Image {
                    source: "qrc:/Resource/Icons/icon_refresh.svg"
                    fillMode: Image.PreserveAspectFit
                    opacity: 0.75
                }

                background: Rectangle {
                    radius: 9
                    color: refreshButton.down ? "#E3ECD9" : "transparent"
                }
            }

            Button {
                id: closeButton
                Layout.preferredWidth: 36
                Layout.preferredHeight: 36
                flat: true
                hoverEnabled: false
                onClicked: root.close()

                contentItem: Image {
                    source: "qrc:/Resource/Icons/icon_close.svg"
                    fillMode: Image.PreserveAspectFit
                    opacity: 0.75
                }

                background: Rectangle {
                    radius: 9
                    color: closeButton.down ? "#E3ECD9" : "transparent"
                }
            }
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: "#E5DFD2" }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ListView {
                id: commentList
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 12
                anchors.topMargin: 14
                anchors.bottomMargin: 10
                clip: true
                spacing: 8
                model: CommunityCommentListModel
                visible: CommunityCommentListModel.count > 0
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { }

                delegate: Item {
                    id: commentDelegate

                    required property int commentId
                    required property int userId
                    required property string userName
                    required property string userAvatar
                    required property int rootCommentId
                    required property string replyToUserName
                    required property string content
                    required property string createdText
                    required property int level
                    required property int replyCount
                    required property bool isMine
                    required property bool canDelete
                    required property string status
                    required property string statusText
                    required property string deleteReason

                    width: commentList.width - 10
                    visible: level === 0 || root.isExpanded(rootCommentId)
                    height: visible ? commentCard.implicitHeight + 4 : 0

                    Rectangle {
                        id: commentCard
                        x: commentDelegate.level === 1 ? 44 : 0
                        width: parent.width - x
                        implicitHeight: commentBody.implicitHeight + 24
                        radius: 14
                        color: commentDelegate.level === 1 ? "#F6F4ECE4" : "#F6FFFDF7"
                        border.width: 1
                        border.color: commentDelegate.status === "hidden" ? "#D9A6A1" : "#DDD7CA"

                        ColumnLayout {
                            id: commentBody
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.margins: 12
                            spacing: 7

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 9

                                Rectangle {
                                    Layout.preferredWidth: 32
                                    Layout.preferredHeight: 32
                                    radius: 16
                                    color: "#E3ECD9"
                                    clip: true

                                    Image {
                                        anchors.fill: parent
                                        source: commentDelegate.userAvatar.length > 0
                                                ? commentDelegate.userAvatar
                                                : "qrc:/Resource/Images/default_avatar.png"
                                        fillMode: Image.PreserveAspectCrop
                                    }
                                }

                                Text {
                                    text: commentDelegate.userName
                                    color: "#435043"
                                    font.pixelSize: 13
                                    font.weight: Font.Bold
                                }

                                Text {
                                    visible: commentDelegate.level === 1 && commentDelegate.replyToUserName.length > 0
                                    text: "回复 @" + commentDelegate.replyToUserName
                                    color: "#718A63"
                                    font.pixelSize: 12
                                }

                                Item { Layout.fillWidth: true }

                                Text {
                                    text: commentDelegate.createdText
                                    color: "#929A8F"
                                    font.pixelSize: 10
                                }

                                StatusBadge {
                                    visible: root.adminMode && commentDelegate.status !== "published"
                                    text: commentDelegate.statusText
                                    status: commentDelegate.status === "hidden" ? "danger" : "warning"
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                text: commentDelegate.content
                                color: commentDelegate.status === "published" ? "#596458" : "#9A6A65"
                                font.pixelSize: 13
                                lineHeight: 1.3
                                wrapMode: Text.Wrap
                            }

                            Text {
                                Layout.fillWidth: true
                                visible: root.adminMode && commentDelegate.deleteReason.length > 0
                                text: "处理原因：" + commentDelegate.deleteReason
                                color: "#A64743"
                                font.pixelSize: 11
                                wrapMode: Text.Wrap
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 6

                                Button {
                                    id: replyButton
                                    visible: !root.adminMode && commentDelegate.status === "published"
                                    Layout.preferredWidth: 68
                                    Layout.preferredHeight: 30
                                    flat: true
                                    hoverEnabled: false
                                    text: "回复"
                                    onClicked: root.beginReply(commentDelegate.rootCommentId,
                                                               commentDelegate.userId,
                                                               commentDelegate.userName)

                                    contentItem: Text {
                                        text: replyButton.text
                                        color: "#5C7553"
                                        font.pixelSize: 12
                                        font.weight: Font.DemiBold
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                    }

                                    background: Rectangle {
                                        radius: 8
                                        color: replyButton.down ? "#E3ECD9" : "transparent"
                                    }
                                }

                                Button {
                                    id: expandButton
                                    visible: commentDelegate.level === 0 && commentDelegate.replyCount > 0
                                    Layout.preferredWidth: 126
                                    Layout.preferredHeight: 30
                                    flat: true
                                    hoverEnabled: false
                                    onClicked: root.toggleReplies(commentDelegate.commentId)

                                    contentItem: Text {
                                        text: root.isExpanded(commentDelegate.commentId)
                                              ? "收起 " + commentDelegate.replyCount + " 条回复"
                                              : "展开 " + commentDelegate.replyCount + " 条回复"
                                        color: "#6689A6"
                                        font.pixelSize: 12
                                        font.weight: Font.DemiBold
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                    }

                                    background: Rectangle {
                                        radius: 8
                                        color: expandButton.down ? "#E4EDF3" : "transparent"
                                    }
                                }

                                Item { Layout.fillWidth: true }

                                Button {
                                    id: deleteButton
                                    visible: !root.adminMode
                                             && commentDelegate.isMine
                                             && commentDelegate.status === "published"
                                    Layout.preferredWidth: 62
                                    Layout.preferredHeight: 30
                                    flat: true
                                    hoverEnabled: false
                                    onClicked: {
                                        root.pendingDeleteCommentId = commentDelegate.commentId
                                        deleteConfirm.open()
                                    }

                                    contentItem: Text {
                                        text: "删除"
                                        color: "#A64743"
                                        font.pixelSize: 12
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                    }

                                    background: Rectangle {
                                        radius: 8
                                        color: deleteButton.down ? "#F0D9D5" : "transparent"
                                    }
                                }

                                Button {
                                    id: moderateButton
                                    visible: root.adminMode && commentDelegate.status === "published"
                                    Layout.preferredWidth: 86
                                    Layout.preferredHeight: 30
                                    flat: true
                                    hoverEnabled: false
                                    onClicked: {
                                        root.pendingModerateCommentId = commentDelegate.commentId
                                        moderationDialog.targetDescription = "隐藏该评论并保留其下方回复结构。"
                                        moderationDialog.open()
                                    }

                                    contentItem: Text {
                                        text: "处理违规"
                                        color: "#A64743"
                                        font.pixelSize: 12
                                        font.weight: Font.DemiBold
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                    }

                                    background: Rectangle {
                                        radius: 8
                                        color: moderateButton.down ? "#F0D9D5" : "transparent"
                                    }
                                }
                            }
                        }
                    }
                }
            }

            Column {
                anchors.centerIn: parent
                width: 320
                spacing: 12
                visible: !CommunityCommentListModel.busy && CommunityCommentListModel.count === 0

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 170
                    height: 125
                    source: "qrc:/Resource/EmptyStates/empty_community.png"
                    fillMode: Image.PreserveAspectFit
                }

                Text {
                    width: parent.width
                    text: root.adminMode ? "该动态暂时没有评论" : "还没有评论，来发表第一条观点吧"
                    color: "#637060"
                    font.pixelSize: 14
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                }
            }

            BusyIndicator {
                anchors.centerIn: parent
                running: CommunityCommentListModel.busy
                visible: running
            }
        }

        Rectangle {
            visible: !root.adminMode
            Layout.fillWidth: true
            Layout.preferredHeight: inputColumn.implicitHeight + 24
            color: "#F9F6ED"
            border.width: 1
            border.color: "#E5DFD2"

            ColumnLayout {
                id: inputColumn
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 12
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    visible: root.replyRootId > 0

                    Text {
                        Layout.fillWidth: true
                        text: "正在回复 @" + root.replyTargetName
                        color: "#718A63"
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }

                    Button {
                        id: cancelReplyButton
                        Layout.preferredWidth: 62
                        Layout.preferredHeight: 28
                        flat: true
                        hoverEnabled: false
                        text: "取消"
                        onClicked: root.cancelReply()
                        contentItem: Text {
                            text: cancelReplyButton.text
                            color: "#8A5A55"
                            font.pixelSize: 12
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        background: Rectangle {
                            radius: 8
                            color: cancelReplyButton.down ? "#F0D9D5" : "transparent"
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 76
                        radius: 12
                        color: "#FFFDF7"
                        border.width: 1
                        border.color: commentArea.activeFocus ? "#718A63" : "#D8D2C3"

                        TextArea {
                            id: commentArea
                            anchors.fill: parent
                            anchors.margins: 4
                            placeholderText: root.replyRootId > 0 ? "写下回复……" : "写下评论……"
                            color: "#384238"
                            placeholderTextColor: "#8A9386"
                            font.pixelSize: 13
                            wrapMode: TextEdit.Wrap
                            selectByMouse: true
                            background: null
                        }
                    }

                    AppButton {
                        Layout.preferredWidth: 92
                        text: root.replyRootId > 0 ? "回复" : "评论"
                        loading: CommunityService.busy
                        enabled: !CommunityService.busy && commentArea.text.trim().length > 0
                        onClicked: CommunityService.addComment(root.postId,
                                                               root.replyRootId,
                                                               root.replyTargetUserId,
                                                               commentArea.text)
                    }
                }
            }
        }
    }

    ConfirmActionPopup {
        id: deleteConfirm
        titleText: "删除评论"
        messageText: "删除后将显示占位文本，已有回复结构不会被破坏。"
        confirmText: "确认删除"
        destructive: true
        onConfirmed: {
            if (root.pendingDeleteCommentId > 0)
                CommunityService.deleteOwnComment(root.pendingDeleteCommentId)
            root.pendingDeleteCommentId = 0
        }
    }

    ModerationDialog {
        id: moderationDialog
        titleText: "处理违规评论"
        onConfirmed: function(reason) {
            if (root.pendingModerateCommentId > 0)
                CommunityService.moderateComment(root.pendingModerateCommentId, reason)
            root.pendingModerateCommentId = 0
        }
    }
}
