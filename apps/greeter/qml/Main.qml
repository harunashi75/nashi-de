// Écran de connexion Nashi, d'après la maquette « Nashi Login Manager » :
// marque et alimentation en haut, heure et carte de connexion au centre,
// session graphique en bas. Toujours sombre, comme la maquette : le compte
// « greeter » n'a pas de réglages de thème. N'utilise du kit que le fond
// et les icônes, qui ne lisent aucun réglage.
import QtQuick
import QtQuick.Controls
import NashiKit
import NashiGreeter

Window {
    id: window

    required property Greeter greeter

    readonly property color ink: "#ffffff"
    readonly property color muted: "#d2cfdf"
    readonly property color accent: "#b7a8ff"
    // Petits écrans : tout se resserre pour tenir en hauteur
    readonly property bool compact: height < 720

    visible: true
    visibility: greeter.demo ? Window.Windowed : Window.FullScreen
    width: 1366
    height: 768
    title: "Nashi Login Manager"
    color: "#24233b"

    function submit() {
        greeter.login(userBox.currentIndex, sessionBox.currentIndex, password.text)
    }

    Connections {
        target: window.greeter
        function onRejected() {
            password.text = ""
            password.forceActiveFocus()
        }
    }

    NWallpaper {
        anchors.fill: parent
    }
    // Illisible : le fond Nashi reste visible dessous
    Image {
        anchors.fill: parent
        source: window.greeter.wallpaper
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
    }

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
                color: window.ink
                font { pixelSize: 24; weight: Font.Bold }
            }
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: "Nashi OS"
            color: window.ink
            font { pixelSize: 18; weight: Font.DemiBold }
        }
    }

    // Alimentation
    GreeterButton {
        id: powerButton
        anchors { top: parent.top; right: parent.right; margins: 32 }
        width: 42
        height: 42
        radius: 21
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
                color: "#252535"
                border.color: "#22ffffff"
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

    // Heure, date et carte
    Column {
        anchors.centerIn: parent
        spacing: window.compact ? 6 : 10

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: window.greeter.showClock
            text: Qt.formatTime(clock.now, "HH:mm")
            color: window.ink
            font { pixelSize: window.compact ? 52 : 72; weight: Font.Light }
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: window.greeter.showClock
            readonly property string day: Qt.locale().toString(clock.now, qsTr("dddd d MMMM"))
            text: day.charAt(0).toUpperCase() + day.slice(1)
            color: "#f0edf8"
            font.pixelSize: 18
            bottomPadding: window.compact ? 4 : 12
        }

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 350
            height: card.implicitHeight + 2 * card.y
            radius: 30
            color: "#d920212b"
            border.color: "#25ffffff"

            Column {
                id: card
                x: 24
                y: window.compact ? 16 : 24
                width: parent.width - 48
                spacing: 10

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: !window.compact
                    width: 68
                    height: 68
                    radius: 25
                    color: "#4f4a6e"
                    NIcon {
                        anchors.centerIn: parent
                        name: "user-identity-symbolic"
                        tint: window.accent
                        size: 36
                    }
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    text: qsTr("Bienvenue")
                    color: window.ink
                    font { pixelSize: 23; weight: Font.DemiBold }
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    text: qsTr("Connectez-vous à votre espace.")
                    color: window.muted
                    font.pixelSize: 13
                    bottomPadding: 4
                }
                Text {
                    text: qsTr("Utilisateur")
                    color: window.muted
                    font.pixelSize: 11
                }
                GreeterCombo {
                    id: userBox
                    width: parent.width
                    model: window.greeter.userNames
                    currentIndex: window.greeter.lastUser
                    enabled: !window.greeter.busy
                    Accessible.name: qsTr("Utilisateur")
                    onActivated: password.forceActiveFocus()
                }
                TextField {
                    id: password

                    property bool revealed: false

                    width: parent.width
                    height: 44
                    focus: true
                    enabled: !window.greeter.busy
                    echoMode: revealed ? TextInput.Normal : TextInput.Password
                    inputMethodHints: Qt.ImhSensitiveData | Qt.ImhNoPredictiveText
                    placeholderText: qsTr("Mot de passe")
                    placeholderTextColor: "#b8b4c7"
                    color: window.ink
                    selectionColor: window.accent
                    selectedTextColor: "#21183d"
                    font.pixelSize: 14
                    leftPadding: 12
                    rightPadding: 48
                    Accessible.name: qsTr("Mot de passe")
                    onAccepted: window.submit()
                    background: Rectangle {
                        radius: 17
                        color: "#383747"
                        border.width: password.activeFocus ? 2 : 1
                        border.color: password.activeFocus ? window.accent : "#15ffffff"
                    }

                    GreeterButton {
                        anchors { right: parent.right; rightMargin: 4; verticalCenter: parent.verticalCenter }
                        width: 36
                        height: 36
                        color: password.revealed ? "#40b7a8ff" : "transparent"
                        text: "◉"
                        iconOnly: true
                        label: qsTr("Afficher ou masquer le mot de passe")
                        onClicked: password.revealed = !password.revealed
                    }
                }
                GreeterButton {
                    width: parent.width
                    height: 43
                    primary: true
                    enabled: !window.greeter.busy
                    label: window.greeter.busy ? qsTr("Vérification…") : qsTr("Se connecter →")
                    onClicked: window.submit()
                }
                Text {
                    width: parent.width
                    visible: text !== ""
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    textFormat: Text.PlainText
                    text: window.greeter.error
                    color: "#ffb8c5"
                    font.pixelSize: 13
                    Accessible.role: Accessible.AlertMessage
                    Accessible.name: text
                }
                Text {
                    width: parent.width
                    visible: window.greeter.demo
                    horizontalAlignment: Text.AlignHCenter
                    text: qsTr("Aperçu : mot de passe « nashi »")
                    color: "#c9c4d9"
                    font.pixelSize: 11
                }
            }
        }
    }

    // Session graphique
    Column {
        anchors { left: parent.left; bottom: parent.bottom; margins: 32 }
        spacing: 5

        Text {
            text: qsTr("Session graphique")
            color: window.muted
            font.pixelSize: 11
        }
        GreeterCombo {
            id: sessionBox
            width: 220
            model: window.greeter.sessionNames
            currentIndex: window.greeter.lastSession
            enabled: !window.greeter.busy
            Accessible.name: qsTr("Session graphique")
        }
    }

    Text {
        anchors { right: parent.right; bottom: parent.bottom; margins: 32 }
        text: "Nashi Login Manager"
        color: "#e0dbea"
        font.pixelSize: 12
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
