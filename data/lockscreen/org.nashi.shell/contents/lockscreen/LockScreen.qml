// Écran de verrouillage Nashi : remplace celui de plasma-desktop, que
// KScreenLocker charge d'après PLASMA_DEFAULT_SHELL (voir startnashi).
// N'importe que QtQuick et org.kde.kscreenlocker (module de KScreenLocker) :
// ni Plasma ni NashiKit, que le greeter ne voit pas. Le fond vient de
// NWallpaper.qml, installé à côté de ce fichier.
//
// Propriétés lues par KScreenLocker : notification, viewVisible,
// clearPassword() et notificationRepeated(). Contexte fourni par le
// greeter : authenticator, config, kscreenlocker_userName/userImage.

import QtQuick
import QtQuick.Controls

Item {
    id: root

    property string notification
    signal clearPassword()
    signal notificationRepeated()
    property bool viewVisible: false

    implicitWidth: 800
    implicitHeight: 600

    readonly property color ink: "#e9e9f0"
    readonly property color muted: "#a6a8b9"
    readonly property color accent: "#b7a8ff"
    readonly property string fontFamily: "Ubuntu"

    property bool shown: false
    property bool busy: false

    // kscreenlocker ne charge pas les catalogues Nashi : français si
    // l'interface est en français, anglais sinon (même règle que les apps)
    readonly property bool french: (Qt.locale().uiLanguages[0] ?? "").startsWith("fr")

    // Fond Nashi (NWallpaper.qml, copié de kit/ à l'installation), ou
    // l'image choisie dans Réglages › Énergie › Verrouillage
    NWallpaper {
        anchors.fill: parent
    }

    Image {
        id: chosenImage
        anchors.fill: parent
        source: (typeof config !== "undefined" && config && config.wallpaperImage)
            ? "file://" + config.wallpaperImage : ""
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        visible: status === Image.Ready
    }

    Rectangle {
        anchors.fill: parent
        color: "#000000"
        opacity: root.shown ? 0.55 : 0.25
        Behavior on opacity { NumberAnimation { duration: 250 } }
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: root.shown ? Qt.ArrowCursor : Qt.BlankCursor
        onPressed: root.reveal()
        onPositionChanged: root.reveal()
    }

    function reveal() {
        if (!shown) {
            shown = true
            authenticator.startAuthenticating()
            password.forceActiveFocus()
        }
        hideTimer.restart()
    }

    Timer {
        id: hideTimer
        interval: 30000
        onTriggered: if (password.text.length === 0 && !root.busy) root.shown = false
    }

    Timer { // garde l'authentification active tant que l'interface est visible
        interval: 1000
        repeat: true
        running: root.shown && !authenticator.unlocked
        onTriggered: authenticator.startAuthenticating()
    }

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Escape) {
            root.shown = false
        } else {
            root.reveal()
        }
    }
    focus: true

    // Heure et date
    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        y: root.shown ? parent.height * 0.12 : parent.height * 0.34
        spacing: 6
        Behavior on y { NumberAnimation { duration: 300; easing.type: Easing.OutCubic } }

        Text {
            id: clockText
            anchors.horizontalCenter: parent.horizontalCenter
            font { family: root.fontFamily; pixelSize: 96; weight: Font.Light }
            color: root.ink
            text: Qt.formatTime(clock.now, "hh:mm")
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            font { family: root.fontFamily; pixelSize: 22 }
            color: root.muted
            text: Qt.locale().toString(clock.now, root.french ? "dddd d MMMM" : "dddd, MMMM d")
        }
    }

    QtObject {
        id: clock
        property date now: new Date()
    }
    Timer {
        interval: 1000
        repeat: true
        running: true
        onTriggered: clock.now = new Date()
    }

    // Carte du mot de passe
    Rectangle {
        id: card
        visible: opacity > 0
        opacity: root.shown ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: 200 } }
        anchors.horizontalCenter: parent.horizontalCenter
        y: parent.height * 0.5
        width: 340
        height: cardColumn.implicitHeight + 48
        radius: 22
        color: "#cc1c1d26"
        border.color: "#33ffffff"
        border.width: 1

        SequentialAnimation {
            id: shake
            PropertyAnimation { target: card; property: "anchors.horizontalCenterOffset"; to: -14; duration: 50 }
            PropertyAnimation { target: card; property: "anchors.horizontalCenterOffset"; to: 14; duration: 80 }
            PropertyAnimation { target: card; property: "anchors.horizontalCenterOffset"; to: -8; duration: 70 }
            PropertyAnimation { target: card; property: "anchors.horizontalCenterOffset"; to: 0; duration: 50 }
        }

        Column {
            id: cardColumn
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 24 }
            spacing: 14

            Rectangle {
                id: avatar
                anchors.horizontalCenter: parent.horizontalCenter
                width: 84; height: 84; radius: 42
                color: "#2a2b38"
                clip: true
                Image {
                    id: avatarImage
                    anchors.fill: parent
                    source: kscreenlocker_userImage ? "file://" + kscreenlocker_userImage : ""
                    fillMode: Image.PreserveAspectCrop
                    visible: status === Image.Ready
                }
                Text {
                    anchors.centerIn: parent
                    visible: !avatarImage.visible
                    text: (kscreenlocker_userName || "?").charAt(0).toUpperCase()
                    color: root.accent
                    font { family: root.fontFamily; pixelSize: 38; weight: Font.Medium }
                }
            }

            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: kscreenlocker_userName
                color: root.ink
                elide: Text.ElideRight
                font { family: root.fontFamily; pixelSize: 20; weight: Font.Medium }
            }

            TextField {
                id: password
                width: parent.width
                height: 44
                echoMode: TextInput.Password
                enabled: !root.busy
                placeholderText: root.french ? "Mot de passe" : "Password"
                placeholderTextColor: root.muted
                color: root.ink
                font { family: root.fontFamily; pixelSize: 16 }
                horizontalAlignment: TextInput.AlignHCenter
                leftPadding: 14; rightPadding: 14
                background: Rectangle {
                    radius: 14
                    color: "#26ffffff"
                    border.width: password.activeFocus ? 2 : 1
                    border.color: password.activeFocus ? root.accent : "#33ffffff"
                }
                onAccepted: root.submit()
                onTextChanged: hideTimer.restart()
            }

            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                visible: text.length > 0
                text: root.notification
                color: "#ffb5c7"
                font { family: root.fontFamily; pixelSize: 14 }
            }

            Rectangle {
                id: unlockButton
                width: parent.width
                height: 44
                radius: 14
                color: unlockArea.pressed ? Qt.darker(root.accent, 1.2) : root.accent
                opacity: root.busy ? 0.6 : 1
                Text {
                    anchors.centerIn: parent
                    text: root.busy ? (root.french ? "Vérification…" : "Checking…")
                                   : (root.french ? "Déverrouiller" : "Unlock")
                    color: "#21183d"
                    font { family: root.fontFamily; pixelSize: 16; weight: Font.Medium }
                }
                MouseArea {
                    id: unlockArea
                    anchors.fill: parent
                    enabled: !root.busy
                    onClicked: root.submit()
                }
            }
        }
    }

    function submit() {
        if (busy)
            return
        busy = true
        authenticator.respond(password.text)
    }

    function handleMessage(message) {
        if (!message)
            return
        if (!root.notification)
            root.notification = message
        else if (root.notification.indexOf(message) >= 0)
            root.notificationRepeated()
        else
            root.notification += "\n" + message
    }

    Timer {
        id: notificationTimer
        interval: 3000
        onTriggered: root.notification = ""
    }

    onClearPassword: {
        password.text = ""
        busy = false
        password.forceActiveFocus()
    }

    Connections {
        target: authenticator
        function onFailed(kind) {
            if (kind !== 0)
                return
            root.handleMessage(root.french ? "Mot de passe incorrect" : "Wrong password")
            root.clearPassword()
            authenticator.startAuthenticating()
            notificationTimer.restart()
            shake.start()
        }
        function onSucceeded() {
            authenticator.stopAuthenticating()
            Qt.quit()
        }
        function onInfoMessageChanged() { root.handleMessage(authenticator.infoMessage) }
        function onErrorMessageChanged() { root.handleMessage(authenticator.errorMessage) }
    }

    Component.onCompleted: {
        authenticator.startAuthenticating()
        password.forceActiveFocus()
    }
}
