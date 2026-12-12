// Écran de connexion Nashi, d'après la maquette « Nashi Vision » : marque,
// heure et alimentation en haut ; avatar, salut et mot de passe au centre ;
// les autres comptes dessous, la session graphique en bas. Toujours sombre :
// le compte « greeter » n'a pas de réglages de thème. N'utilise du kit que
// les briques qui ne lisent aucun réglage.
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
        greeter.login(userIndex, sessionBox.currentIndex, password.text)
    }

    Connections {
        target: window.greeter
        function onRejected() {
            window.mistaken = true
            mistakenTimer.restart()
            password.reset()
            password.field.forceActiveFocus()
            shake.start()
        }
    }

    // Image choisie dans Réglages ; illisible, le fond Nashi reste
    NNight {
        anchors.fill: parent
        image: window.greeter.wallpaper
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

    // Heure et date
    Text {
        anchors { right: tools.left; rightMargin: 16; verticalCenter: tools.verticalCenter }
        visible: window.greeter.showClock
        text: Qt.formatTime(clock.now, "HH:mm") + " · "
            + Qt.locale().toString(clock.now, qsTr("dddd d MMMM"))
        color: window.dim
        font { family: window.fontFamily; pixelSize: 13 * window.textScale }
    }

    // Réseau, accessibilité et alimentation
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
        GreeterButton {
            id: powerButton
            width: 40
            height: 40
            iconName: "system-shutdown-symbolic"
            label: qsTr("Alimentation")
            iconOnly: true
            onClicked: toolsMenu.toggle("power")
        }
    }

    // Le panneau des trois boutons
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
            return [
                { id: "suspend", text: qsTr("Mettre en veille"), icon: "system-suspend-symbolic" },
                { id: "reboot", text: qsTr("Redémarrer"), icon: "system-reboot-symbolic" },
                { id: "poweroff", text: qsTr("Éteindre"), icon: "system-shutdown-symbolic" }
            ]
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
            } else {
                close()
                window.greeter.power(id)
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

    // Avatar, salut et mot de passe
    Column {
        anchors.centerIn: parent
        spacing: window.compact ? 16 : 28
        transform: Translate { id: nudge }

        SequentialAnimation {
            id: shake
            PropertyAnimation { target: nudge; property: "x"; to: -14; duration: 50 }
            PropertyAnimation { target: nudge; property: "x"; to: 14; duration: 80 }
            PropertyAnimation { target: nudge; property: "x"; to: -8; duration: 70 }
            PropertyAnimation { target: nudge; property: "x"; to: 0; duration: 50 }
        }

        NAiri {
            anchors.horizontalCenter: parent.horizontalCenter
            width: window.compact ? 120 : 190
            animated: !window.contrast
            mood: window.mistaken ? "error"
                : window.greeter.busy ? "thinking"
                : password.text !== "" ? "listening" : "idle"
        }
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
                pixelSize: Math.max(44, Math.min(window.compact ? 56 : 88, window.width * 0.07))
            }
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("Nashi est prêt. Entre ton mot de passe pour commencer.")
            color: window.soft
            font { family: window.fontFamily; pixelSize: 19 * window.textScale }
        }
        NPasswordBar {
            id: password
            anchors.horizontalCenter: parent.horizontalCenter
            busy: window.greeter.busy
            contrast: window.contrast
            textScale: window.textScale
            fontFamily: window.fontFamily
            placeholder: qsTr("Mot de passe")
            submitName: qsTr("Se connecter")
            revealName: qsTr("Afficher ou masquer le mot de passe")
            onSubmitted: window.submit()
            Component.onCompleted: field.forceActiveFocus()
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
        // Choix du compte, s'il y en a plusieurs
        Flow {
            id: accounts
            anchors.horizontalCenter: parent.horizontalCenter
            visible: window.greeter.userNames.length > 1
            width: Math.min(window.width - 2 * window.margin, implicitRow)
            spacing: 8

            // Largeur d'une seule ligne, pour que la rangée reste centrée
            readonly property real implicitRow: {
                let total = -spacing
                for (const chip of children) {
                    if (chip.label !== undefined)
                        total += chip.width + spacing
                }
                return Math.max(0, total)
            }

            Repeater {
                model: window.greeter.userNames
                GreeterButton {
                    required property string modelData
                    required property int index
                    label: modelData
                    selected: index === window.userIndex
                    enabled: !window.greeter.busy
                    onClicked: {
                        window.userIndex = index
                        password.reset()
                        password.field.forceActiveFocus()
                    }
                }
            }
        }
    }

    // Session graphique, s'il y a le choix
    GreeterCombo {
        id: sessionBox
        anchors { left: parent.left; bottom: parent.bottom; leftMargin: window.margin; bottomMargin: 32 }
        visible: window.greeter.sessionNames.length > 1
        width: 220
        model: window.greeter.sessionNames
        currentIndex: window.greeter.lastSession
        enabled: !window.greeter.busy
        Accessible.name: qsTr("Session graphique")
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
