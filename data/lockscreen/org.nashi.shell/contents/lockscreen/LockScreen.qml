// Écran de verrouillage Nashi : remplace celui de plasma-desktop, que
// KScreenLocker charge d'après PLASMA_DEFAULT_SHELL (voir startnashi).
// N'importe que QtQuick et org.kde.kscreenlocker (module de KScreenLocker) :
// ni Plasma ni NashiKit, que le greeter ne voit pas. NWallpaper.qml,
// NIcon.qml et les icônes sont installés à côté de ce fichier.
//
// Mise en page de la maquette « Nashi Lock » : marque et boutons en haut,
// heure et carte au centre. La carte montre d'abord « Déverrouiller », puis
// le mot de passe.
//
// Propriétés lues par KScreenLocker : notification, viewVisible,
// clearPassword() et notificationRepeated(). Contexte fourni par le
// greeter : authenticator, config, kscreenlocker_userName/userImage.

import QtQuick
import QtQuick.Controls.Basic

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

    // false : seulement le bouton « Déverrouiller »
    property bool shown: false
    property bool busy: false
    property bool contrast: false
    property bool largeText: false
    readonly property real textScale: largeText ? 1.2 : 1
    readonly property bool compact: height < 720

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
        visible: chosenImage.visible || root.contrast
        color: "#000000"
        opacity: root.contrast ? 0.6 : 0.25
    }

    MouseArea {
        anchors.fill: parent
        onPressed: {
            menu.visible = false
            if (root.shown)
                password.forceActiveFocus()
        }
    }

    function reveal() {
        if (!shown) {
            shown = true
            authenticator.startAuthenticating()
        }
        password.forceActiveFocus()
        hideTimer.restart()
    }

    Timer {
        id: hideTimer
        interval: 30000
        onTriggered: if (password.text.length === 0 && !root.busy) root.rest()
    }

    function rest() {
        shown = false
        password.revealed = false
        password.text = ""
        wakeButton.forceActiveFocus()
    }

    Timer { // garde l'authentification active tant que le champ est visible
        interval: 1000
        repeat: true
        running: root.shown && !authenticator.unlocked
        onTriggered: authenticator.startAuthenticating()
    }

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Escape) {
            if (menu.visible)
                menu.visible = false
            else
                root.rest()
        } else if (!root.shown && event.text.length > 0) {
            // Taper directement son mot de passe : le premier caractère compte
            root.reveal()
            if (event.text >= " " && event.text !== "\u007f")
                password.insert(password.length, event.text)
            event.accepted = true
        }
    }
    focus: true

    // Marque
    Row {
        x: 32
        y: 32
        spacing: 10

        Rectangle {
            width: 40
            height: 40
            radius: 15
            color: "#24ffffff"
            Text {
                anchors.centerIn: parent
                text: "N"
                color: "#ffffff"
                font { family: root.fontFamily; pixelSize: 24; weight: Font.Bold }
            }
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: "Nashi OS"
            color: "#ffffff"
            font { family: root.fontFamily; pixelSize: 18; weight: Font.DemiBold }
        }
    }

    // Réseau et alimentation : seulement si le module a pu être chargé
    Loader {
        id: system
        source: "LockSystemLoader.qml"
    }

    function openMenu(kind) {
        if (menu.visible && menu.kind === kind) {
            menu.visible = false
            return
        }
        if (kind === "network")
            system.item.refreshWifi()
        menu.kind = kind
        menu.visible = true
    }

    Row {
        id: tools
        anchors { top: parent.top; right: parent.right; margins: 32 }
        spacing: 8

        LockButton {
            visible: system.item !== null && system.item.wifiAvailable
            width: 42
            height: 42
            iconOnly: true
            iconName: system.item && system.item.wifiEnabled
                ? "network-wireless-symbolic" : "network-offline-symbolic"
            label: root.french ? "Réseau" : "Network"
            onClicked: root.openMenu("network")
        }
        LockButton {
            width: 42
            height: 42
            iconOnly: true
            iconName: "preferences-desktop-accessibility-symbolic"
            label: root.french ? "Accessibilité" : "Accessibility"
            onClicked: root.openMenu("access")
        }
        LockButton {
            visible: system.item !== null
            width: 42
            height: 42
            iconOnly: true
            iconName: "system-shutdown-symbolic"
            label: root.french ? "Alimentation" : "Power"
            onClicked: root.openMenu("power")
        }
    }

    // Heure, date et carte
    Column {
        anchors.centerIn: parent
        spacing: root.compact ? 6 : 10

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            font { family: root.fontFamily; pixelSize: root.compact ? 52 : 72; weight: Font.Light }
            color: "#ffffff"
            text: Qt.formatTime(clock.now, "HH:mm")
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            readonly property string day:
                Qt.locale().toString(clock.now, root.french ? "dddd d MMMM" : "dddd, MMMM d")
            font { family: root.fontFamily; pixelSize: 18 }
            color: "#f0edf8"
            text: day.charAt(0).toUpperCase() + day.slice(1)
            bottomPadding: root.compact ? 4 : 12
        }

        Rectangle {
            id: card
            anchors.horizontalCenter: parent.horizontalCenter
            width: 350
            height: cardColumn.implicitHeight + 2 * cardColumn.y
            radius: 30
            color: root.contrast ? "#111111" : "#9c20212b"
            border.color: root.contrast ? "#ffffff" : "#25ffffff"
            transform: Translate { id: nudge }

            SequentialAnimation {
                id: shake
                PropertyAnimation { target: nudge; property: "x"; to: -14; duration: 50 }
                PropertyAnimation { target: nudge; property: "x"; to: 14; duration: 80 }
                PropertyAnimation { target: nudge; property: "x"; to: -8; duration: 70 }
                PropertyAnimation { target: nudge; property: "x"; to: 0; duration: 50 }
            }

            Column {
                id: cardColumn
                x: 24
                y: root.compact ? 16 : 24
                width: parent.width - 48
                spacing: 10

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: !root.compact
                    width: 68
                    height: 68
                    radius: 25
                    color: "#4f4a6e"
                    clip: true
                    NIcon {
                        objectName: "avatarIcon"
                        anchors.centerIn: parent
                        visible: !avatarImage.visible
                        name: "user-identity-symbolic"
                        tint: root.accent
                        size: 36
                    }
                    Image {
                        id: avatarImage
                        anchors.fill: parent
                        source: kscreenlocker_userImage ? "file://" + kscreenlocker_userImage : ""
                        fillMode: Image.PreserveAspectCrop
                        visible: status === Image.Ready
                    }
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    text: root.french ? "Session verrouillée" : "Session locked"
                    color: "#ffffff"
                    font { family: root.fontFamily; pixelSize: 23 * root.textScale; weight: Font.DemiBold }
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    textFormat: Text.PlainText
                    text: kscreenlocker_userName + (root.french
                        ? " · Votre session est conservée." : " · Your session is kept.")
                    color: "#d2cfdf"
                    font { family: root.fontFamily; pixelSize: 13 * root.textScale }
                }

                LockButton {
                    id: wakeButton
                    objectName: "wakeButton"
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: !root.shown
                    label: root.french ? "Déverrouiller →" : "Unlock →"
                    onClicked: root.reveal()
                }

                TextField {
                    id: password
                    objectName: "password"

                    property bool revealed: false

                    visible: root.shown
                    width: parent.width
                    height: 44
                    echoMode: revealed ? TextInput.Normal : TextInput.Password
                    inputMethodHints: Qt.ImhSensitiveData | Qt.ImhNoPredictiveText
                    enabled: !root.busy
                    placeholderText: root.french ? "Mot de passe" : "Password"
                    placeholderTextColor: "#b8b4c7"
                    color: "#ffffff"
                    selectionColor: root.accent
                    selectedTextColor: "#21183d"
                    font { family: root.fontFamily; pixelSize: 14 * root.textScale }
                    leftPadding: 12
                    rightPadding: 48
                    background: Rectangle {
                        radius: 17
                        color: "#383747"
                        border.width: password.activeFocus ? 2 : 1
                        border.color: password.activeFocus ? root.accent : "#15ffffff"
                    }
                    onAccepted: root.submit()
                    onTextChanged: hideTimer.restart()

                    LockButton {
                        anchors { right: parent.right; rightMargin: 4; verticalCenter: parent.verticalCenter }
                        width: 36
                        height: 36
                        color: password.revealed ? "#40b7a8ff" : "transparent"
                        iconOnly: true
                        glyph: "◉"
                        label: root.french ? "Afficher ou masquer le mot de passe"
                                           : "Show or hide the password"
                        onClicked: password.revealed = !password.revealed
                    }
                }

                LockButton {
                    objectName: "unlockButton"
                    visible: root.shown
                    width: parent.width
                    primary: true
                    enabled: !root.busy
                    label: root.busy ? (root.french ? "Vérification…" : "Checking…")
                                     : (root.french ? "Déverrouiller →" : "Unlock →")
                    onClicked: root.submit()
                }

                Text {
                    objectName: "notice"
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    textFormat: Text.PlainText
                    visible: text.length > 0
                    text: root.notification
                    color: "#ffb8c5"
                    font { family: root.fontFamily; pixelSize: 13 * root.textScale }
                }
            }
        }
    }

    Text {
        anchors { right: parent.right; bottom: parent.bottom; margins: 32 }
        text: "Nashi Lock"
        color: "#e0dbea"
        font { family: root.fontFamily; pixelSize: 12 }
    }

    // Panneau des boutons du haut
    Rectangle {
        id: menu

        property string kind: ""
        readonly property var entries: {
            const fr = root.french
            if (kind === "network" && system.item)
                return [{ id: "wifi", text: system.item.wifiEnabled
                    ? (fr ? "Wi-Fi activé · Désactiver" : "Wi-Fi on · Turn off")
                    : (fr ? "Wi-Fi désactivé · Activer" : "Wi-Fi off · Turn on") }]
            if (kind === "access")
                return [
                    { id: "contrast", text: fr ? "Contraste renforcé" : "High contrast" },
                    { id: "large", text: fr ? "Texte agrandi" : "Larger text" }
                ]
            if (kind === "power" && system.item) {
                const list = []
                if (system.item.canSuspend)
                    list.push({ id: "suspend", text: fr ? "Mettre en veille" : "Suspend" })
                if (system.item.canReboot)
                    list.push({ id: "reboot", text: fr ? "Redémarrer" : "Restart" })
                if (system.item.canPowerOff)
                    list.push({ id: "poweroff", text: fr ? "Éteindre" : "Shut down" })
                return list
            }
            return []
        }

        function run(id) {
            if (id === "wifi")
                system.item.wifiEnabled = !system.item.wifiEnabled
            else if (id === "contrast")
                root.contrast = !root.contrast
            else if (id === "large")
                root.largeText = !root.largeText
            else {
                visible = false
                if (id === "suspend")
                    system.item.suspend()
                else if (id === "reboot")
                    system.item.reboot()
                else if (id === "poweroff")
                    system.item.powerOff()
            }
        }

        visible: false
        anchors { top: tools.bottom; right: tools.right; topMargin: 8 }
        width: 270
        height: menuColumn.implicitHeight + 24
        radius: 22
        color: "#252535"
        border.color: "#22ffffff"

        Column {
            id: menuColumn
            x: 12
            y: 12
            width: parent.width - 24
            spacing: 6

            Repeater {
                model: menu.entries
                LockButton {
                    required property var modelData
                    width: menuColumn.width
                    label: modelData.text
                    onClicked: menu.run(modelData.id)
                }
            }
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
        if (shown)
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
        wakeButton.forceActiveFocus()
    }
}
