import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    signal feedback(string message, string kind)

    function textValue(value, fallback) {
        const result = String(value === undefined || value === null ? "" : value)
        return result.length > 0 ? result : fallback
    }

    function maxTrendValue() {
        let maximum = 1
        const source = ProfileService.monthlyTrend
        for (let i = 0; i < source.length; ++i)
            maximum = Math.max(maximum, Number(source[i].value || 0))
        return maximum
    }

    Component.onCompleted: ProfileService.refresh()

    Connections {
        target: ProfileService

        function onActionSucceeded(message) {
            if (editDialog.opened)
                editDialog.close()
            if (passwordDialog.opened)
                passwordDialog.close()
            root.feedback(message, "success")
        }

        function onActionFailed(message) {
            root.feedback(message, "danger")
        }
    }

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        Item {
            width: parent.width
            implicitHeight: pageColumn.implicitHeight + 44

            ColumnLayout {
                id: pageColumn
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.leftMargin: 26
                anchors.rightMargin: 26
                anchors.topMargin: 22
                spacing: 16

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 172
                    radius: 20
                    color: "#EFFFFDF7"
                    border.width: 1
                    border.color: "#D8D2C3"
                    clip: true

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 22
                        spacing: 20

                        Rectangle {
                            Layout.preferredWidth: 112
                            Layout.preferredHeight: 112
                            radius: 56
                            color: "#E3ECD9"
                            clip: true

                            Image {
                                anchors.fill: parent
                                source: root.textValue(ProfileService.profile.avatar, "")
                                fillMode: Image.PreserveAspectCrop
                                visible: source.toString().length > 0
                                asynchronous: true
                                cache: true
                            }

                            Text {
                                anchors.centerIn: parent
                                visible: root.textValue(ProfileService.profile.avatar, "").length === 0
                                text: root.textValue(ProfileService.profile.name, SessionManager.name).charAt(0)
                                color: "#526947"
                                font.pixelSize: 42
                                font.weight: Font.Bold
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            spacing: 5

                            RowLayout {
                                Layout.fillWidth: true
                                Layout.minimumWidth: 0
                                spacing: 10

                                Text {
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 0
                                    text: root.textValue(ProfileService.profile.name, SessionManager.name)
                                    color: "#384238"
                                    font.pixelSize: 26
                                    font.weight: Font.Bold
                                    elide: Text.ElideRight
                                }

                                StatusBadge {
                                    text: "普通读者"
                                    status: "success"
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                text: "账号：" + root.textValue(ProfileService.profile.account, SessionManager.account)
                                color: "#667064"
                                font.pixelSize: 13
                                elide: Text.ElideRight
                            }

                            Text {
                                Layout.fillWidth: true
                                text: root.textValue(ProfileService.profile.className, "暂未填写班级")
                                color: "#8A9386"
                                font.pixelSize: 13
                                elide: Text.ElideRight
                            }

                            Text {
                                Layout.fillWidth: true
                                text: "加入 LibrAI Nexus：" + root.textValue(ProfileService.profile.createdText, "--")
                                color: "#8A9386"
                                font.pixelSize: 11
                                elide: Text.ElideRight
                            }
                        }

                        ColumnLayout {
                            Layout.preferredWidth: 150
                            spacing: 10

                            AppButton {
                                Layout.fillWidth: true
                                text: "修改资料"
                                iconSource: "qrc:/Resource/Icons/icon_edit.svg"
                                onClicked: editDialog.openWithProfile(ProfileService.profile)
                            }

                            AppButton {
                                Layout.fillWidth: true
                                text: "修改密码"
                                iconSource: "qrc:/Resource/Icons/icon_password.svg"
                                backgroundColor: "#FFF8F4EA"
                                pressedColor: "#E3ECD9"
                                textColor: "#526947"
                                borderColor: "#A6B89A"
                                borderWidth: 1
                                onClicked: passwordDialog.openDialog()
                            }
                        }
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    columns: root.width >= 1120 ? 4 : 2
                    columnSpacing: 12
                    rowSpacing: 12

                    StatCard {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        title: "信用分"
                        value: root.textValue(ProfileService.profile.creditScore, "0")
                        subtitle: "保持良好借阅记录"
                        iconSource: "qrc:/Resource/Icons/icon_success.svg"
                        accentColor: Number(ProfileService.profile.creditScore || 0) >= 80 ? "#4E8A62" : "#B87935"
                    }

                    StatCard {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        title: "累计借阅"
                        value: root.textValue(ProfileService.readingSummary.totalBorrows, "0")
                        subtitle: "已进入借阅流程的总次数"
                        iconSource: "qrc:/Resource/Icons/icon_my_borrows.svg"
                        accentColor: "#6689A6"
                    }

                    StatCard {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        title: "当前借阅"
                        value: root.textValue(ProfileService.readingSummary.currentBorrows, "0")
                        subtitle: "借阅中、归还或续借审核中"
                        iconSource: "qrc:/Resource/Icons/icon_books.svg"
                        accentColor: "#718A63"
                    }

                    StatCard {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        title: "最喜欢的分类"
                        value: root.textValue(ProfileService.readingSummary.favoriteCategory, "暂无数据")
                        subtitle: "根据历史借阅次数统计"
                        iconSource: "qrc:/Resource/Icons/icon_category.svg"
                        accentColor: "#B87935"
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    columns: root.width >= 1060 ? 2 : 1
                    columnSpacing: 14
                    rowSpacing: 14

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 370
                        Layout.minimumWidth: 0
                        radius: 18
                        color: "#EFFFFDF7"
                        border.width: 1
                        border.color: "#D8D2C3"
                        clip: true

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 20
                            spacing: 12

                            RowLayout {
                                Layout.fillWidth: true

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: "个人资料"
                                        color: "#384238"
                                        font.pixelSize: 18
                                        font.weight: Font.Bold
                                    }
                                    Text {
                                        text: "用于借阅联系与账号识别"
                                        color: "#8A9386"
                                        font.pixelSize: 11
                                    }
                                }

                                Item { Layout.fillWidth: true }

                                AppButton {
                                    text: "编辑"
                                    iconSource: "qrc:/Resource/Icons/icon_edit.svg"
                                    hPadding: 14
                                    onClicked: editDialog.openWithProfile(ProfileService.profile)
                                }
                            }

                            Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: "#E5DFD2" }

                            Repeater {
                                model: [
                                    { "label": "姓名", "value": root.textValue(ProfileService.profile.name, "未填写"), "icon": "qrc:/Resource/Icons/icon_profile.svg" },
                                    { "label": "账号", "value": root.textValue(ProfileService.profile.account, "未填写"), "icon": "qrc:/Resource/Icons/icon_account.svg" },
                                    { "label": "班级", "value": root.textValue(ProfileService.profile.className, "未填写"), "icon": "qrc:/Resource/Icons/icon_class.svg" },
                                    { "label": "邮箱", "value": root.textValue(ProfileService.profile.email, "未绑定"), "icon": "qrc:/Resource/Icons/icon_email.svg" },
                                    { "label": "手机号", "value": root.textValue(ProfileService.profile.phone, "未绑定"), "icon": "qrc:/Resource/Icons/icon_phone.svg" }
                                ]

                                RowLayout {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 42
                                    spacing: 12

                                    Rectangle {
                                        Layout.preferredWidth: 34
                                        Layout.preferredHeight: 34
                                        radius: 10
                                        color: "#EEF3EFE6"
                                        Image {
                                            anchors.centerIn: parent
                                            width: 18
                                            height: 18
                                            source: modelData.icon
                                            fillMode: Image.PreserveAspectFit
                                            opacity: 0.75
                                        }
                                    }

                                    Text {
                                        Layout.preferredWidth: 72
                                        text: modelData.label
                                        color: "#788276"
                                        font.pixelSize: 12
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        Layout.minimumWidth: 0
                                        text: modelData.value
                                        color: "#435043"
                                        font.pixelSize: 13
                                        font.weight: Font.DemiBold
                                        elide: Text.ElideRight
                                    }
                                }
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 370
                        Layout.minimumWidth: 0
                        radius: 18
                        color: "#EFFFFDF7"
                        border.width: 1
                        border.color: "#D8D2C3"
                        clip: true

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 20
                            spacing: 12

                            RowLayout {
                                Layout.fillWidth: true

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: "近六个月阅读趋势"
                                        color: "#384238"
                                        font.pixelSize: 18
                                        font.weight: Font.Bold
                                    }
                                    Text {
                                        text: "按进入借阅流程的时间统计"
                                        color: "#8A9386"
                                        font.pixelSize: 11
                                    }
                                }

                                Item { Layout.fillWidth: true }

                                AppButton {
                                    text: "刷新"
                                    iconSource: "qrc:/Resource/Icons/icon_refresh.svg"
                                    hPadding: 14
                                    loading: ProfileService.busy
                                    backgroundColor: "#FFF8F4EA"
                                    pressedColor: "#E3ECD9"
                                    textColor: "#526947"
                                    borderColor: "#A6B89A"
                                    borderWidth: 1
                                    onClicked: ProfileService.refresh()
                                }
                            }

                            Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: "#E5DFD2" }

                            Item {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                Layout.minimumHeight: 220

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 8
                                    anchors.rightMargin: 8
                                    anchors.topMargin: 14
                                    anchors.bottomMargin: 4
                                    spacing: 10

                                    Repeater {
                                        model: ProfileService.monthlyTrend

                                        ColumnLayout {
                                            required property var modelData
                                            Layout.fillWidth: true
                                            Layout.fillHeight: true
                                            Layout.minimumWidth: 0
                                            spacing: 6

                                            Item {
                                                Layout.fillWidth: true
                                                Layout.fillHeight: true

                                                Rectangle {
                                                    anchors.bottom: parent.bottom
                                                    anchors.horizontalCenter: parent.horizontalCenter
                                                    width: Math.min(36, parent.width * 0.58)
                                                    height: Math.max(5, parent.height * Number(modelData.value || 0) / root.maxTrendValue())
                                                    radius: 7
                                                    color: "#718A63"
                                                }

                                                Text {
                                                    anchors.bottom: parent.bottom
                                                    anchors.bottomMargin: Math.max(9, parent.height * Number(modelData.value || 0) / root.maxTrendValue() + 6)
                                                    anchors.horizontalCenter: parent.horizontalCenter
                                                    text: Number(modelData.value || 0)
                                                    color: "#526947"
                                                    font.pixelSize: 11
                                                    font.weight: Font.Bold
                                                }
                                            }

                                            Text {
                                                Layout.alignment: Qt.AlignHCenter
                                                text: String(modelData.label || "")
                                                color: "#8A9386"
                                                font.pixelSize: 11
                                            }
                                        }
                                    }
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                StatusBadge {
                                    text: "已归还 " + root.textValue(ProfileService.readingSummary.returnedBorrows, "0")
                                    status: "success"
                                }
                                StatusBadge {
                                    text: "逾期 " + root.textValue(ProfileService.readingSummary.overdueBorrows, "0")
                                    status: Number(ProfileService.readingSummary.overdueBorrows || 0) > 0 ? "danger" : "neutral"
                                }
                                StatusBadge {
                                    text: "动态 " + root.textValue(ProfileService.readingSummary.communityPosts, "0")
                                    status: "neutral"
                                }
                                Item { Layout.fillWidth: true }
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: Math.max(178, recentColumn.implicitHeight + 40)
                    radius: 18
                    color: "#EFFFFDF7"
                    border.width: 1
                    border.color: "#D8D2C3"
                    clip: true

                    ColumnLayout {
                        id: recentColumn
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: 20
                        spacing: 10

                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "最近借阅记录"
                                color: "#384238"
                                font.pixelSize: 18
                                font.weight: Font.Bold
                            }
                            Item { Layout.fillWidth: true }
                            Text {
                                text: "最近 6 条"
                                color: "#8A9386"
                                font.pixelSize: 11
                            }
                        }

                        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: "#E5DFD2" }

                        Repeater {
                            model: ProfileService.recentBorrows

                            RowLayout {
                                required property var modelData
                                Layout.fillWidth: true
                                Layout.preferredHeight: 54
                                spacing: 12

                                Image {
                                    Layout.preferredWidth: 36
                                    Layout.preferredHeight: 46
                                    source: root.textValue(modelData.coverPath, "qrc:/Resource/Images/default_book_cover.png")
                                    fillMode: Image.PreserveAspectCrop
                                    asynchronous: true
                                    cache: true
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 0
                                    spacing: 2
                                    Text {
                                        Layout.fillWidth: true
                                        text: root.textValue(modelData.title, "未知图书")
                                        color: "#435043"
                                        font.pixelSize: 13
                                        font.weight: Font.DemiBold
                                        elide: Text.ElideRight
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: root.textValue(modelData.author, "未知作者")
                                        color: "#8A9386"
                                        font.pixelSize: 11
                                        elide: Text.ElideRight
                                    }
                                }

                                Text {
                                    Layout.preferredWidth: 118
                                    text: root.textValue(modelData.timeText, "--")
                                    color: "#8A9386"
                                    font.pixelSize: 11
                                    horizontalAlignment: Text.AlignRight
                                    elide: Text.ElideRight
                                }

                                StatusBadge {
                                    text: root.textValue(modelData.statusText, "未知")
                                    status: modelData.statusText === "已归还"
                                            ? "success"
                                            : (modelData.statusText === "已拒绝" ? "danger" : "neutral")
                                }
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 96
                            visible: !ProfileService.busy && ProfileService.recentBorrows.length === 0
                            spacing: 6

                            Image {
                                Layout.alignment: Qt.AlignHCenter
                                Layout.preferredWidth: 58
                                Layout.preferredHeight: 58
                                source: "qrc:/Resource/Icons/icon_my_borrows.svg"
                                fillMode: Image.PreserveAspectFit
                                opacity: 0.35
                            }
                            Text {
                                Layout.alignment: Qt.AlignHCenter
                                text: "暂时没有借阅记录"
                                color: "#8A9386"
                                font.pixelSize: 12
                            }
                        }
                    }
                }

                Item { Layout.preferredHeight: 1 }
            }
        }
    }

    BusyIndicator {
        anchors.centerIn: parent
        running: ProfileService.busy && Object.keys(ProfileService.profile).length === 0
        visible: running
    }

    ProfileEditDialog {
        id: editDialog
        onSaveRequested: function(name, className, email, phone, avatar) {
            ProfileService.updateProfile(name, className, email, phone, avatar)
        }
    }

    PasswordChangeDialog {
        id: passwordDialog
        onFeedback: function(message, kind) { root.feedback(message, kind) }
        onSubmitRequested: function(currentPassword, newPassword, confirmPassword, emailCode) {
            ProfileService.changePassword(currentPassword,
                                          newPassword,
                                          confirmPassword,
                                          emailCode)
        }
    }
}
