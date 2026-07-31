import QtQuick
import QtQuick.Controls

Item {
    id: root

    property string currentPage: "login"

    Loader {
        id: pageLoader
        anchors.fill: parent
        sourceComponent: root.currentPage === "register" ? registerComponent : loginComponent

        Behavior on opacity {
            NumberAnimation { duration: SettingsManager.animationsEnabled ? 140 : 0 }
        }
    }

    Component {
        id: loginComponent
        LoginPage {
            onNavigateToRegister: root.currentPage = "register"
            onFeedback: function(message, kind) {
                toast.show(message, kind)
            }
        }
    }

    Component {
        id: registerComponent
        RegisterPage {
            onNavigateToLogin: root.currentPage = "login"
            onFeedback: function(message, kind) {
                toast.show(message, kind)
            }
        }
    }

    Connections {
        target: AuthService

        function onLoginFailed(message) {
            toast.show(message, "danger")
        }

        function onRegistrationFailed(message) {
            toast.show(message, "danger")
        }

        function onRegistrationSucceeded() {
            toast.show("注册成功，请使用新账号登录。", "success")
            root.currentPage = "login"
        }
    }

    ToastMessage {
        id: toast
    }
}
