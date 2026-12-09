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

    function submit() {
        greeter.login(userIndex, sessionBox.currentIndex, password.text)
    }

    Connections {
        target: window.greeter
        function onRejected() {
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

    // Marque
    Text {
        x: window.margin
        height: 64
        verticalAlignment: Text.AlignVCenter
        text: "NASHI"
        color: window.dim
        font { family: window.fontFamily; pixelSize: 13; letterSpacing: 4 }
    }

    // Heure et date
    Text {
        anchors { right: powerButton.left; rightMargin: 16; verticalCenter: powerButton.verticalCenter }
        visible: window.greeter.showClock
        text: Qt.formatTime(clock.now, "HH:mm") + " · "
            + Qt.locale().toString(clock.now, qsTr("dddd d MMMM"))
        color: window.dim
        font { family: window.fontFamily; pixelSize: 13 }
    }

    // Alimentation
    GreeterButton {
        id: powerButton
        anchors { top: parent.top; right: parent.right; rightMargin: window.margin; topMargin: 12 }
        width: 40
        height: 40
        iconName: "system-shutdown-symbolic"
        label: qsTr("Alimentation")
        iconOnly: true
        onClicked: powerMenu.visible ? powerMenu.close() : powerMenu.open()

        Popup {
            id: powerMenu
            x: powerButton.width - width
            y: powerButton.height + 8
            width: 240
            padding: 12
            background: Rectangle {
                radius: 22
                color: "#14121e"
                border.color: "#2a2638"
            }
            contentItem: Column {
                spacing: 6
                Repeater {
                    model: [
                        { action: "suspend", text: qsTr("Mettre en veille"), icon: "system-suspend-symbolic" },
                        { action: "reboot", text: qsTr("Redémarrer"), icon: "system-reboot-symbolic" },
                        { action: "poweroff", text: qsTr("Éteindre"), icon: "system-shutdown-symbolic" }
                    ]
                    GreeterButton {
                        required property var modelData
                        width: parent.width
                        label: modelData.text
                        iconName: modelData.icon
                        onClicked: {
                            powerMenu.close()
                            window.greeter.power(modelData.action)
                        }
                    }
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

        NHalo {
            anchors.horizontalCenter: parent.horizontalCenter
            width: window.compact ? 96 : 132
            height: width
            name: window.shownName
            fontFamily: window.fontFamily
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
            font { family: window.fontFamily; pixelSize: 19 }
        }
        NPasswordBar {
            id: password
            anchors.horizontalCenter: parent.horizontalCenter
            busy: window.greeter.busy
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
            font { family: window.fontFamily; pixelSize: 14 }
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
