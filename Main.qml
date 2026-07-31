import QtQuick
import QtQuick.Controls
import QtQuick.Window

ApplicationWindow {
    id: window

    width: 1440
    height: 900
    minimumWidth: Math.round(1180 * Math.max(1.0, SettingsManager.interfaceScale))
    minimumHeight: Math.round(720 * Math.max(1.0, SettingsManager.interfaceScale))
    visible: true
    color: "#F3EFE4"
    title: "LibrAI Nexus - 智慧图书管理与阅读社区平台"

    Component.onCompleted: DatabaseManager.connectToDatabase()

    Loader {
        anchors.fill: parent
        sourceComponent: SessionManager.loggedIn ? shellComponent : authComponent
    }

    Component {
        id: authComponent
        AuthFlow { }
    }

    Component {
        id: shellComponent
        AppShell { }
    }
}
