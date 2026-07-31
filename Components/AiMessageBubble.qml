import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    required property string kind
    required property string title
    required property string content
    required property string state
    required property string time

    property bool expanded: true

    readonly property bool userMessage: kind === "user"
    readonly property bool reasoningMessage: kind === "reasoning"
    readonly property bool toolMessage: kind === "tool"
    readonly property bool errorMessage: kind === "error"
    readonly property bool systemMessage: kind === "system"

    width: ListView.view ? ListView.view.width : 720
    implicitHeight: bubble.implicitHeight + 8

    Rectangle {
        id: bubble
        anchors.left: root.userMessage ? undefined : parent.left
        anchors.right: root.userMessage ? parent.right : undefined
        anchors.leftMargin: root.userMessage ? 0 : 8
        anchors.rightMargin: root.userMessage ? 8 : 0
        width: root.userMessage
               ? Math.min(parent.width * 0.72, Math.max(240, messageColumn.implicitWidth + 32))
               : parent.width - 16
        implicitHeight: messageColumn.implicitHeight + 24
        radius: 16
        color: {
            if (root.userMessage) return "#718A63"
            if (root.reasoningMessage) return "#EDF2F8"
            if (root.toolMessage) return "#FFF2DF"
            if (root.errorMessage) return "#FBE8E5"
            if (root.systemMessage) return "#F2EFE7"
            return "#F9FFFDF7"
        }
        border.width: root.userMessage ? 0 : 1
        border.color: {
            if (root.reasoningMessage) return "#A9BED1"
            if (root.toolMessage) return "#D6AE70"
            if (root.errorMessage) return "#D7928B"
            if (root.systemMessage) return "#D2CCBF"
            return "#D8D2C3"
        }

        ColumnLayout {
            id: messageColumn
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 12
            spacing: 7

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Image {
                    Layout.preferredWidth: 18
                    Layout.preferredHeight: 18
                    visible: !root.userMessage
                    source: {
                        if (root.reasoningMessage) return "qrc:/Resource/Icons/icon_brain.svg"
                        if (root.toolMessage) return "qrc:/Resource/Icons/icon_tool.svg"
                        if (root.errorMessage) return "qrc:/Resource/Icons/icon_error.svg"
                        if (root.systemMessage) return "qrc:/Resource/Icons/icon_info.svg"
                        return "qrc:/Resource/Icons/icon_ai_agent.svg"
                    }
                    fillMode: Image.PreserveAspectFit
                }

                Text {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: root.title
                    color: root.userMessage ? "#FFFFFF" : "#384238"
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }

                BusyIndicator {
                    Layout.preferredWidth: 18
                    Layout.preferredHeight: 18
                    visible: root.state === "streaming"
                    running: visible
                }

                Text {
                    text: root.time
                    color: root.userMessage ? "#DDE9D9" : "#8A9386"
                    font.pixelSize: 10
                }

                Button {
                    id: expandButton
                    visible: root.reasoningMessage || root.toolMessage
                    Layout.preferredWidth: 26
                    Layout.preferredHeight: 26
                    flat: true
                    onClicked: root.expanded = !root.expanded

                    contentItem: Image {
                        source: root.expanded
                                ? "qrc:/Resource/Icons/icon_arrow_down.svg"
                                : "qrc:/Resource/Icons/icon_arrow_right.svg"
                        fillMode: Image.PreserveAspectFit
                        opacity: 0.68
                    }

                    background: Rectangle {
                        radius: 7
                        color: expandButton.down ? "#DDE6E9" : "transparent"
                    }
                }
            }

            TextEdit {
                id: contentText
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                visible: root.expanded || (!root.reasoningMessage && !root.toolMessage)
                readOnly: true
                selectByMouse: true
                text: root.content.length > 0 ? root.content : "正在生成…"
                textFormat: root.reasoningMessage || root.toolMessage
                            ? Text.PlainText
                            : Text.MarkdownText
                wrapMode: TextEdit.Wrap
                color: root.userMessage ? "#FFFFFF" : "#4D584F"
                selectionColor: "#B7C9AE"
                selectedTextColor: "#243126"
                font.pixelSize: root.reasoningMessage || root.toolMessage ? 12 : 13
                Layout.topMargin: 2
                Layout.bottomMargin: 2
            }
        }
    }
}
