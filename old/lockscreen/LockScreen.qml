// Écran de verrouillage Nashi : remplace celui de plasma-desktop, que
// KScreenLocker charge d'après PLASMA_DEFAULT_SHELL (voir startnashi).
// N'importe que QtQuick et org.kde.kscreenlocker (module de KScreenLocker) :
// ni Plasma ni NashiKit, que le greeter ne voit pas. Les briques du kit
// (NASHI_LOCK_QML) et les icônes sont installées à côté de ce fichier.
//
// Mise en page de la maquette « Nashi Vision » : marque, heure et boutons en
// haut ; avatar, salut et mot de passe au centre.
//
// Propriétés lues par KScreenLocker : notification, viewVisible,
// clearPassword() et notificationRepeated(). Contexte fourni par le
// greeter : authenticator, config, kscreenlocker_userName/userImage.

import QtQuick

Item {
    id: root

    property string notification
    signal clearPassword()
    signal notificationRepeated()
    property bool viewVisible: false

    implicitWidth: 800
    implicitHeight: 600

    readonly property color ink: "#f3f0ff"
    readonly property color soft: "#b7b2cc"
    readonly property color dim: "#9c98b3"
    readonly property string fontFamily: "Ubuntu"

    // Quelqu'un est devant l'écran : l'authentification reste active
    property bool awake: false
    property bool busy: false
    // Airi fait la tête un instant après un mot de passe refusé
    property bool mistaken: false
    Timer {
        id: mistakenTimer
        interval: 1600
        onTriggered: root.mistaken = false
    }
    // Mot de passe envoyé, en attente de la réponse de PAM
    property var pending: null
    property bool contrast: false
    property bool largeText: false
    readonly property real textScale: largeText ? 1.2 : 1
    readonly property bool compact: height < 720
    readonly property real margin: Math.max(20, Math.min(64, width * 0.045))

    // kscreenlocker ne charge pas les catalogues Nashi : français si
    // l'interface est en français, anglais sinon (même règle que les apps)
    readonly property bool french: (Qt.locale().uiLanguages[0] ?? "").startsWith("fr")

    readonly property string firstName: String(kscreenlocker_userName).trim().split(" ")[0]
    readonly property date lockedAt: new Date()
    readonly property int minutesAway: Math.max(0, Math.floor((clock.now - lockedAt) / 60000))
    readonly property string away: {
        const hours = Math.floor(minutesAway / 60)
        const span = hours > 0 ? hours + " h " + String(minutesAway % 60).padStart(2, "0")
                               : minutesAway + " min"
        if (french)
            return minutesAway > 0 ? "Verrouillée depuis " + span + "." : ""
        return minutesAway > 0 ? "Locked for " + span + "." : ""
    }

    // Ce qui est arrivé depuis le verrouillage, d'après le journal du
    // shell : notifications (nombre, applications) et fichiers téléchargés
    property var activity: ({ notifications: 0, apps: [], downloads: [] })
    function refreshActivity() {
        if (system.item)
            activity = system.item.activitySince(lockedAt.getTime())
    }
    readonly property string absence: {
        const fr = french
        const parts = []
        const downloads = activity.downloads ?? []
        if (downloads.length === 1)
            parts.push(fr ? downloads[0] + " est téléchargé" : downloads[0] + " finished downloading")
        else if (downloads.length > 1)
            parts.push(fr ? downloads.length + " fichiers téléchargés" : downloads.length + " files downloaded")
        const count = activity.notifications ?? 0
        if (count > 0) {
            const apps = (activity.apps ?? []).slice(0, 2).join(", ")
            parts.push(count + (count === 1 ? " notification" : " notifications") + (apps !== "" ? " (" + apps + ")" : ""))
        }
        if (parts.length === 0)
            return minutesAway >= 5 ? (fr ? "Pendant ton absence : rien de nouveau." : "While you were away: nothing new.") : ""
        return (fr ? "Pendant ton absence : " : "While you were away: ") + parts.join(", ") + "."
    }
    Timer {
        interval: 5000
        repeat: true
        running: true
        triggeredOnStart: true
        onTriggered: root.refreshActivity()
    }

    // Le saut vers le bureau : court, et l'écran se ferme quoi qu'il arrive
    property real warp: 0
    NumberAnimation on warp { id: jump; running: false; to: 1; duration: 550; easing.type: Easing.InCubic }
    Timer { id: leave; interval: 600; onTriggered: Qt.quit() }

    // L'univers Nashi, ou l'image choisie dans Réglages › Énergie › Verrouillage
    NNight {
        id: night
        anchors.fill: parent
        animated: !root.contrast
        warp: root.warp
        image: (typeof config !== "undefined" && config && config.wallpaperImage)
            ? "file://" + config.wallpaperImage : ""
    }
    Rectangle {
        anchors.fill: parent
        visible: root.contrast
        color: "#99000000"
    }

    MouseArea {
        anchors.fill: parent
        onPressed: {
            menu.visible = false
            power.open = false
            root.wake()
        }
    }

    function wake() {
        awake = true
        authenticator.startAuthenticating()
        password.field.forceActiveFocus()
        idleTimer.restart()
    }

    // Personne depuis un moment : un mot de passe à moitié tapé est effacé
    Timer {
        id: idleTimer
        interval: 30000
        onTriggered: {
            if (root.busy)
                return
            root.awake = false
            password.reset()
        }
    }

    Timer {
        interval: 1000
        repeat: true
        triggeredOnStart: true
        running: root.awake && !authenticator.unlocked
        onTriggered: authenticator.startAuthenticating()
    }

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Escape) {
            if (menu.visible || power.open)
                menu.visible = power.open = false
            else
                password.reset()
            password.field.forceActiveFocus()
        } else if (!password.field.activeFocus && event.text > " " && event.text !== "\u007f") {
            // Taper depuis un bouton : le caractère va dans le champ
            root.wake()
            password.field.insert(password.field.length, event.text)
            event.accepted = true
        }
    }

    // Marque
    Row {
        x: root.margin
        height: 64
        spacing: 12

        NLogo {
            anchors.verticalCenter: parent.verticalCenter
            size: 32
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: "NASHI"
            color: root.dim
            font { family: root.fontFamily; pixelSize: 13; letterSpacing: 4 }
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
        anchors { top: parent.top; right: parent.right; rightMargin: root.margin; topMargin: 12 }
        spacing: 4

        LockButton {
            visible: system.item !== null && system.item.wifiAvailable
            width: 40
            height: 40
            iconOnly: true
            iconName: system.item && system.item.wifiEnabled
                ? "network-wireless-symbolic" : "network-offline-symbolic"
            label: root.french ? "Réseau" : "Network"
            onClicked: root.openMenu("network")
        }
        LockButton {
            objectName: "accessButton"
            width: 40
            height: 40
            iconOnly: true
            iconName: "preferences-desktop-accessibility-symbolic"
            label: root.french ? "Accessibilité" : "Accessibility"
            onClicked: root.openMenu("access")
        }
    }

    // Tout s'efface pendant le saut
    Item {
        id: scene

        anchors.fill: parent
        opacity: 1 - root.warp

        // L'heure
        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            y: root.height * 0.07

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: Qt.formatTime(clock.now, "HH:mm")
                color: root.ink
                font { family: root.fontFamily; weight: Font.Light; pixelSize: Math.max(48, Math.min(96, root.height * 0.12)) }
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: Qt.locale().toString(clock.now, root.french ? "dddd d MMMM" : "dddd, MMMM d")
                color: root.soft
                font { family: root.fontFamily; pixelSize: 15 * root.textScale }
            }
        }

        // Airi, et les étoiles du mot de passe autour d'elle
        NPasswordOrbit {
            id: password

            x: (root.width - width) / 2
            y: root.height * 0.53 - height / 2
            transform: Translate { id: nudge }
            radius: Math.max(86, Math.min(150, root.height * 0.19))
            busy: root.busy
            contrast: root.contrast
            textScale: root.textScale
            fontFamily: root.fontFamily
            placeholder: root.french ? "Mot de passe" : "Password"
            submitName: root.french ? "Déverrouiller" : "Unlock"
            submitLabel: root.french ? "ouvrir" : "open"
            revealName: root.french ? "Afficher ou masquer le mot de passe"
                                    : "Show or hide the password"
            revealLabel: root.french ? "voir" : "show"
            hideLabel: root.french ? "cacher" : "hide"
            onSubmitted: root.submit()
            onTextChanged: {
                if (text.length > 0) {
                    root.awake = true
                    idleTimer.restart()
                }
            }

            NAiri {
                width: password.radius * 0.95
                // Endormie tant que personne ne tape
                mood: root.mistaken ? "error"
                    : root.busy ? "thinking"
                    : password.text !== "" ? "listening" : "sleep"
                animated: !root.contrast
            }
        }

        SequentialAnimation {
            id: shake
            PropertyAnimation { target: nudge; property: "x"; to: -14; duration: 50 }
            PropertyAnimation { target: nudge; property: "x"; to: 14; duration: 80 }
            PropertyAnimation { target: nudge; property: "x"; to: -8; duration: 70 }
            PropertyAnimation { target: nudge; property: "x"; to: 0; duration: 50 }
        }

        Column {
            anchors { top: password.bottom; topMargin: root.compact ? 4 : 14; horizontalCenter: parent.horizontalCenter }
            spacing: 6

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(implicitWidth, root.width - 2 * root.margin)
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: (root.french ? "Bon retour, " : "Welcome back, ") + root.firstName + "."
                color: root.ink
                font {
                    family: root.fontFamily
                    weight: Font.Light
                    pixelSize: Math.max(24, Math.min(40, root.height * 0.045))
                }
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: password.text !== ""
                    ? (root.french ? "Entrée pour ouvrir · Échap pour effacer" : "Enter to open · Esc to clear")
                    : (root.french ? "Écris ton mot de passe." : "Type your password.")
                        + (root.away ? " " + root.away : "")
                color: root.soft
                font { family: root.fontFamily; pixelSize: 15 * root.textScale }
            }
            // Hauteur réservée : le message ne fait pas sauter l'écran
            Text {
                objectName: "notice"
                anchors.horizontalCenter: parent.horizontalCenter
                width: 460
                height: Math.max(20, implicitHeight)
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                textFormat: Text.PlainText
                text: root.notification
                color: "#ffb8c5"
                font { family: root.fontFamily; pixelSize: 14 * root.textScale }
                Accessible.role: Accessible.AlertMessage
                Accessible.name: text
            }
        }

        // Pendant ton absence : un satellite, sans rien dévoiler
        Rectangle {
            x: root.margin
            anchors.verticalCenter: away.verticalCenter
            visible: away.visible
            width: 12
            height: 12
            radius: 6
            color: "#c5b5ff"
        }
        Text {
            id: away

            objectName: "absence"
            anchors { left: parent.left; bottom: parent.bottom; leftMargin: root.margin + 22; bottomMargin: 40 }
            width: Math.min(implicitWidth, root.width * 0.55)
            visible: root.absence !== ""
            wrapMode: Text.WordWrap
            textFormat: Text.PlainText
            text: root.absence
            color: root.dim
            font { family: root.fontFamily; pixelSize: 14 * root.textScale }
        }

        NPowerHole {
            id: power

            anchors { right: parent.right; bottom: parent.bottom; rightMargin: root.margin; bottomMargin: 30 }
            visible: system.item !== null
            label: root.french ? "Alimentation" : "Power"
            hint: root.french ? "maintiens pour confirmer" : "hold to confirm"
            entries: {
                const fr = root.french
                const list = []
                if (!system.item)
                    return list
                if (system.item.canSuspend)
                    list.push({ id: "suspend", text: fr ? "Veille" : "Suspend" })
                if (system.item.canReboot)
                    list.push({ id: "reboot", text: fr ? "Redémarrer" : "Restart" })
                if (system.item.canPowerOff)
                    list.push({ id: "poweroff", text: fr ? "Éteindre" : "Shut down" })
                return list
            }
            onChosen: id => {
                if (id === "suspend")
                    system.item.suspend()
                else if (id === "reboot")
                    system.item.reboot()
                else if (id === "poweroff")
                    system.item.powerOff()
            }
        }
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
            return []
        }

        function run(id) {
            if (id === "wifi")
                system.item.wifiEnabled = !system.item.wifiEnabled
            else if (id === "contrast")
                root.contrast = !root.contrast
            else if (id === "large")
                root.largeText = !root.largeText
        }

        visible: false
        anchors { top: tools.bottom; right: tools.right; topMargin: 8 }
        width: 270
        height: menuColumn.implicitHeight + 24
        radius: 22
        color: "#14121e"
        border.color: "#2a2638"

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

    // respond() est perdu, sans échec ni succès, si PAM n'a pas encore posé
    // sa question (Entrée juste après une veille) : le mot de passe est gardé
    // et renvoyé quand elle arrive
    function submit() {
        if (busy)
            return
        if (password.text === "") {
            wake()
            return
        }
        busy = true
        pending = password.text
        authenticator.startAuthenticating()
        authenticator.respond(pending)
    }

    // Aucune réponse : le champ ne reste jamais bloqué
    Timer {
        objectName: "watchdog"
        interval: 15000
        running: root.busy && !authenticator.unlocked
        onTriggered: {
            root.clearPassword()
            root.handleMessage(root.french ? "Pas de réponse, réessaie."
                                           : "No answer, please try again.")
            notificationTimer.restart()
            authenticator.startAuthenticating()
        }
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
        password.reset()
        pending = null
        busy = false
        password.field.forceActiveFocus()
    }

    Connections {
        target: authenticator
        function onPromptForSecretChanged() {
            if (root.pending !== null && authenticator.promptForSecret)
                authenticator.respond(root.pending)
        }
        function onFailed(kind) {
            if (kind !== 0)
                return
            password.burst()
            night.burst()
            root.handleMessage(root.french ? "Mot de passe incorrect" : "Wrong password")
            root.clearPassword()
            authenticator.startAuthenticating()
            notificationTimer.restart()
            root.mistaken = true
            mistakenTimer.restart()
            shake.start()
        }
        function onSucceeded() {
            authenticator.stopAuthenticating()
            if (root.contrast) {
                Qt.quit()
            } else {
                jump.start()
                leave.start()
            }
        }
        function onInfoMessageChanged() { root.handleMessage(authenticator.infoMessage) }
        function onErrorMessageChanged() { root.handleMessage(authenticator.errorMessage) }
    }

    Component.onCompleted: {
        authenticator.startAuthenticating()
        password.field.forceActiveFocus()
    }
}
