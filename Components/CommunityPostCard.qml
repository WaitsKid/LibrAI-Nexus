import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    property int postId: 0
    property int userId: 0
    property string userName: ""
    property string userAvatar: ""
    property string bookTitle: ""
    property string bookAuthor: ""
    property string bookCoverPath: ""
    property string postTypeText: "书评"
    property string title: ""
    property string content: ""
    property int rating: 5
    property int likeCount: 0
    property int commentCount: 0
    property bool likedByMe: false
    property string createdText: ""
    property bool isMine: false
    property string status: "published"
    property string statusText: "正常发布"
    property string deleteReason: ""
    property bool adminMode: false

    signal likeClicked(int postId)
    signal commentsClicked(int postId, string postTitle)
    signal deleteClicked(int postId)
    signal moderateClicked(int postId)

    implicitHeight: card.implicitHeight

    Rectangle {
        id: card
        width: parent.width
        implicitHeight: contentColumn.implicitHeight + 34
        radius: 18
        color: root.status === "published" ? "#F5FFFDF8" : "#F2F2EFE8"
        border.width: 1
        border.color: root.status === "hidden" ? "#D9A6A1" : "#D8D2C3"

        ColumnLayout {
            id: contentColumn
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 17
            spacing: 13

            RowLayout {
                Layout.fillWidth: true
                spacing: 11

                Rectangle {
                    Layout.preferredWidth: 42
                    Layout.preferredHeight: 42
                    radius: 21
                    color: "#E3ECD9"
                    clip: true

                    Image {
                        anchors.fill: parent
                        source: root.userAvatar.length > 0
                                ? root.userAvatar
                                : "qrc:/Resource/Images/default_avatar.png"
                        fillMode: Image.PreserveAspectCrop
                        mipmap: true
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Text {
                        text: root.userName.length > 0 ? root.userName : "匿名读者"
                        color: "#384238"
                        font.pixelSize: 14
                        font.weight: Font.Bold
                    }

                    Text {
                        text: root.createdText
                        color: "#8A9386"
                        font.pixelSize: 11
                    }
                }

                Rectangle {
                    Layout.preferredWidth: typeText.implicitWidth + 20
                    Layout.preferredHeight: 28
                    radius: 9
                    color: "#E8EFE2"

                    Text {
                        id: typeText
                        anchors.centerIn: parent
                        text: root.postTypeText
                        color: "#5C7553"
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }
                }

                StatusBadge {
                    visible: root.adminMode
                    text: root.statusText
                    status: root.status === "published" ? "success"
                           : (root.status === "hidden" ? "danger" : "warning")
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 82
                radius: 13
                color: "#EEF3E9"
                border.width: 1
                border.color: "#D9E1D3"

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 12

                    Rectangle {
                        Layout.preferredWidth: 46
                        Layout.preferredHeight: 62
                        radius: 7
                        color: "#E2E7DD"
                        clip: true

                        Image {
                            anchors.fill: parent
                            source: root.bookCoverPath.length > 0
                                    ? root.bookCoverPath
                                    : "qrc:/Resource/Images/default_book_cover.png"
                            fillMode: Image.PreserveAspectCrop
                            mipmap: true
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 3

                        Text {
                            Layout.fillWidth: true
                            text: "《" + root.bookTitle + "》"
                            color: "#435043"
                            font.pixelSize: 14
                            font.weight: Font.Bold
                            elide: Text.ElideRight
                        }

                        Text {
                            Layout.fillWidth: true
                            text: root.bookAuthor
                            color: "#758073"
                            font.pixelSize: 12
                            elide: Text.ElideRight
                        }
                    }

                    Text {
                        text: "★★★★★".substring(0, Math.max(0, Math.min(5, root.rating)))
                        color: "#B87935"
                        font.pixelSize: 15
                    }
                }
            }

            Text {
                Layout.fillWidth: true
                text: root.status === "published" ? root.title : "[" + root.statusText + "] " + root.title
                color: "#384238"
                font.pixelSize: 18
                font.weight: Font.Bold
                wrapMode: Text.Wrap
            }

            Text {
                Layout.fillWidth: true
                text: root.adminMode
                      ? (root.content + (root.deleteReason.length > 0 ? "\n\n处理原因：" + root.deleteReason : ""))
                      : (root.status === "published"
                         ? root.content
                         : "该内容当前不对普通读者展示。")
                color: root.status === "published" || root.adminMode ? "#5E685C" : "#9A6A65"
                font.pixelSize: 14
                lineHeight: 1.35
                wrapMode: Text.Wrap
                maximumLineCount: 8
                elide: Text.ElideRight
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: "#E7E2D7"
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Button {
                    id: likeButton
                    visible: root.status === "published" && !root.adminMode
                    Layout.preferredWidth: 100
                    Layout.preferredHeight: 38
                    flat: true
                    hoverEnabled: false
                    onClicked: root.likeClicked(root.postId)

                    contentItem: RowLayout {
                        spacing: 7
                        Item { Layout.fillWidth: true }
                        Image {
                            Layout.preferredWidth: 18
                            Layout.preferredHeight: 18
                            source: root.likedByMe
                                    ? "qrc:/Resource/Icons/have_icon_liked.svg"
                                    : "qrc:/Resource/Icons/icon_like.svg"
                            fillMode: Image.PreserveAspectFit
                        }
                        Text {
                            text: (root.likedByMe ? "已赞 " : "点赞 ") + root.likeCount
                            color: root.likedByMe ? "#B87935" : "#5F6B5E"
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                        }
                        Item { Layout.fillWidth: true }
                    }

                    background: Rectangle {
                        radius: 10
                        color: likeButton.down ? "#E3ECD9" : "transparent"
                    }
                }

                Button {
                    id: commentsButton
                    Layout.preferredWidth: 116
                    Layout.preferredHeight: 38
                    flat: true
                    hoverEnabled: false
                    onClicked: root.commentsClicked(root.postId, root.title)

                    contentItem: RowLayout {
                        spacing: 7
                        Item { Layout.fillWidth: true }
                        Image {
                            Layout.preferredWidth: 18
                            Layout.preferredHeight: 18
                            source: "qrc:/Resource/Icons/icon_community.svg"
                            fillMode: Image.PreserveAspectFit
                        }
                        Text {
                            text: "评论 " + root.commentCount
                            color: "#5F6B5E"
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                        }
                        Item { Layout.fillWidth: true }
                    }

                    background: Rectangle {
                        radius: 10
                        color: commentsButton.down ? "#E3ECD9" : "transparent"
                    }
                }

                Item { Layout.fillWidth: true }

                AppButton {
                    visible: root.isMine && root.status === "published" && !root.adminMode
                    text: "删除"
                    iconSource: "qrc:/Resource/Icons/icon_delete.svg"
                    backgroundColor: "#FFF4EFEB"
                    pressedColor: "#F0D9D5"
                    textColor: "#A64743"
                    borderColor: "#D9A6A1"
                    borderWidth: 1
                    onClicked: root.deleteClicked(root.postId)
                }

                AppButton {
                    visible: root.adminMode && root.status === "published"
                    text: "处理违规"
                    iconSource: "qrc:/Resource/Icons/icon_warning.svg"
                    backgroundColor: "#C75A55"
                    pressedColor: "#A64743"
                    textColor: "#FFFFFF"
                    borderColor: "#A64743"
                    borderWidth: 1
                    onClicked: root.moderateClicked(root.postId)
                }
            }
        }
    }
}
