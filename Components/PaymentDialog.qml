import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: root

    parent: Overlay.overlay
    width: Math.min(540, parent ? parent.width - 40 : 540)
    height: Math.min(690, parent ? parent.height - 40 : 690)
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    modal: true
    focus: true
    padding: 0
    closePolicy: Popup.NoAutoClose

    background: Rectangle {
        radius: 22
        color: "#FFFFFCF6"
        border.width: 1
        border.color: "#CFC8B8"
    }

    function syncVisibility() {
        if (ShopService.paymentVisible && !root.opened)
            root.open()
        else if (!ShopService.paymentVisible && root.opened)
            root.close()
    }

    Component.onCompleted: syncVisibility()

    Connections {
        target: ShopService
        function onPaymentChanged() {
            root.syncVisibility()
        }
    }

    Timer {
        interval: 2500
        repeat: true
        running: root.opened
                 && ShopService.paymentStatus === "pending"
                 && !ShopService.paymentBusy
        onTriggered: ShopService.queryPaymentStatus()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 22
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Rectangle {
                Layout.preferredWidth: 48
                Layout.preferredHeight: 48
                radius: 14
                color: ShopService.paymentChannel === "wechat" ? "#E6F4EA" : "#E5F0FC"

                Image {
                    anchors.centerIn: parent
                    width: 30
                    height: 30
                    source: ShopService.paymentChannel === "wechat"
                            ? "qrc:/Resource/Icons/icon_wechat.svg"
                            : "qrc:/Resource/Icons/icon_alipay.svg"
                    fillMode: Image.PreserveAspectFit
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text {
                    Layout.fillWidth: true
                    text: ShopService.paymentChannelLabel + "扫码支付"
                    color: "#354238"
                    font.pixelSize: 19
                    font.weight: Font.Bold
                }

                Text {
                    Layout.fillWidth: true
                    text: "订单号 " + ShopService.paymentOrderNo
                    color: "#7D877C"
                    font.pixelSize: 11
                    elide: Text.ElideRight
                }
            }

            AppButton {
                text: "稍后处理"
                backgroundColor: "#FFF8F4EA"
                pressedColor: "#E8E0D2"
                textColor: "#647062"
                borderColor: "#C9C1B2"
                borderWidth: 1
                onClicked: ShopService.hidePaymentDialog()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 64
            radius: 15
            color: ShopService.paymentStatus === "paid" ? "#E5F3E8"
                   : ShopService.paymentStatus === "failed" ? "#F8E8E5"
                   : "#F4EFE4"
            border.width: 1
            border.color: ShopService.paymentStatus === "paid" ? "#9FC9A8"
                          : ShopService.paymentStatus === "failed" ? "#D7A49B"
                          : "#D8D0BF"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                spacing: 12

                BusyIndicator {
                    Layout.preferredWidth: 30
                    Layout.preferredHeight: 30
                    running: ShopService.paymentBusy
                    visible: running
                }

                Text {
                    visible: !ShopService.paymentBusy
                    text: ShopService.paymentStatus === "paid" ? "✓"
                          : ShopService.paymentStatus === "failed" ? "!"
                          : ShopService.paymentStatus === "closed" ? "×"
                          : "⌛"
                    color: ShopService.paymentStatus === "paid" ? "#4E8A62"
                           : ShopService.paymentStatus === "failed" ? "#A34F45"
                           : "#A4773C"
                    font.pixelSize: 24
                    font.weight: Font.Bold
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1

                    Text {
                        Layout.fillWidth: true
                        text: ShopService.paymentBusy
                              ? "正在连接支付平台…"
                              : ShopService.paymentStatusText
                        color: "#3F4A40"
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                    }

                    Text {
                        Layout.fillWidth: true
                        text: ShopService.paymentExpiresAt.length > 0
                              ? "二维码有效期至 " + ShopService.paymentExpiresAt
                              : "支付结果由服务端验签确认"
                        color: "#7D877C"
                        font.pixelSize: 10
                        elide: Text.ElideRight
                    }
                }

                Text {
                    text: "¥" + ShopService.paymentAmount.toFixed(2)
                    color: "#A66038"
                    font.pixelSize: 23
                    font.weight: Font.Bold
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 340
            radius: 18
            color: "#FFFFFFFF"
            border.width: 1
            border.color: "#DDD5C6"
            clip: true

            ColumnLayout {
                anchors.centerIn: parent
                width: Math.min(340, parent.width - 40)
                spacing: 12
                visible: ShopService.paymentStatus === "pending"
                         || ShopService.paymentStatus === "creating"

                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: 292
                    Layout.preferredHeight: 292
                    radius: 14
                    color: "#FFFFFF"
                    border.width: 1
                    border.color: "#D8D2C3"

                    Image {
                        anchors.fill: parent
                        anchors.margins: 13
                        source: ShopService.paymentQrUrl
                        fillMode: Image.PreserveAspectFit
                        asynchronous: true
                        cache: false
                        visible: source.toString().length > 0
                    }

                    BusyIndicator {
                        anchors.centerIn: parent
                        running: ShopService.paymentBusy
                                 || ShopService.paymentQrUrl.length === 0
                        visible: running
                    }
                }

                Text {
                    Layout.fillWidth: true
                    text: ShopService.paymentChannel === "wechat"
                          ? "请使用微信扫一扫完成付款"
                          : "请使用支付宝扫一扫完成付款"
                    color: "#4E5A4E"
                    font.pixelSize: 13
                    horizontalAlignment: Text.AlignHCenter
                }
            }

            ColumnLayout {
                anchors.centerIn: parent
                width: Math.min(400, parent.width - 48)
                spacing: 14
                visible: ShopService.paymentStatus !== "pending"
                         && ShopService.paymentStatus !== "creating"

                Text {
                    Layout.fillWidth: true
                    text: ShopService.paymentStatus === "paid" ? "支付完成"
                          : ShopService.paymentStatus === "closed" ? "本次支付已关闭"
                          : ShopService.paymentStatus === "expired" ? "二维码已经过期"
                          : "支付暂时不可用"
                    color: ShopService.paymentStatus === "paid" ? "#4E8A62" : "#8A5A4D"
                    font.pixelSize: 25
                    font.weight: Font.Bold
                    horizontalAlignment: Text.AlignHCenter
                }

                Text {
                    Layout.fillWidth: true
                    text: ShopService.paymentError.length > 0
                          ? ShopService.paymentError
                          : ShopService.paymentStatus === "paid"
                            ? "订单已经由支付服务确认并更新为已支付。"
                            : "可以关闭窗口后重新选择支付方式。"
                    color: "#6F796E"
                    font.pixelSize: 12
                    wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignHCenter
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            AppButton {
                Layout.fillWidth: true
                visible: ShopService.paymentStatus === "pending"
                text: "关闭本次支付"
                enabled: !ShopService.paymentBusy
                backgroundColor: "#FFF4ECE8"
                pressedColor: "#F2D8D1"
                textColor: "#A34F45"
                borderColor: "#D8A49C"
                borderWidth: 1
                onClicked: ShopService.closePayment()
            }

            AppButton {
                Layout.fillWidth: true
                visible: ShopService.paymentStatus === "pending"
                         || ShopService.paymentStatus === "creating"
                text: "我已付款，立即查询"
                enabled: !ShopService.paymentBusy
                         && ShopService.paymentNo.length > 0
                loading: ShopService.paymentBusy
                backgroundColor: "#718A63"
                pressedColor: "#526947"
                textColor: "#FFFFFF"
                borderColor: "#526947"
                borderWidth: 1
                onClicked: ShopService.queryPaymentStatus()
            }

            AppButton {
                Layout.fillWidth: true
                visible: ShopService.paymentStatus !== "pending"
                         && ShopService.paymentStatus !== "creating"
                text: "完成"
                backgroundColor: "#718A63"
                pressedColor: "#526947"
                textColor: "#FFFFFF"
                borderColor: "#526947"
                borderWidth: 1
                onClicked: ShopService.hidePaymentDialog()
            }
        }
    }
}
