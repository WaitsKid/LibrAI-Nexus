import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtCharts

Item {
    id: root

    signal feedback(string message, string kind)

    readonly property color cardColor: "#F6FFFDF8"
    readonly property color borderColor: "#D9D3C6"
    readonly property color textColor: "#384238"
    readonly property color secondaryTextColor: "#7D877A"
    readonly property color primaryColor: "#718A63"
    readonly property color secondaryColor: "#B88139"
    readonly property color warningColor: "#C7893C"
    readonly property color dangerColor: "#C66A5E"
    readonly property color infoColor: "#5E8796"

    function numberValue(value) {
        const result = Number(value)
        return isNaN(result) ? 0 : result
    }

    function listValues(list, key) {
        const result = []
        if (!list)
            return result
        for (let index = 0; index < list.length; ++index)
            result.push(root.numberValue(list[index][key]))
        return result
    }

    function listLabels(list, key, maximumLength) {
        const result = []
        if (!list)
            return result
        for (let index = 0; index < list.length; ++index) {
            let label = String(list[index][key] === undefined ? "" : list[index][key])
            if (maximumLength > 0 && label.length > maximumLength)
                label = label.substring(0, maximumLength) + "…"
            result.push(label)
        }
        return result
    }

    function maxListValue(list, keys, minimumValue) {
        let maximum = minimumValue
        if (!list)
            return maximum
        for (let index = 0; index < list.length; ++index) {
            for (let keyIndex = 0; keyIndex < keys.length; ++keyIndex)
                maximum = Math.max(maximum, root.numberValue(list[index][keys[keyIndex]]))
        }
        return Math.max(minimumValue, Math.ceil(maximum * 1.2))
    }

    function refresh(days) {
        DataStatisticsService.refresh(days)
    }

    function rebuildDynamicCharts() {
        borrowLineSeries.clear()
        const borrowItems = DataStatisticsService.borrowTrend
        for (let index = 0; index < borrowItems.length; ++index)
            borrowLineSeries.append(index, root.numberValue(borrowItems[index].count))

        communityPostSeries.clear()
        communityCommentSeries.clear()
        communityLikeSeries.clear()
        const communityItems = DataStatisticsService.communityTrend
        for (let communityIndex = 0; communityIndex < communityItems.length; ++communityIndex) {
            communityPostSeries.append(communityIndex, root.numberValue(communityItems[communityIndex].posts))
            communityCommentSeries.append(communityIndex, root.numberValue(communityItems[communityIndex].comments))
            communityLikeSeries.append(communityIndex, root.numberValue(communityItems[communityIndex].likes))
        }

        statusPieSeries.clear()
        const statuses = DataStatisticsService.borrowStatusDistribution
        for (let statusIndex = 0; statusIndex < statuses.length; ++statusIndex) {
            const count = root.numberValue(statuses[statusIndex].count)
            if (count <= 0)
                continue
            const slice = statusPieSeries.append(String(statuses[statusIndex].name), count)
            if (slice) {
                slice.labelVisible = true
                slice.label = String(statuses[statusIndex].name) + " " + count
                slice.labelColor = root.textColor
                slice.borderWidth = 0
            }
        }
    }

    Component.onCompleted: root.refresh(7)

    Connections {
        target: DataStatisticsService

        function onStatisticsChanged() {
            Qt.callLater(root.rebuildDynamicCharts)
        }

        function onLoadFailed(message) {
            root.feedback(message, "error")
        }
    }

    ScrollView {
        id: pageScroll
        anchors.fill: parent
        anchors.margins: 20
        clip: true
        contentWidth: availableWidth

        ColumnLayout {
            width: pageScroll.availableWidth
            spacing: 16

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 92
                radius: 18
                color: root.cardColor
                border.width: 1
                border.color: root.borderColor

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 20
                    anchors.rightMargin: 20
                    spacing: 14

                    Rectangle {
                        Layout.preferredWidth: 50
                        Layout.preferredHeight: 50
                        radius: 15
                        color: "#E5EEDF"

                        Image {
                            anchors.centerIn: parent
                            width: 27
                            height: 27
                            source: "qrc:/Resource/Icons/icon_statistics.svg"
                            fillMode: Image.PreserveAspectFit
                            mipmap: true
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 3

                        Text {
                            Layout.fillWidth: true
                            text: "数据统计中心"
                            color: root.textColor
                            font.pixelSize: 20
                            font.weight: Font.Bold
                            elide: Text.ElideRight
                        }

                        Text {
                            Layout.fillWidth: true
                            text: "馆藏结构、借阅排行、逾期比例、借阅趋势与社区活跃度"
                            color: root.secondaryTextColor
                            font.pixelSize: 12
                            elide: Text.ElideRight
                        }
                    }

                    Rectangle {
                        Layout.preferredWidth: 220
                        Layout.preferredHeight: 42
                        radius: 12
                        color: "#EEF3E9"
                        border.width: 1
                        border.color: "#D4DDCD"

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 4
                            spacing: 4

                            Button {
                                id: sevenDayButton
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                text: "近 7 日"
                                flat: true
                                onClicked: root.refresh(7)
                                contentItem: Text {
                                    text: sevenDayButton.text
                                    color: DataStatisticsService.selectedDays === 7 ? "#FFFFFF" : root.textColor
                                    font.pixelSize: 13
                                    font.weight: Font.DemiBold
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle {
                                    radius: 9
                                    color: DataStatisticsService.selectedDays === 7 ? root.primaryColor : "transparent"
                                }
                            }

                            Button {
                                id: thirtyDayButton
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                text: "近 30 日"
                                flat: true
                                onClicked: root.refresh(30)
                                contentItem: Text {
                                    text: thirtyDayButton.text
                                    color: DataStatisticsService.selectedDays === 30 ? "#FFFFFF" : root.textColor
                                    font.pixelSize: 13
                                    font.weight: Font.DemiBold
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle {
                                    radius: 9
                                    color: DataStatisticsService.selectedDays === 30 ? root.primaryColor : "transparent"
                                }
                            }
                        }
                    }

                    AppButton {
                        text: "刷新数据"
                        iconSource: "qrc:/Resource/Icons/icon_refresh.svg"
                        loading: DataStatisticsService.busy
                        onClicked: root.refresh(DataStatisticsService.selectedDays)
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: width >= 1180 ? 6 : width >= 760 ? 3 : 2
                columnSpacing: 12
                rowSpacing: 12

                Repeater {
                    model: [
                        {
                            "title": "馆藏总量",
                            "value": String(root.numberValue(DataStatisticsService.summary.totalInventory)),
                            "subtitle": root.numberValue(DataStatisticsService.summary.bookTypes) + " 种图书",
                            "icon": "qrc:/Resource/Icons/icon_books.svg",
                            "accent": root.primaryColor
                        },
                        {
                            "title": "当前借出",
                            "value": String(root.numberValue(DataStatisticsService.summary.activeBorrows)),
                            "subtitle": "可借 " + root.numberValue(DataStatisticsService.summary.availableInventory) + " 册",
                            "icon": "qrc:/Resource/Icons/icon_borrow.svg",
                            "accent": root.infoColor
                        },
                        {
                            "title": "当前逾期",
                            "value": String(root.numberValue(DataStatisticsService.summary.overdueBorrows)),
                            "subtitle": root.numberValue(DataStatisticsService.summary.overdueRatio).toFixed(1) + "% 逾期比例",
                            "icon": "qrc:/Resource/Icons/icon_warning.svg",
                            "accent": root.dangerColor
                        },
                        {
                            "title": "周期借阅",
                            "value": String(root.numberValue(DataStatisticsService.summary.periodBorrowCount)),
                            "subtitle": "最近 " + DataStatisticsService.selectedDays + " 日批准借阅",
                            "icon": "qrc:/Resource/Icons/icon_chart_line.svg",
                            "accent": root.secondaryColor
                        },
                        {
                            "title": "注册读者",
                            "value": String(root.numberValue(DataStatisticsService.summary.readerCount)),
                            "subtitle": "累计 " + root.numberValue(DataStatisticsService.summary.totalBorrowRecords) + " 条借阅记录",
                            "icon": "qrc:/Resource/Icons/icon_user_manage.svg",
                            "accent": "#7B729B"
                        },
                        {
                            "title": "社区互动",
                            "value": String(root.numberValue(DataStatisticsService.summary.periodCommunityActivity)),
                            "subtitle": "最近 " + DataStatisticsService.selectedDays + " 日动态、评论和点赞",
                            "icon": "qrc:/Resource/Icons/icon_community.svg",
                            "accent": "#A16F77"
                        }
                    ]

                    StatCard {
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredHeight: 118
                        title: modelData.title
                        value: modelData.value
                        subtitle: modelData.subtitle
                        iconSource: modelData.icon
                        accentColor: modelData.accent
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: width >= 1080 ? 2 : 1
                columnSpacing: 16
                rowSpacing: 16

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 370
                    radius: 18
                    color: root.cardColor
                    border.width: 1
                    border.color: root.borderColor
                    clip: true

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 8

                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "分类馆藏数量"
                                color: root.textColor
                                font.pixelSize: 16
                                font.weight: Font.Bold
                            }
                            Item { Layout.fillWidth: true }
                            Text {
                                text: "最多显示 10 个分类"
                                color: root.secondaryTextColor
                                font.pixelSize: 11
                            }
                        }

                        ChartView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            antialiasing: true
                            animationOptions: SettingsManager.animationsEnabled ? ChartView.SeriesAnimations : ChartView.NoAnimation
                            backgroundColor: "transparent"
                            plotAreaColor: "transparent"
                            legend.alignment: Qt.AlignBottom
                            legend.labelColor: root.secondaryTextColor
                            titleColor: root.textColor
                            dropShadowEnabled: false

                            BarSeries {
                                axisX: BarCategoryAxis {
                                    categories: root.listLabels(DataStatisticsService.categoryInventory, "name", 7)
                                    labelsColor: root.secondaryTextColor
                                    labelsAngle: DataStatisticsService.categoryInventory.length > 6 ? -30 : 0
                                    gridVisible: false
                                }
                                axisY: ValueAxis {
                                    min: 0
                                    max: root.maxListValue(DataStatisticsService.categoryInventory,
                                                           ["totalCount", "availableCount"], 5)
                                    tickCount: 6
                                    labelFormat: "%.0f"
                                    labelsColor: root.secondaryTextColor
                                    gridLineColor: "#E8E3D8"
                                    titleText: "册数"
                                    titleVisible: true
                                }

                                BarSet {
                                    label: "馆藏总量"
                                    color: root.primaryColor
                                    values: root.listValues(DataStatisticsService.categoryInventory, "totalCount")
                                }

                                BarSet {
                                    label: "可借数量"
                                    color: "#A7B995"
                                    values: root.listValues(DataStatisticsService.categoryInventory, "availableCount")
                                }
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 370
                    radius: 18
                    color: root.cardColor
                    border.width: 1
                    border.color: root.borderColor
                    clip: true

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 8

                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "借阅状态与逾期比例"
                                color: root.textColor
                                font.pixelSize: 16
                                font.weight: Font.Bold
                            }
                            Item { Layout.fillWidth: true }
                            StatusBadge {
                                text: root.numberValue(DataStatisticsService.summary.overdueRatio).toFixed(1) + "% 逾期"
                                status: root.numberValue(DataStatisticsService.summary.overdueRatio) > 20 ? "danger"
                                                                                                       : root.numberValue(DataStatisticsService.summary.overdueRatio) > 0 ? "warning" : "success"
                            }
                        }

                        ChartView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            antialiasing: true
                            animationOptions: SettingsManager.animationsEnabled ? ChartView.SeriesAnimations : ChartView.NoAnimation
                            backgroundColor: "transparent"
                            plotAreaColor: "transparent"
                            legend.alignment: Qt.AlignBottom
                            legend.labelColor: root.secondaryTextColor
                            dropShadowEnabled: false

                            PieSeries {
                                id: statusPieSeries
                                size: 0.78
                                holeSize: 0.34
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 370
                    radius: 18
                    color: root.cardColor
                    border.width: 1
                    border.color: root.borderColor
                    clip: true

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 8

                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "最近 " + DataStatisticsService.selectedDays + " 日借阅趋势"
                                color: root.textColor
                                font.pixelSize: 16
                                font.weight: Font.Bold
                            }
                            Item { Layout.fillWidth: true }
                            Text {
                                text: "按批准借阅时间统计"
                                color: root.secondaryTextColor
                                font.pixelSize: 11
                            }
                        }

                        ChartView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            antialiasing: true
                            animationOptions: SettingsManager.animationsEnabled ? ChartView.SeriesAnimations : ChartView.NoAnimation
                            backgroundColor: "transparent"
                            plotAreaColor: "transparent"
                            legend.visible: false
                            dropShadowEnabled: false

                            LineSeries {
                                id: borrowLineSeries
                                name: "借阅次数"
                                color: root.primaryColor
                                width: 3
                                pointsVisible: true
                                pointLabelsVisible: DataStatisticsService.selectedDays === 7
                                pointLabelsFormat: "@yPoint"
                                pointLabelsColor: root.primaryColor
                                axisX: BarCategoryAxis {
                                    categories: root.listLabels(DataStatisticsService.borrowTrend, "label", 0)
                                    labelsColor: root.secondaryTextColor
                                    labelsAngle: DataStatisticsService.selectedDays === 30 ? -65 : 0
                                    gridVisible: false
                                }
                                axisY: ValueAxis {
                                    min: 0
                                    max: root.maxListValue(DataStatisticsService.borrowTrend, ["count"], 4)
                                    tickCount: 5
                                    labelFormat: "%.0f"
                                    labelsColor: root.secondaryTextColor
                                    gridLineColor: "#E8E3D8"
                                }
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 370
                    radius: 18
                    color: root.cardColor
                    border.width: 1
                    border.color: root.borderColor
                    clip: true

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 8

                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "最近 " + DataStatisticsService.selectedDays + " 日社区活跃度"
                                color: root.textColor
                                font.pixelSize: 16
                                font.weight: Font.Bold
                            }
                            Item { Layout.fillWidth: true }
                            Text {
                                text: "动态、评论与点赞"
                                color: root.secondaryTextColor
                                font.pixelSize: 11
                            }
                        }

                        ChartView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            antialiasing: true
                            animationOptions: SettingsManager.animationsEnabled ? ChartView.SeriesAnimations : ChartView.NoAnimation
                            backgroundColor: "transparent"
                            plotAreaColor: "transparent"
                            legend.alignment: Qt.AlignBottom
                            legend.labelColor: root.secondaryTextColor
                            dropShadowEnabled: false

                            BarCategoryAxis {
                                id: communityAxisX
                                categories: root.listLabels(DataStatisticsService.communityTrend, "label", 0)
                                labelsColor: root.secondaryTextColor
                                labelsAngle: DataStatisticsService.selectedDays === 30 ? -65 : 0
                                gridVisible: false
                            }

                            ValueAxis {
                                id: communityAxisY
                                min: 0
                                max: root.maxListValue(DataStatisticsService.communityTrend,
                                                       ["posts", "comments", "likes"], 4)
                                tickCount: 5
                                labelFormat: "%.0f"
                                labelsColor: root.secondaryTextColor
                                gridLineColor: "#E8E3D8"
                            }

                            LineSeries {
                                id: communityPostSeries
                                name: "动态"
                                color: root.primaryColor
                                width: 2.5
                                pointsVisible: true
                                axisX: communityAxisX
                                axisY: communityAxisY
                            }

                            LineSeries {
                                id: communityCommentSeries
                                name: "评论"
                                color: root.secondaryColor
                                width: 2.5
                                pointsVisible: true
                                axisX: communityAxisX
                                axisY: communityAxisY
                            }

                            LineSeries {
                                id: communityLikeSeries
                                name: "点赞"
                                color: "#A16F77"
                                width: 2.5
                                pointsVisible: true
                                axisX: communityAxisX
                                axisY: communityAxisY
                            }
                        }
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: width >= 1080 ? 2 : 1
                columnSpacing: 16
                rowSpacing: 16

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 430
                    radius: 18
                    color: root.cardColor
                    border.width: 1
                    border.color: root.borderColor
                    clip: true

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 18
                        spacing: 10

                        RowLayout {
                            Layout.fillWidth: true
                            Image {
                                Layout.preferredWidth: 22
                                Layout.preferredHeight: 22
                                source: "qrc:/Resource/Icons/icon_ranking.svg"
                                fillMode: Image.PreserveAspectFit
                            }
                            Text {
                                text: "热门图书排行"
                                color: root.textColor
                                font.pixelSize: 16
                                font.weight: Font.Bold
                            }
                            Item { Layout.fillWidth: true }
                            Text {
                                text: "按累计借阅次数"
                                color: root.secondaryTextColor
                                font.pixelSize: 11
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 34
                            radius: 8
                            color: "#EEF3E9"

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                Text { Layout.preferredWidth: 38; text: "排名"; color: root.secondaryTextColor; font.pixelSize: 11 }
                                Text { Layout.fillWidth: true; text: "图书"; color: root.secondaryTextColor; font.pixelSize: 11 }
                                Text { Layout.preferredWidth: 70; text: "分类"; color: root.secondaryTextColor; font.pixelSize: 11; horizontalAlignment: Text.AlignHCenter }
                                Text { Layout.preferredWidth: 58; text: "借阅"; color: root.secondaryTextColor; font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                            }
                        }

                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            spacing: 6
                            model: DataStatisticsService.bookRanking

                            delegate: Rectangle {
                                required property var modelData
                                required property int index
                                width: ListView.view.width
                                height: 40
                                radius: 9
                                color: index % 2 === 0 ? "#72FFFFFF" : "#40F0EBDD"

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 10
                                    anchors.rightMargin: 10
                                    spacing: 8

                                    Rectangle {
                                        Layout.preferredWidth: 28
                                        Layout.preferredHeight: 28
                                        radius: 9
                                        color: modelData.rank <= 3 ? "#EAD8B9" : "#E7ECE2"
                                        Text {
                                            anchors.centerIn: parent
                                            text: modelData.rank
                                            color: modelData.rank <= 3 ? "#9B6B26" : root.secondaryTextColor
                                            font.pixelSize: 12
                                            font.weight: Font.Bold
                                        }
                                    }

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        Layout.minimumWidth: 0
                                        spacing: 0
                                        Text {
                                            Layout.fillWidth: true
                                            text: modelData.title
                                            color: root.textColor
                                            font.pixelSize: 12
                                            font.weight: Font.DemiBold
                                            elide: Text.ElideRight
                                        }
                                        Text {
                                            Layout.fillWidth: true
                                            text: modelData.author
                                            color: root.secondaryTextColor
                                            font.pixelSize: 10
                                            elide: Text.ElideRight
                                        }
                                    }

                                    Text {
                                        Layout.preferredWidth: 70
                                        text: modelData.category
                                        color: root.secondaryTextColor
                                        font.pixelSize: 11
                                        horizontalAlignment: Text.AlignHCenter
                                        elide: Text.ElideRight
                                    }

                                    Text {
                                        Layout.preferredWidth: 58
                                        text: modelData.borrowCount + " 次"
                                        color: root.primaryColor
                                        font.pixelSize: 12
                                        font.weight: Font.Bold
                                        horizontalAlignment: Text.AlignRight
                                    }
                                }
                            }
                        }

                        Text {
                            Layout.alignment: Qt.AlignHCenter
                            visible: DataStatisticsService.bookRanking.length === 0 && !DataStatisticsService.busy
                            text: "暂无图书借阅排行数据"
                            color: root.secondaryTextColor
                            font.pixelSize: 12
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 430
                    radius: 18
                    color: root.cardColor
                    border.width: 1
                    border.color: root.borderColor
                    clip: true

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 18
                        spacing: 10

                        RowLayout {
                            Layout.fillWidth: true
                            Image {
                                Layout.preferredWidth: 22
                                Layout.preferredHeight: 22
                                source: "qrc:/Resource/Icons/icon_user_manage.svg"
                                fillMode: Image.PreserveAspectFit
                            }
                            Text {
                                text: "用户借阅排行"
                                color: root.textColor
                                font.pixelSize: 16
                                font.weight: Font.Bold
                            }
                            Item { Layout.fillWidth: true }
                            Text {
                                text: "借阅中与已归还记录"
                                color: root.secondaryTextColor
                                font.pixelSize: 11
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 34
                            radius: 8
                            color: "#EEF3E9"

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                Text { Layout.preferredWidth: 38; text: "排名"; color: root.secondaryTextColor; font.pixelSize: 11 }
                                Text { Layout.fillWidth: true; text: "读者"; color: root.secondaryTextColor; font.pixelSize: 11 }
                                Text { Layout.preferredWidth: 60; text: "归还"; color: root.secondaryTextColor; font.pixelSize: 11; horizontalAlignment: Text.AlignHCenter }
                                Text { Layout.preferredWidth: 60; text: "逾期"; color: root.secondaryTextColor; font.pixelSize: 11; horizontalAlignment: Text.AlignHCenter }
                                Text { Layout.preferredWidth: 58; text: "借阅"; color: root.secondaryTextColor; font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                            }
                        }

                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            spacing: 6
                            model: DataStatisticsService.userRanking

                            delegate: Rectangle {
                                required property var modelData
                                required property int index
                                width: ListView.view.width
                                height: 40
                                radius: 9
                                color: index % 2 === 0 ? "#72FFFFFF" : "#40F0EBDD"

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 10
                                    anchors.rightMargin: 10
                                    spacing: 8

                                    Rectangle {
                                        Layout.preferredWidth: 28
                                        Layout.preferredHeight: 28
                                        radius: 9
                                        color: modelData.rank <= 3 ? "#EAD8B9" : "#E7ECE2"
                                        Text {
                                            anchors.centerIn: parent
                                            text: modelData.rank
                                            color: modelData.rank <= 3 ? "#9B6B26" : root.secondaryTextColor
                                            font.pixelSize: 12
                                            font.weight: Font.Bold
                                        }
                                    }

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        Layout.minimumWidth: 0
                                        spacing: 0
                                        Text {
                                            Layout.fillWidth: true
                                            text: modelData.name
                                            color: root.textColor
                                            font.pixelSize: 12
                                            font.weight: Font.DemiBold
                                            elide: Text.ElideRight
                                        }
                                        Text {
                                            Layout.fillWidth: true
                                            text: modelData.account + (modelData.className ? " · " + modelData.className : "")
                                            color: root.secondaryTextColor
                                            font.pixelSize: 10
                                            elide: Text.ElideRight
                                        }
                                    }

                                    Text {
                                        Layout.preferredWidth: 60
                                        text: modelData.returnedCount
                                        color: root.secondaryTextColor
                                        font.pixelSize: 12
                                        horizontalAlignment: Text.AlignHCenter
                                    }

                                    Text {
                                        Layout.preferredWidth: 60
                                        text: modelData.overdueCount
                                        color: modelData.overdueCount > 0 ? root.dangerColor : root.secondaryTextColor
                                        font.pixelSize: 12
                                        font.weight: modelData.overdueCount > 0 ? Font.Bold : Font.Normal
                                        horizontalAlignment: Text.AlignHCenter
                                    }

                                    Text {
                                        Layout.preferredWidth: 58
                                        text: modelData.borrowCount + " 次"
                                        color: root.primaryColor
                                        font.pixelSize: 12
                                        font.weight: Font.Bold
                                        horizontalAlignment: Text.AlignRight
                                    }
                                }
                            }
                        }

                        Text {
                            Layout.alignment: Qt.AlignHCenter
                            visible: DataStatisticsService.userRanking.length === 0 && !DataStatisticsService.busy
                            text: "暂无用户借阅排行数据"
                            color: root.secondaryTextColor
                            font.pixelSize: 12
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.bottomMargin: 8

                Text {
                    Layout.fillWidth: true
                    text: DataStatisticsService.lastUpdatedText.length > 0
                          ? "数据更新时间：" + DataStatisticsService.lastUpdatedText
                          : "数据尚未刷新"
                    color: root.secondaryTextColor
                    font.pixelSize: 11
                    elide: Text.ElideRight
                }

                Text {
                    visible: DataStatisticsService.lastError.length > 0
                    text: DataStatisticsService.lastError
                    color: root.dangerColor
                    font.pixelSize: 11
                    elide: Text.ElideRight
                    Layout.maximumWidth: 480
                }
            }
        }
    }
}
