// Écran de verrouillage Nashi, en Calme (maquette design/calme/ecrans.html) :
// Airi dort au-dessus de l'heure ; une touche ou un clic la réveille et
// montre la ligne du mot de passe. KScreenLocker le charge d'après
// PLASMA_DEFAULT_SHELL (voir startnashi).
//
// N'importe que QtQuick (et, à part, org.nashi.lock) : ni Plasma ni NashiKit,
// que le greeter de KScreenLocker ne voit pas. Les briques du kit
// (NASHI_LOCK_QML) sont installées à côté de ce fichier.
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

    property bool contrast: false
    property bool largeText: false
    readonly property real textScale: largeText ? 1.19 : 1

    readonly property color bg: "#0c0c0d"
    readonly property color ink: "#ecebe8"
    readonly property color soft: contrast ? "#c9c7c2" : "#9d9b95"
    readonly property color faint: contrast ? "#a19f99" : "#807e79"
    readonly property color lineColor: contrast ? "#9d9b95" : "#696865"
    readonly property color light: "#e3c27e"
    readonly property color bad: "#e08a8a"
    readonly property string fontFamily: "Ubuntu"

    // Quelqu'un est devant l'écran : Airi se réveille, la ligne apparaît et
    // l'authentification reste active
    property bool awake: false
    property bool busy: false
    property bool mistaken: false
    property bool leaving: false
    Timer {
        id: mistakenTimer
        interval: 1400
        onTriggered: root.mistaken = false
    }
    // Mot de passe envoyé, en attente de la réponse de PAM
    property var pending: null
    property string menuOpen: ""

    // kscreenlocker ne charge pas les catalogues Nashi : français si
    // l'interface est en français, anglais sinon (même règle que les apps)
    readonly property bool french: (Qt.locale().uiLanguages[0] ?? "").startsWith("fr")

    readonly property string firstName: String(kscreenlocker_userName).trim().split(" ")[0]
    readonly property date lockedAt: new Date()
    readonly property int minutesAway: Math.max(0, Math.floor((clock.now - lockedAt) / 60000))

    // Ce qui est arrivé depuis le verrouillage, d'après le journal du
    // shell : notifications (nombre, applications) et fichiers téléchargés.
    // Jamais le texte d'une notification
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

    Rectangle {
        anchors.fill: parent
        color: root.bg
    }

    // Le ciel de Calme Horizon, le même que sur le bureau
    NSky {
        anchors.fill: parent
        running: root.viewVisible
        still: root.contrast
        accent: root.light
    }

    // Réseau et alimentation : seulement si le module a pu être chargé
    Loader {
        id: system
        source: "LockSystemLoader.qml"
    }

    function wake() {
        awake = true
        authenticator.startAuthenticating()
        password.forceActiveFocus()
        idleTimer.restart()
    }

    function toggleMenu(name) {
        menuOpen = menuOpen === name ? "" : name
        if (menuOpen === "network" && system.item)
            system.item.refreshWifi()
    }

    // Personne depuis un moment : Airi se rendort, un mot de passe à moitié
    // tapé est effacé
    Timer {
        id: idleTimer
        interval: 30000
        onTriggered: {
            if (root.busy)
                return
            root.awake = false
            root.menuOpen = ""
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
            if (root.menuOpen !== "")
                root.menuOpen = ""
            else
                password.reset()
            password.forceActiveFocus()
        } else if (!password.activeFocus && event.text > " " && event.text !== "\u007f") {
            // Taper depuis un menu : le caractère va dans la ligne
            root.wake()
            password.field.insert(password.field.length, event.text)
            event.accepted = true
        } else if (!root.awake) {
            root.wake()
        }
    }

    Item {
        id: scene

        anchors.fill: parent
        // Entrer : Airi sourit, puis tout s'efface
        opacity: root.leaving ? 0 : 1
        Behavior on opacity { NumberAnimation { duration: 600; easing.type: Easing.InOutSine } }

        HoverHandler {
            id: pointer
        }

        MouseArea {
            anchors.fill: parent
            onPressed: {
                root.menuOpen = ""
                root.wake()
            }
        }

        Column {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: -10

            NAiriLight {
                id: airi

                anchors.horizontalCenter: parent.horizontalCenter
                size: 46
                animated: !root.contrast
                light: root.light
                ink: root.ink
                background: root.bg
                bad: root.bad
                mood: root.mistaken ? "sad" : root.leaving ? "happy" : root.awake ? "idle" : "sleep"
                lookX: root.awake && pointer.hovered
                    ? Math.max(-1, Math.min(1, (pointer.point.position.x - root.width / 2) / 400)) : 0
                lookY: root.awake && pointer.hovered
                    ? Math.max(-1, Math.min(1, (pointer.point.position.y - root.height / 2 + 160) / 400)) : 0
            }

            Item { width: 1; height: 28 }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: Qt.formatTime(clock.now, "HH:mm")
                color: root.ink
                font { family: root.fontFamily; weight: Font.ExtraLight; pixelSize: 118; letterSpacing: -4 }
                Accessible.role: Accessible.StaticText
                Accessible.name: text
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: Qt.locale().toString(clock.now, root.french ? "dddd d MMMM" : "dddd, MMMM d")
                color: root.soft
                font { family: root.fontFamily; pixelSize: 16 * root.textScale }
            }

            Item { width: 1; height: 34 }

            // Pendant ton absence : sans rien dévoiler
            Text {
                id: away

                objectName: "absence"
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(implicitWidth, root.width * 0.6)
                visible: root.absence !== ""
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                textFormat: Text.PlainText
                text: root.absence
                color: root.soft
                font { family: root.fontFamily; pixelSize: 15 * root.textScale }
            }

            // La ligne, une fois réveillée
            Column {
                anchors.horizontalCenter: parent.horizontalCenter
                opacity: root.awake || password.text !== "" || root.notification !== "" ? 1 : 0
                Behavior on opacity { NumberAnimation { duration: 500 } }

                NPasswordLine {
                    id: password

                    objectName: "password"
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: Math.min(340, root.width * 0.7)
                    focus: true
                    busy: root.busy
                    bad: root.mistaken
                    placeholder: root.french ? "mot de passe" : "password"
                    ink: root.ink
                    soft: root.soft
                    faint: root.faint
                    lineColor: root.lineColor
                    badColor: root.bad
                    fontFamily: root.fontFamily
                    textSize: 16 * root.textScale
                    onSubmitted: root.submit()
                    onTyped: {
                        root.awake = true
                        idleTimer.restart()
                        airi.listen()
                    }
                }

                Item {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 460
                    height: Math.max(greeting.implicitHeight, notice.implicitHeight) + 12

                    Text {
                        id: greeting
                        y: 12
                        width: parent.width
                        visible: root.notification === ""
                        horizontalAlignment: Text.AlignHCenter
                        textFormat: Text.PlainText
                        text: (root.french ? "Bon retour, " : "Welcome back, ") + root.firstName + "."
                        color: root.faint
                        font { family: root.fontFamily; pixelSize: 13 * root.textScale }
                    }
                    Text {
                        id: notice
                        objectName: "notice"
                        y: 12
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        textFormat: Text.PlainText
                        text: root.notification
                        color: root.bad
                        font { family: root.fontFamily; pixelSize: 13 * root.textScale }
                        Accessible.role: Accessible.AlertMessage
                        Accessible.name: text
                    }
                }
            }
        }

        // À droite : réseau, accessibilité, alimentation
        Row {
            anchors { right: parent.right; bottom: parent.bottom; rightMargin: 28; bottomMargin: 22 }
            spacing: 18

            NCalmMenu {
                visible: system.item !== null && system.item.wifiAvailable
                alignRight: true
                label: root.french ? "réseau" : "network"
                open: root.menuOpen === "network"
                ink: root.ink; soft: root.soft; faint: root.faint
                fontFamily: root.fontFamily
                textSize: 14 * root.textScale
                entries: system.item ? [{ id: "wifi", text: system.item.wifiEnabled
                    ? (root.french ? "Wi-Fi activé · désactiver" : "Wi-Fi on · turn off")
                    : (root.french ? "Wi-Fi désactivé · activer" : "Wi-Fi off · turn on") }] : []
                onToggled: root.toggleMenu("network")
                onChosen: system.item.wifiEnabled = !system.item.wifiEnabled
            }
            NCalmMenu {
                objectName: "accessButton"
                alignRight: true
                label: root.french ? "accessibilité" : "accessibility"
                open: root.menuOpen === "access"
                ink: root.ink; soft: root.soft; faint: root.faint
                fontFamily: root.fontFamily
                textSize: 14 * root.textScale
                entries: [
                    { id: "contrast", text: root.french ? "contraste renforcé" : "high contrast", selected: root.contrast },
                    { id: "large", text: root.french ? "texte agrandi" : "larger text", selected: root.largeText }
                ]
                onToggled: root.toggleMenu("access")
                onChosen: id => {
                    if (id === "contrast")
                        root.contrast = !root.contrast
                    else
                        root.largeText = !root.largeText
                }
            }
            NCalmMenu {
                visible: system.item !== null
                alignRight: true
                label: root.french ? "alimentation" : "power"
                open: root.menuOpen === "power"
                hint: root.french ? "maintiens pour confirmer" : "hold to confirm"
                ink: root.ink; soft: root.soft; faint: root.faint
                fontFamily: root.fontFamily
                textSize: 14 * root.textScale
                entries: {
                    const fr = root.french
                    const list = []
                    if (!system.item)
                        return list
                    if (system.item.canSuspend)
                        list.push({ id: "suspend", text: fr ? "veille" : "suspend", hold: true })
                    if (system.item.canReboot)
                        list.push({ id: "reboot", text: fr ? "redémarrer" : "restart", hold: true })
                    if (system.item.canPowerOff)
                        list.push({ id: "poweroff", text: fr ? "éteindre" : "shut down", hold: true })
                    return list
                }
                onToggled: root.toggleMenu("power")
                onChosen: id => {
                    root.menuOpen = ""
                    if (id === "suspend")
                        system.item.suspend()
                    else if (id === "reboot")
                        system.item.reboot()
                    else if (id === "poweroff")
                        system.item.powerOff()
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

    Timer { id: leave; interval: 800; onTriggered: Qt.quit() }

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

    // Aucune réponse : la ligne ne reste jamais bloquée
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
        password.forceActiveFocus()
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
            root.handleMessage(root.french ? "Ce n’est pas le bon. Encore une fois ?" : "That’s not it. Try again?")
            root.clearPassword()
            authenticator.startAuthenticating()
            notificationTimer.restart()
            root.mistaken = true
            mistakenTimer.restart()
        }
        function onSucceeded() {
            authenticator.stopAuthenticating()
            if (root.contrast) {
                Qt.quit()
            } else {
                root.leaving = true
                leave.start()
            }
        }
        function onInfoMessageChanged() { root.handleMessage(authenticator.infoMessage) }
        function onErrorMessageChanged() { root.handleMessage(authenticator.errorMessage) }
    }

    Component.onCompleted: {
        authenticator.startAuthenticating()
        password.forceActiveFocus()
    }
}
