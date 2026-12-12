// Écran de connexion Nashi, dans le même univers que le verrouillage : les
// comptes sont des planètes, les sessions des lunes, chaque caractère du mot
// de passe une étoile autour d'Airi. Toujours sombre : le compte « greeter »
// n'a pas de réglages de thème. N'utilise du kit que les briques qui ne
// lisent aucun réglage.
import QtQuick
import QtQuick.Controls
import NashiKit
import NashiGreeter

Window {
    id: window

    required property Greeter greeter

    readonly property color ink: "#f3f0ff"
    readonly property color soft: "#b7b2cc"
    readonly property color dim: "#9c98b3"
    readonly property string fontFamily: "Ubuntu"
    // Petits écrans : tout se resserre pour tenir en hauteur
    readonly property bool compact: height < 720
    readonly property real margin: Math.max(20, Math.min(64, width * 0.045))

    // Accessibilité : contraste renforcé et texte agrandi, comme au verrouillage
    property bool contrast: false
    property bool largeText: false
    readonly property real textScale: largeText ? 1.2 : 1

    property int userIndex: greeter.lastUser
    property int sessionIndex: greeter.lastSession
    readonly property var planetTones: ["#c5b5ff", "#8fd8ff", "#ff9fd0", "#f6cf85", "#9ff0c4"]
    // Le saut vers le bureau, de 0 à 1
    property real warp: 0
    NumberAnimation on warp { id: jump; running: false; to: 1; duration: 550; easing.type: Easing.InCubic }
    readonly property string firstName:
        String(greeter.userNames[userIndex] ?? "").trim().split(" ")[0]
    readonly property string shownName: firstName.charAt(0).toUpperCase() + firstName.slice(1)
    readonly property string salute: {
        const hour = clock.now.getHours()
        if (hour < 5 || hour >= 18)
            return qsTr("Bonsoir %1.")
        return hour < 12 ? qsTr("Bonjour %1.") : qsTr("Bon après-midi %1.")
    }

    visible: true
    visibility: greeter.demo ? Window.Windowed : Window.FullScreen
    width: 1366
    height: 768
    title: "Nashi Login Manager"
    color: "#08070d"

    // Airi fait la tête un instant après un mot de passe refusé
    property bool mistaken: false
    Timer {
        id: mistakenTimer
        interval: 1600
        onTriggered: window.mistaken = false
    }

    function submit() {
        greeter.login(userIndex, sessionIndex, password.text)
    }

    // Ne change de compte que hors vérification
    function choose(index) {
        userIndex = index
        password.reset()
        password.field.forceActiveFocus()
    }

    Connections {
        target: window.greeter
        function onRejected() {
            window.mistaken = true
            mistakenTimer.restart()
            password.burst()
            night.burst()
            password.reset()
            password.field.forceActiveFocus()
            shake.start()
        }
        function onStarted() {
            if (!window.contrast)
                jump.start()
        }
    }

    // Image choisie dans Réglages ; illisible, le fond Nashi reste
    NNight {
        id: night
        anchors.fill: parent
        image: window.greeter.wallpaper
        animated: !window.contrast
        warp: window.warp
    }

    Rectangle {
        anchors.fill: parent
        visible: window.contrast
        color: "#99000000"
    }

    // Marque
    Row {
        x: window.margin
        height: 64
        spacing: 12

        NLogo {
            anchors.verticalCenter: parent.verticalCenter
            size: 32
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: "NASHI"
            color: window.dim
            font { family: window.fontFamily; pixelSize: 13; letterSpacing: 4 }
        }
    }

    // Wi-Fi (NetworkManager) ; les boutons du haut sont ceux du verrouillage
    LockSystem {
        id: system
    }

    // Réseau et accessibilité
    Row {
        id: tools
        anchors { top: parent.top; right: parent.right; rightMargin: window.margin; topMargin: 12 }
        spacing: 4

        GreeterButton {
            objectName: "networkButton"
            visible: system.wifiAvailable
            width: 40
            height: 40
            iconOnly: true
            iconName: system.wifiEnabled ? "network-wireless-symbolic" : "network-offline-symbolic"
            label: qsTr("Réseau")
            onClicked: toolsMenu.toggle("network")
        }
        GreeterButton {
            objectName: "accessButton"
            width: 40
            height: 40
            iconOnly: true
            iconName: "preferences-desktop-accessibility-symbolic"
            label: qsTr("Accessibilité")
            onClicked: toolsMenu.toggle("access")
        }
    }

    // Le panneau des deux boutons
    Popup {
        id: toolsMenu

        property string kind: ""
        readonly property var entries: {
            if (kind === "network") {
                return [{ id: "wifi", icon: system.wifiEnabled ? "network-wireless-symbolic" : "network-offline-symbolic",
                          text: system.wifiEnabled ? qsTr("Wi-Fi activé · Désactiver")
                                                   : qsTr("Wi-Fi désactivé · Activer") }]
            }
            if (kind === "access") {
                return [
                    { id: "contrast", icon: "preferences-desktop-accessibility-symbolic",
                      text: qsTr("Contraste renforcé"), selected: window.contrast },
                    { id: "large", icon: "preferences-desktop-font-symbolic",
                      text: qsTr("Texte agrandi"), selected: window.largeText }
                ]
            }
            return []
        }

        function toggle(which) {
            if (visible && kind === which) {
                close()
                return
            }
            kind = which
            open()
        }

        function run(id) {
            if (id === "wifi") {
                system.wifiEnabled = !system.wifiEnabled
            } else if (id === "contrast") {
                window.contrast = !window.contrast
            } else if (id === "large") {
                window.largeText = !window.largeText
            }
        }

        parent: tools
        x: tools.width - width
        y: tools.height + 8
        width: 270
        padding: 12
        onAboutToShow: if (kind === "network") system.refreshWifi()
        background: Rectangle {
            radius: 22
            color: "#14121e"
            border.color: "#2a2638"
        }
        contentItem: Column {
            spacing: 6
            Repeater {
                model: toolsMenu.entries
                GreeterButton {
                    required property var modelData
                    width: parent.width
                    label: modelData.text
                    iconName: modelData.icon
                    selected: modelData.selected === true
                    onClicked: toolsMenu.run(modelData.id)
                }
            }
        }
    }

    Item {
        id: scene

        anchors.fill: parent
        opacity: 1 - window.warp
        // La frappe va au mot de passe même si un astre a le focus
        Keys.onPressed: event => {
            if (event.key === Qt.Key_Escape) {
                password.reset()
                power.open = false
                password.field.forceActiveFocus()
            } else if (event.text.length === 1 && event.text >= " " && !password.field.activeFocus
                       && !window.greeter.busy) {
                password.field.forceActiveFocus()
                password.field.insert(password.field.length, event.text)
                event.accepted = true
            }
        }

        // L'heure
        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            y: window.height * 0.07
            visible: window.greeter.showClock

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: Qt.formatTime(clock.now, "HH:mm")
                color: window.ink
                font { family: window.fontFamily; weight: Font.Light; pixelSize: Math.max(48, Math.min(96, window.height * 0.12)) }
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: Qt.locale().toString(clock.now, qsTr("dddd d MMMM"))
                color: window.soft
                font { family: window.fontFamily; pixelSize: 15 * window.textScale }
            }
        }

        // Les autres comptes : des planètes lointaines, de part et d'autre
        Repeater {
            model: window.greeter.userNames

            delegate: NAstre {
                required property string modelData
                required property int index
                // Rang parmi les autres comptes
                readonly property int rank: index > window.userIndex ? index - 1 : index
                readonly property int rows: Math.ceil((window.greeter.userNames.length - 1) / 2)

                visible: index !== window.userIndex
                x: window.width / 2 + (rank % 2 ? 1 : -1) * Math.min(window.width * 0.36, 430) - width / 2
                y: window.height * 0.53 - radius + (Math.floor(rank / 2) - (rows - 1) / 2) * 96
                radius: 28
                tone: window.planetTones[index % window.planetTones.length]
                label: modelData
                enabled: !window.greeter.busy
                onClicked: window.choose(index)
            }
        }

        // Airi, et les étoiles du mot de passe autour d'elle
        NPasswordOrbit {
            id: password

            x: (window.width - width) / 2
            y: window.height * 0.53 - height / 2
            transform: Translate { id: nudge }
            radius: Math.max(86, Math.min(150, window.height * 0.19))
            busy: window.greeter.busy
            contrast: window.contrast
            textScale: window.textScale
            fontFamily: window.fontFamily
            placeholder: qsTr("Mot de passe")
            submitName: qsTr("Se connecter")
            submitLabel: qsTr("ouvrir")
            revealName: qsTr("Afficher ou masquer le mot de passe")
            revealLabel: qsTr("voir")
            hideLabel: qsTr("cacher")
            onSubmitted: window.submit()
            Component.onCompleted: field.forceActiveFocus()

            NAiri {
                width: password.radius * 0.95
                animated: !window.contrast
                mood: window.mistaken ? "error"
                    : window.greeter.busy ? "thinking"
                    : password.text !== "" ? "listening" : "idle"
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
            anchors { top: password.bottom; topMargin: window.compact ? 4 : 14; horizontalCenter: parent.horizontalCenter }
            spacing: 6

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(implicitWidth, window.width - 2 * window.margin)
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: window.salute.arg(window.shownName)
                color: window.ink
                font {
                    family: window.fontFamily
                    weight: Font.Light
                    pixelSize: Math.max(24, Math.min(40, window.height * 0.045))
                }
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: password.text !== "" ? qsTr("Entrée pour ouvrir · Échap pour effacer")
                                           : qsTr("Écris ton mot de passe.")
                color: window.soft
                font { family: window.fontFamily; pixelSize: 15 * window.textScale }
            }
            // Hauteur réservée : le message ne fait pas sauter l'écran
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 460
                height: Math.max(20, implicitHeight)
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                textFormat: Text.PlainText
                text: window.greeter.error !== "" ? window.greeter.error
                    : window.greeter.demo ? qsTr("Aperçu : mot de passe « nashi »") : ""
                color: window.greeter.error !== "" ? "#ffb8c5" : "#8a86a0"
                font { family: window.fontFamily; pixelSize: 14 * window.textScale }
                Accessible.role: Accessible.AlertMessage
                Accessible.name: text
            }
        }

        // La session graphique, s'il y a le choix : des lunes
        Row {
            anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 24 }
            visible: window.greeter.sessionNames.length > 1
            spacing: 36
            Accessible.role: Accessible.Grouping
            Accessible.name: qsTr("Session graphique")

            Repeater {
                model: window.greeter.sessionNames

                delegate: NAstre {
                    required property string modelData
                    required property int index

                    radius: 10
                    selected: index === window.sessionIndex
                    label: modelData
                    enabled: !window.greeter.busy
                    onClicked: {
                        window.sessionIndex = index
                        password.field.forceActiveFocus()
                    }
                }
            }
        }

        NPowerHole {
            id: power

            anchors { right: parent.right; bottom: parent.bottom; rightMargin: window.margin; bottomMargin: 30 }
            label: qsTr("Alimentation")
            hint: qsTr("maintiens pour confirmer")
            entries: [
                { id: "suspend", text: qsTr("Veille") },
                { id: "reboot", text: qsTr("Redémarrer") },
                { id: "poweroff", text: qsTr("Éteindre") }
            ]
            onChosen: id => window.greeter.power(id)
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
