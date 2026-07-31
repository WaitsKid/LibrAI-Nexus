import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    signal feedback(string message, string kind)

    property int pendingDeletePostId: 0

    function loadCurrent() {
        CommunityPostListModel.applyFilters(searchField.text,
                                            String(sortCombo.currentValue || "latest"),
                                            String(typeCombo.currentValue || "all"),
                                            false)
    }

    Component.onCompleted: loadCurrent()

    Connections {
        target: CommunityPostListModel

        function onRefreshFailed(message) {
            root.feedback(message, "danger")
        }
    }

    Connections {
        target: CommunityService

        function onActionSucceeded(message) {
            root.feedback(message, "success")
        }

        function onActionFailed(message) {
            root.feedback(message, "danger")
        }

        function onPostPublished() {
            editorDialog.close()
        }

        function onContentChanged() {
            root.loadCurrent()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 26
        anchors.rightMargin: 26
        anchors.topMargin: 22
        anchors.bottomMargin: 22
        spacing: 14

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 98
            radius: 18
            color: "#EFFFFDF7"
            border.width: 1
            border.color: "#D8D2C3"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 20
                anchors.rightMargin: 20
                spacing: 14

                Rectangle {
                    Layout.preferredWidth: 54
                    Layout.preferredHeight: 54
                    radius: 16
                    color: "#E3ECD9"

                    Image {
                        anchors.centerIn: parent
                        width: 29
                        height: 29
                        source: "qrc:/Resource/Icons/icon_community.svg"
                        fillMode: Image.PreserveAspectFit
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4

                    Text {
                        text: "阅读社区"
                        color: "#384238"
                        font.pixelSize: 20
                        font.weight: Font.Bold
                    }

                    Text {
                        Layout.fillWidth: true
                        text: "围绕具体图书发布书评、读书笔记和借阅心得，支持评论、回复与点赞"
                        color: "#788276"
                        font.pixelSize: 13
                        elide: Text.ElideRight
                    }
                }

                AppButton {
                    text: "发布动态"
                    iconSource: "qrc:/Resource/Icons/icon_add.svg"
                    onClicked: editorDialog.open()
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 72
            radius: 16
            color: "#EFFFFDF7"
            border.width: 1
            border.color: "#D8D2C3"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                spacing: 10

                AppTextField {
                    id: searchField
                    Layout.fillWidth: true
                    Layout.preferredHeight: 46
                    iconSource: "qrc:/Resource/Icons/icon_search.svg"
                    placeholderText: "搜索书名、作者、发布者、标题或正文"
                    onAccepted: root.loadCurrent()
                }

                AppComboBox {
                    id: typeCombo
                    Layout.preferredWidth: 142
                    model: [
                        { "name": "全部类型", "value": "all" },
                        { "name": "书评", "value": "review" },
                        { "name": "读书笔记", "value": "note" },
                        { "name": "借阅心得", "value": "experience" }
                    ]
                    textRole: "name"
                    valueRole: "value"
                }

                AppComboBox {
                    id: sortCombo
                    Layout.preferredWidth: 132
                    model: [
                        { "name": "最新发布", "value": "latest" },
                        { "name": "热度排序", "value": "hot" }
                    ]
                    textRole: "name"
                    valueRole: "value"
                }

                AppButton {
                    text: "查询"
                    iconSource: "qrc:/Resource/Icons/icon_search.svg"
                    onClicked: root.loadCurrent()
                }

                AppButton {
                    text: "刷新"
                    iconSource: "qrc:/Resource/Icons/icon_refresh.svg"
                    loading: CommunityPostListModel.busy
                    backgroundColor: "#FFF8F4EA"
                    pressedColor: "#E3ECD9"
                    textColor: "#526947"
                    borderColor: "#A6B89A"
                    borderWidth: 1
                    onClicked: root.loadCurrent()
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0

            ListView {
                id: postList
                anchors.fill: parent
                clip: true
                spacing: 13
                model: CommunityPostListModel
                visible: CommunityPostListModel.count > 0
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { }

                delegate: Item {
                    id: postDelegate

                    required property int postId
                    required property int userId
                    required property string userName
                    required property string userAvatar
                    required property string bookTitle
                    required property string bookAuthor
                    required property string bookCoverPath
                    required property string postTypeText
                    required property string title
                    required property string content
                    required property int rating
                    required property int likeCount
                    required property int commentCount
                    required property bool likedByMe
                    required property string createdText
                    required property bool isMine
                    required property string status
                    required property string statusText
                    required property string deleteReason

                    width: postList.width - 12
                    height: card.implicitHeight

                    CommunityPostCard {
                        id: card
                        width: parent.width
                        postId: postDelegate.postId
                        userId: postDelegate.userId
                        userName: postDelegate.userName
                        userAvatar: postDelegate.userAvatar
                        bookTitle: postDelegate.bookTitle
                        bookAuthor: postDelegate.bookAuthor
                        bookCoverPath: postDelegate.bookCoverPath
                        postTypeText: postDelegate.postTypeText
                        title: postDelegate.title
                        content: postDelegate.content
                        rating: postDelegate.rating
                        likeCount: postDelegate.likeCount
                        commentCount: postDelegate.commentCount
                        likedByMe: postDelegate.likedByMe
                        createdText: postDelegate.createdText
                        isMine: postDelegate.isMine
                        status: postDelegate.status
                        statusText: postDelegate.statusText
                        deleteReason: postDelegate.deleteReason

                        onLikeClicked: function(targetPostId) {
                            CommunityService.togglePostLike(targetPostId)
                        }
                        onCommentsClicked: function(targetPostId, targetTitle) {
                            commentDrawer.openForPost(targetPostId, targetTitle)
                        }
                        onDeleteClicked: function(targetPostId) {
                            root.pendingDeletePostId = targetPostId
                            deleteConfirm.open()
                        }
                    }
                }
            }

            Column {
                anchors.centerIn: parent
                width: 380
                spacing: 12
                visible: !CommunityPostListModel.busy && CommunityPostListModel.count === 0

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 190
                    height: 142
                    source: searchField.text.length > 0
                            ? "qrc:/Resource/EmptyStates/empty_search.png"
                            : "qrc:/Resource/EmptyStates/empty_community.png"
                    fillMode: Image.PreserveAspectFit
                }

                Text {
                    width: parent.width
                    text: searchField.text.length > 0
                          ? "没有找到符合条件的社区内容"
                          : "还没有社区动态，发布第一篇阅读内容吧"
                    color: "#526052"
                    font.pixelSize: 16
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                }
            }

            BusyIndicator {
                anchors.centerIn: parent
                running: CommunityPostListModel.busy
                visible: running
            }
        }
    }

    CommunityPostEditorDialog {
        id: editorDialog
        bookOptions: CommunityPostListModel.bookOptions
        onPublishRequested: function(bookId, postType, title, content, rating) {
            CommunityService.publishPost(bookId, postType, title, content, rating)
        }
    }

    CommunityCommentDrawer {
        id: commentDrawer
        adminMode: false
        onFeedback: function(message, kind) {
            root.feedback(message, kind)
        }
    }

    ConfirmActionPopup {
        id: deleteConfirm
        titleText: "删除社区动态"
        messageText: "删除后动态将不再出现在普通社区列表中，数据库保留软删除记录。"
        confirmText: "确认删除"
        destructive: true
        onConfirmed: {
            if (root.pendingDeletePostId > 0)
                CommunityService.deleteOwnPost(root.pendingDeletePostId)
            root.pendingDeletePostId = 0
        }
    }
}
