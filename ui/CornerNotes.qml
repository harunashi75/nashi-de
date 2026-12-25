import QtQuick
import NashiKit

// Les deux coins du bas, pendant qu'on travaille : à droite l'heure, et la
// batterie sur un portable ; à gauche rien, sauf quand il y a quelque chose à
// dire. Un problème y reste tant qu'il dure (corail) ; ce qu'Airi remarque
// (une clé, un casque, un téléchargement) y passe un instant. Ni fond, ni
// icône, rien à cliquer. Une fenêtre qui descend jusque-là efface tout, sauf
// les alertes et ce qui vient d'arriver, qui prennent alors un fond.
// Maquette : design/Nashi_coins.html
Item {
    id: corners

    property date now: new Date()
    property bool batteryAvailable: false
    property int batteryPercent: 0
    property bool batteryCharging: false
    property bool offline: false
    property bool memoryPaused: false

    // Une fenêtre passe dans ce coin
    property bool leftUnder: false
    property bool rightUnder: false
    // La largeur d'un coin, sans toucher la ligne ni les points
    property real room: 340

    readonly property bool batteryLow: batteryAvailable && !batteryCharging
        && batteryPercent > 0 && batteryPercent <= 15
    readonly property real leftWidth: left.width + 32
    readonly property real rightWidth: right.width + 32

    property string news: ""

    function tell(text) {
        news = text
        newsTimer.restart()
    }

    Timer {
        id: newsTimer
        interval: 6000 * ThemeManager.displayTime
        onTriggered: corners.news = ""
    }

    // Un mot, qui garde son texte le temps de s'effacer
    component Note: Text {
        property string wanted: ""
        property string shown: ""
        onWantedChanged: if (wanted !== "") shown = wanted
        Component.onCompleted: shown = wanted

        text: shown
        textFormat: Text.PlainText
        elide: Text.ElideMiddle
        maximumLineCount: 1
        color: Calme.soft
        opacity: wanted !== "" ? 1 : 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: Calme.normal } }
        font { family: Calme.font; pixelSize: Theme.scaled(13) }
        Accessible.role: Accessible.StaticText
        Accessible.name: text
        Accessible.ignored: wanted === ""
    }

    component Back: Rectangle {
        property Item behind
        anchors { fill: behind; leftMargin: -8; rightMargin: -8 }
        radius: 8
        color: Calme.paper
    }

    Back {
        behind: left
        visible: corners.leftUnder && left.width > 0
    }

    Row {
        id: left
        objectName: "left"

        anchors { left: parent.left; leftMargin: 16; verticalCenter: parent.verticalCenter }
        spacing: 20

        Note {
            id: offlineNote
            objectName: "offline"
            wanted: corners.offline ? qsTr("hors ligne") : ""
            color: Calme.warm
        }
        Note {
            id: batteryNote
            objectName: "low"
            // Le chiffre est déjà à droite
            wanted: corners.batteryLow ? qsTr("batterie faible, pense à brancher") : ""
            color: Calme.warm
        }
        Note {
            id: memoryNote
            objectName: "memory"
            wanted: corners.memoryPaused && !corners.leftUnder ? qsTr("mémoire en pause") : ""
        }
        Note {
            objectName: "news"
            wanted: corners.news
            color: Calme.ink
            width: Math.min(implicitWidth, Math.max(120, corners.room
                - (offlineNote.visible ? offlineNote.width + 20 : 0)
                - (batteryNote.visible ? batteryNote.width + 20 : 0)
                - (memoryNote.visible ? memoryNote.width + 20 : 0)))
        }
    }

    Row {
        id: right
        objectName: "right"

        anchors { right: parent.right; rightMargin: 16; verticalCenter: parent.verticalCenter }
        spacing: 20
        opacity: corners.rightUnder ? 0 : 1
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: Calme.normal } }

        Note {
            objectName: "battery"
            wanted: corners.batteryAvailable ? qsTr("%1 %").arg(corners.batteryPercent) : ""
            color: corners.batteryLow ? Calme.warm : Calme.soft
        }
        Note {
            objectName: "time"
            wanted: Calme.time(corners.now)
        }
    }
}
