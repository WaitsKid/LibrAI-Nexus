import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    signal feedback(string message, string kind)

    readonly property var readerPrompts: [
        "推荐两本适合学习 Qt 和 QML 的馆藏图书，并说明库存情况",
        "查询我的借阅记录，提醒我哪些图书快到期了",
        "告诉我当前借阅、续借和预约规则",
        "查询我的会员等级、购物车和最近订单",
        "帮我找一本有库存的软件工程类图书"
    ]

    readonly property var adminPrompts: [
        "查看当前平台概览和待处理事项",
        "推荐几本当前库存充足的热门图书",
        "解释当前借阅规则和信用分限制",
        "查询馆藏中与 Qt、C++ 相关的图书",
        "总结管理员今天应该优先处理什么"
    ]

    readonly property var activePrompts: SessionManager.admin ? adminPrompts : readerPrompts

    function sendText(text) {
        const normalized = text.trim()
        if (normalized.length === 0 || AiAgentService.busy)
            return
        AiAgentService.sendMessage(normalized)
        inputArea.text = ""
    }

    Rectangle {
        id: headerPanel
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.leftMargin: 24
        anchors.rightMargin: 24
        anchors.topMargin: 20
        height: 92
        radius: 18
        color: "#EFFFFDF7"
        border.width: 1
        border.color: "#D8D2C3"

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 20
            anchors.rightMargin: 18
            spacing: 14

            Rectangle {
                Layout.preferredWidth: 54
                Layout.preferredHeight: 54
                radius: 17
                color: "#E3ECD9"
                border.width: 1
                border.color: "#A6B89A"

                Image {
                    anchors.centerIn: parent
                    width: 30
                    height: 30
                    source: "qrc:/Resource/Icons/icon_ai_agent.svg"
                    fillMode: Image.PreserveAspectFit
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 3

                Text {
                    text: "LibrAI 智能 Agent"
                    color: "#384238"
                    font.pixelSize: 20
                    font.weight: Font.Bold
                }

                Text {
                    Layout.fillWidth: true
                    text: "Python 负责推理和工具执行，Qt 通过 WebSocket 实时展示思考、调用工具与最终回答"
                    color: "#788178"
                    font.pixelSize: 11
                    elide: Text.ElideRight
                }
            }

            Rectangle {
                Layout.preferredWidth: 224
                Layout.preferredHeight: 48
                radius: 13
                color: AiAgentService.connected ? "#E5F1E7" : "#FAEEDC"
                border.width: 1
                border.color: AiAgentService.connected ? "#8FB29A" : "#D3A66F"

                Column {
                    anchors.centerIn: parent
                    width: parent.width - 20
                    spacing: 2

                    Text {
                        width: parent.width
                        text: AiAgentService.connected ? "Agent Online" : "Agent Offline"
                        color: AiAgentService.connected ? "#4E8A62" : "#9B672E"
                        font.pixelSize: 12
                        font.weight: Font.Bold
                        horizontalAlignment: Text.AlignHCenter
                    }

                    Text {
                        width: parent.width
                        text: AiAgentService.statusText
                        color: "#667064"
                        font.pixelSize: 10
                        elide: Text.ElideRight
                        horizontalAlignment: Text.AlignHCenter
                    }
                }
            }

            AppButton {
                Layout.preferredWidth: 112
                text: AiAgentService.connected ? "重新连接" : "连接服务"
                hPadding: 10
                iconSource: "qrc:/Resource/Icons/icon_refresh.svg"
                backgroundColor: AiAgentService.connected ? "#FFF8F4EA" : "#718A63"
                pressedColor: AiAgentService.connected ? "#E3ECD9" : "#526947"
                textColor: AiAgentService.connected ? "#526947" : "#FFFFFF"
                borderColor: AiAgentService.connected ? "#A6B89A" : "#526947"
                borderWidth: 1
                onClicked: AiAgentService.reloadConfiguration()
            }
        }
    }

    RowLayout {
        id: mainArea
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: headerPanel.bottom
        anchors.bottom: inputPanel.top
        anchors.topMargin: 12
        anchors.bottomMargin: 12
        spacing: 12

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumWidth: 0
            radius: 18
            color: "#EFFFFDF7"
            border.width: 1
            border.color: "#D8D2C3"
            clip: true

            ListView {
                id: messageList
                anchors.fill: parent
                anchors.margins: 12
                model: AiAgentService.messages
                spacing: 8
                clip: true
                boundsBehavior: Flickable.StopAtBounds

                delegate: AiMessageBubble {
                    width: messageList.width
                    visible: showReasoningSwitch.checked || kind !== "reasoning"
                    height: visible ? implicitHeight : 0
                }

                ScrollBar.vertical: ScrollBar {
                    policy: ScrollBar.AsNeeded
                }

                onCountChanged: {
                    if (autoScrollSwitch.checked)
                        positionViewAtEnd()
                }
            }

            ColumnLayout {
                anchors.centerIn: parent
                width: Math.min(540, parent.width - 50)
                spacing: 12
                visible: messageList.count === 0

                Image {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: 92
                    Layout.preferredHeight: 92
                    source: "qrc:/Resource/Icons/icon_ai_agent.svg"
                    fillMode: Image.PreserveAspectFit
                    opacity: 0.82
                }

                Text {
                    Layout.fillWidth: true
                    text: "查询馆藏、借阅和订单信息"
                    color: "#384238"
                    font.pixelSize: 18
                    font.weight: Font.Bold
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                }

                Text {
                    Layout.fillWidth: true
                    text: "需要修改数据时，Agent 只会在收到明确指令后提交借阅、预约或加入购物车。"
                    color: "#7A837A"
                    font.pixelSize: 12
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    lineHeight: 1.35
                }
            }
        }

        Rectangle {
            Layout.preferredWidth: root.width >= 1040 ? 300 : 0
            Layout.fillHeight: true
            visible: root.width >= 1040
            radius: 18
            color: "#EFFFFDF7"
            border.width: 1
            border.color: "#D8D2C3"
            clip: true

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 12

                Text {
                    text: "快捷任务"
                    color: "#384238"
                    font.pixelSize: 15
                    font.weight: Font.Bold
                }

                Text {
                    Layout.fillWidth: true
                    text: SessionManager.admin ? "管理员数据查询与任务规划" : "读者常用查询与操作"
                    color: "#8A9386"
                    font.pixelSize: 11
                    wrapMode: Text.Wrap
                }

                Repeater {
                    model: root.activePrompts

                    Button {
                        required property string modelData
                        Layout.fillWidth: true
                        Layout.preferredHeight: 56
                        hoverEnabled: false
                        enabled: !AiAgentService.busy
                        onClicked: root.sendText(modelData)

                        contentItem: Text {
                            text: modelData
                            color: "#52605A"
                            font.pixelSize: 11
                            wrapMode: Text.Wrap
                            horizontalAlignment: Text.AlignLeft
                            verticalAlignment: Text.AlignVCenter
                        }

                        background: Rectangle {
                            radius: 12
                            color: parent.down ? "#E3ECD9" : "#F7F2E8"
                            border.width: 1
                            border.color: "#D8D2C3"
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                    color: "#E5DFD2"
                }

                RowLayout {
                    Layout.fillWidth: true

                    Text {
                        text: "显示思考过程"
                        color: "#667064"
                        font.pixelSize: 11
                    }
                    Item { Layout.fillWidth: true }
                    Switch {
                        id: showReasoningSwitch
                        checked: true
                    }
                }

                RowLayout {
                    Layout.fillWidth: true

                    Text {
                        text: "自动滚动"
                        color: "#667064"
                        font.pixelSize: 11
                    }
                    Item { Layout.fillWidth: true }
                    Switch {
                        id: autoScrollSwitch
                        checked: true
                    }
                }

                Item { Layout.fillHeight: true }

                Text {
                    Layout.fillWidth: true
                    text: "服务地址\n" + AiAgentService.serverUrl
                    color: "#8A9386"
                    font.pixelSize: 10
                    wrapMode: Text.WrapAnywhere
                }

                AppButton {
                    Layout.fillWidth: true
                    text: "清空对话"
                    iconSource: "qrc:/Resource/Icons/icon_delete.svg"
                    backgroundColor: "#FFF8F4EA"
                    pressedColor: "#EBCDC8"
                    textColor: "#A64743"
                    borderColor: "#D7928B"
                    borderWidth: 1
                    onClicked: AiAgentService.clearConversation()
                }
            }
        }
    }

    Rectangle {
        id: inputPanel
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: 24
        anchors.rightMargin: 24
        anchors.bottomMargin: 20
        height: 148
        radius: 18
        color: "#EFFFFDF7"
        border.width: 1
        border.color: "#D8D2C3"

        Item {
            anchors.fill: parent
            anchors.margins: 14

            Column {
                id: actionColumn
                anchors.top: parent.top
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                width: 140
                spacing: 8

                AppButton {
                    width: parent.width
                    height: (parent.height - parent.spacing) / 2
                    text: AiAgentService.busy ? "思考中" : "发送任务"
                    iconSource: "qrc:/Resource/Icons/icon_send.svg"
                    loading: AiAgentService.busy
                    enabled: AiAgentService.connected && inputArea.text.trim().length > 0 && !AiAgentService.busy
                    backgroundColor: "#718A63"
                    pressedColor: "#526947"
                    textColor: "#FFFFFF"
                    borderColor: "#526947"
                    borderWidth: 1
                    onClicked: root.sendText(inputArea.text)
                }

                AppButton {
                    width: parent.width
                    height: (parent.height - parent.spacing) / 2
                    text: "停止"
                    iconSource: "qrc:/Resource/Icons/icon_stop.svg"
                    enabled: AiAgentService.busy
                    backgroundColor: "#F8E5E2"
                    pressedColor: "#EBCDC8"
                    textColor: "#A64743"
                    borderColor: "#D7928B"
                    borderWidth: 1
                    onClicked: AiAgentService.stopGeneration()
                }
            }

            Rectangle {
                id: inputBox
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.right: actionColumn.left
                anchors.rightMargin: 12
                radius: 14
                color: "#FFFDF7"
                border.width: inputArea.activeFocus ? 1.5 : 1
                border.color: inputArea.activeFocus ? "#718A63" : "#D8D2C3"
                clip: true

                TextArea {
                    id: inputArea
                    anchors.fill: parent
                    anchors.margins: 10
                    placeholderText: AiAgentService.connected
                                     ? "输入任务，例如：帮我找一本有库存的 Qt 图书并加入购物车…"
                                     : "请先启动 ai_agent/main.py 并连接服务"
                    enabled: AiAgentService.connected && !AiAgentService.busy
                    color: "#384238"
                    placeholderTextColor: "#8A9386"
                    font.pixelSize: 13
                    wrapMode: TextArea.Wrap
                    selectByMouse: true
                    hoverEnabled: false
                    background: null

                    Keys.onPressed: function(event) {
                        if (event.key === Qt.Key_Return
                                && (event.modifiers & Qt.ControlModifier)) {
                            root.sendText(inputArea.text)
                            event.accepted = true
                        }
                    }
                }
            }
        }
    }

    Connections {
        target: AiAgentService

        function onFeedback(message, kind) {
            root.feedback(message, kind)
        }

        function onStreamUpdated() {
            if (autoScrollSwitch.checked)
                messageList.positionViewAtEnd()
        }
    }

    Component.onCompleted: AiAgentService.connectToServer()
}
