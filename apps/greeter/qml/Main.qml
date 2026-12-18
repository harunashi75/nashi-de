// Écran de connexion Nashi, en Calme (maquette design/calme/ecrans.html) :
// Airi, un salut, la ligne du mot de passe. Dans les coins : le compte et la
// session à gauche ; le réseau, l'accessibilité et l'alimentation à droite.
// Toujours sombre : le compte « greeter » n'a pas de réglages de thème.
// N'utilise du kit que les briques qui ne lisent aucun réglage.
import QtQuick
import NashiKit
import NashiGreeter

Window {
    id: window

    required property Greeter greeter

    // Contraste renforcé : les gris s'éclaircissent
    property bool contrast: false
    property bool largeText: false
    readonly property real textScale: largeText ? 1.19 : 1

    readonly property color bg: "#0c0c0d"
    readonly property color ink: "#ecebe8"
    readonly property color soft: contrast ? "#c9c7c2" : "#9d9b95"
    readonly property color faint: contrast ? "#a19f99" : "#807e79"
    readonly property color lineColor: contrast ? "#6a6965" : "#2a2a2b"
    readonly property color light: "#b7a8ff"
    readonly property color bad: "#e08a8a"
    readonly property string fontFamily: "Ubuntu"

    property int userIndex: greeter.lastUser
    property int sessionIndex: greeter.lastSession
    // Le menu ouvert dans un coin, vide sinon
    property string menuOpen: ""

    readonly property string firstName:
        String(greeter.userNames[userIndex] ?? "").trim().split(" ")[0]
    readonly property string shownName: firstName.charAt(0).toUpperCase() + firstName.slice(1)
    readonly property string sessionName: String(greeter.sessionNames[sessionIndex] ?? "")
    readonly property string salute: {
        const hour = clock.now.getHours()
        if (hour < 5 || hour >= 18)
            return qsTr("Bonsoir %1.")
        return hour < 12 ? qsTr("Bonjour %1.") : qsTr("Bon après-midi %1.")
    }

    // Airi se vexe un instant d'un mot de passe refusé, sourit quand on entre
    property bool mistaken: false
    property bool entering: false
    Timer {
        id: mistakenTimer
        interval: 1400
        onTriggered: window.mistaken = false
    }

    visible: true
    visibility: greeter.demo ? Window.Windowed : Window.FullScreen
    width: 1366
    height: 768
    title: "Nashi Login Manager"
    color: bg

    function submit() {
        if (password.text === "" || greeter.busy)
            return
        greeter.login(userIndex, sessionIndex, password.text)
    }

    function chooseUser(index) {
        userIndex = index
        password.reset()
        password.forceActiveFocus()
    }

    function toggleMenu(name) {
        menuOpen = menuOpen === name ? "" : name
        if (menuOpen === "network")
            system.refreshWifi()
    }

    Connections {
        target: window.greeter
        function onRejected() {
            window.mistaken = true
            mistakenTimer.restart()
            password.reset()
            password.forceActiveFocus()
        }
        function onStarted() {
            window.entering = true
        }
    }

    // Wi-Fi (NetworkManager), le même module que le verrouillage
    LockSystem {
        id: system
    }

    // Le ciel de Calme Horizon, le même que sur le bureau
    NSky {
        anchors.fill: parent
        still: window.contrast
        accent: window.light
        opacity: window.entering ? 0 : 1
        Behavior on opacity { NumberAnimation { duration: 900; easing.type: Easing.InOutSine } }
    }

    Item {
        id: scene

        anchors.fill: parent
        focus: true
        // Entrer : Airi sourit, puis tout s'efface doucement
        opacity: window.entering ? 0 : 1
        Behavior on opacity { NumberAnimation { duration: 900; easing.type: Easing.InOutSine } }

        Keys.onPressed: event => {
            if (event.key === Qt.Key_Escape) {
                window.menuOpen = ""
                password.reset()
                password.forceActiveFocus()
                event.accepted = true
            } else if (event.text.length === 1 && event.text >= " " && !password.activeFocus
                       && !window.greeter.busy) {
                password.forceActiveFocus()
                password.field.insert(password.field.length, event.text)
                event.accepted = true
            }
        }

        // Le pointeur, pour le regard d'Airi
        HoverHandler {
            id: pointer
        }

        // Un clic ailleurs ferme les menus
        MouseArea {
            anchors.fill: parent
            onPressed: {
                window.menuOpen = ""
                password.forceActiveFocus()
            }
        }

        // L'heure, si Réglages › Démarrage la veut sur cet écran
        Column {
            anchors { horizontalCenter: parent.horizontalCenter; top: parent.top; topMargin: 28 }
            visible: window.greeter.showClock
            spacing: 2

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: Qt.formatTime(clock.now, "HH:mm")
                color: window.soft
                font { family: window.fontFamily; pixelSize: 15 * window.textScale }
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: Qt.locale().toString(clock.now, qsTr("dddd d MMMM"))
                color: window.faint
                font { family: window.fontFamily; pixelSize: 13 * window.textScale }
            }
        }

        Column {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: -20

            NAiriLight {
                id: airi

                anchors.horizontalCenter: parent.horizontalCenter
                size: 72
                animated: !window.contrast
                light: window.light
                ink: window.ink
                background: window.bg
                bad: window.bad
                mood: window.mistaken ? "sad" : window.entering ? "happy" : "idle"
                // Elle suit le pointeur
                lookX: pointer.hovered ? Math.max(-1, Math.min(1, (pointer.point.position.x - window.width / 2) / 400)) : 0
                lookY: pointer.hovered ? Math.max(-1, Math.min(1, (pointer.point.position.y - window.height / 2 + 80) / 400)) : 0
            }

            Item { width: 1; height: 30 }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(implicitWidth, window.width - 80)
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: window.salute.arg(window.shownName)
                color: window.ink
                font { family: window.fontFamily; weight: Font.Light; pixelSize: 34 * window.textScale }
            }

            Item { width: 1; height: 34 }

            NPasswordLine {
                id: password

                objectName: "password"
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(340, window.width * 0.7)
                focus: true
                busy: window.greeter.busy
                bad: window.mistaken
                placeholder: qsTr("mot de passe")
                ink: window.ink
                soft: window.soft
                faint: window.faint
                lineColor: window.lineColor
                badColor: window.bad
                fontFamily: window.fontFamily
                textSize: 16 * window.textScale
                onSubmitted: window.submit()
                onTyped: airi.listen()
                Component.onCompleted: forceActiveFocus()
            }

            // Hauteur réservée : le message ne fait pas sauter l'écran
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 460
                topPadding: 12
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                textFormat: Text.PlainText
                text: window.greeter.error !== "" ? window.greeter.error
                    : window.mistaken ? qsTr("Ce n’est pas le bon. Encore une fois ?")
                    : window.greeter.busy ? qsTr("Un instant…")
                    : window.greeter.demo ? qsTr("Aperçu : mot de passe « nashi »")
                    : qsTr("Écris, puis Entrée.")
                color: window.greeter.error !== "" || window.mistaken ? window.bad : window.faint
                font { family: window.fontFamily; pixelSize: 13 * window.textScale }
                Accessible.role: Accessible.AlertMessage
                Accessible.name: text
            }
        }

        // À gauche : le compte et la session
        NCalmMenu {
            objectName: "whoMenu"
            anchors { left: parent.left; bottom: parent.bottom; leftMargin: 28; bottomMargin: 22 }
            label: window.greeter.sessionNames.length > 1
                ? window.shownName + " · " + window.sessionName : window.shownName
            open: window.menuOpen === "who"
            ink: window.ink
            soft: window.soft
            faint: window.faint
            fontFamily: window.fontFamily
            textSize: 14 * window.textScale
            visible: window.greeter.userNames.length > 1 || window.greeter.sessionNames.length > 1
            entries: {
                const list = []
                if (window.greeter.userNames.length > 1) {
                    window.greeter.userNames.forEach((name, i) =>
                        list.push({ id: "user:" + i, text: name, selected: i === window.userIndex }))
                }
                if (window.greeter.sessionNames.length > 1) {
                    list.push({ id: "", text: qsTr("session"), heading: true })
                    window.greeter.sessionNames.forEach((name, i) =>
                        list.push({ id: "session:" + i, text: name, selected: i === window.sessionIndex }))
                }
                return list
            }
            onToggled: window.toggleMenu("who")
            onChosen: id => {
                if (window.greeter.busy)
                    return
                if (id.startsWith("user:"))
                    window.chooseUser(Number(id.slice(5)))
                else if (id.startsWith("session:"))
                    window.sessionIndex = Number(id.slice(8))
                password.forceActiveFocus()
            }
        }

        // À droite : réseau, accessibilité, alimentation
        Row {
            anchors { right: parent.right; bottom: parent.bottom; rightMargin: 28; bottomMargin: 22 }
            spacing: 18

            NCalmMenu {
                objectName: "networkButton"
                visible: system.wifiAvailable
                alignRight: true
                label: qsTr("réseau")
                open: window.menuOpen === "network"
                ink: window.ink; soft: window.soft; faint: window.faint
                fontFamily: window.fontFamily
                textSize: 14 * window.textScale
                entries: [{ id: "wifi", text: system.wifiEnabled ? qsTr("Wi-Fi activé · désactiver")
                                                                 : qsTr("Wi-Fi désactivé · activer") }]
                onToggled: window.toggleMenu("network")
                onChosen: system.wifiEnabled = !system.wifiEnabled
            }
            NCalmMenu {
                objectName: "accessButton"
                alignRight: true
                label: qsTr("accessibilité")
                open: window.menuOpen === "access"
                ink: window.ink; soft: window.soft; faint: window.faint
                fontFamily: window.fontFamily
                textSize: 14 * window.textScale
                entries: [
                    { id: "contrast", text: qsTr("contraste renforcé"), selected: window.contrast },
                    { id: "large", text: qsTr("texte agrandi"), selected: window.largeText }
                ]
                onToggled: window.toggleMenu("access")
                onChosen: id => {
                    if (id === "contrast")
                        window.contrast = !window.contrast
                    else
                        window.largeText = !window.largeText
                }
            }
            NCalmMenu {
                objectName: "powerButton"
                alignRight: true
                label: qsTr("alimentation")
                open: window.menuOpen === "power"
                hint: qsTr("maintiens pour confirmer")
                ink: window.ink; soft: window.soft; faint: window.faint
                fontFamily: window.fontFamily
                textSize: 14 * window.textScale
                entries: [
                    { id: "suspend", text: qsTr("veille"), hold: true },
                    { id: "reboot", text: qsTr("redémarrer"), hold: true },
                    { id: "poweroff", text: qsTr("éteindre"), hold: true }
                ]
                onToggled: window.toggleMenu("power")
                onChosen: id => window.greeter.power(id)
            }
        }
    }

    Timer {
        id: clock
        property date now: new Date()
        interval: 1000
        repeat: true
        running: true
        onTriggered: now = new Date()
    }
}
