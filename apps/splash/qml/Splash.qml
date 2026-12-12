pragma ComponentBehavior: Bound

import QtQuick
import NashiKit

// De la connexion jusqu'au bureau : on sort de l'hyperespace, le bureau se met
// en orbite autour d'Airi, puis l'orbite s'ouvre sur lui. Le même univers que
// l'écran de démarrage (data/plymouth) et la connexion.
Item {
    id: splash

    // Le bureau est prêt : l'orbite s'ouvre et on s'efface
    property bool leaving: false
    readonly property bool animated: !Theme.reduceMotion

    readonly property real centreX: width / 2
    readonly property real centreY: height * 0.47
    readonly property real radius: Math.max(86, Math.min(170, height * 0.23))

    // Millisecondes depuis l'arrivée, qui règlent l'ordre des apparitions
    property real clock: animated ? 0 : 4000
    NumberAnimation on clock {
        running: splash.animated
        from: 0
        to: 4000
        duration: 4000
    }

    property real open: leaving ? 1 : 0
    Behavior on open {
        NumberAnimation { duration: 750; easing.type: Easing.InCubic }
    }
    opacity: 1 - open

    // De 0 à 1 à partir de « start » millisecondes, en ralentissant
    function step(start, length) {
        const left = 1 - Math.max(0, Math.min(1, (clock - start) / length))
        return 1 - left * left * left
    }

    NNight {
        anchors.fill: parent
        animated: splash.animated
        // L'hyperespace ralentit
        warp: 1 - splash.step(0, 1500)
    }

    Row {
        x: Math.max(20, splash.width * 0.045)
        y: 28
        spacing: 12

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 8
            height: 8
            radius: 4
            color: "#c5b5ff"
        }
        Text {
            text: "NASHI"
            color: "#9c98b3"
            font { family: "Ubuntu"; pixelSize: 13; letterSpacing: 4.5 }
        }
    }

    // L'orbite, qui s'ouvre quand le bureau est là
    Rectangle {
        readonly property real reach: splash.radius * (1 + splash.open * 5)

        x: splash.centreX - reach
        y: splash.centreY - reach
        width: 2 * reach
        height: width
        radius: reach
        opacity: splash.step(900, 600)
        color: "transparent"
        border.color: "#2ec5b5ff"
    }

    // Les morceaux du bureau arrivent l'un après l'autre
    Repeater {
        model: [
            { text: qsTr("le ciel"), tone: "#8fd8ff", angle: -2.5 },
            { text: qsTr("le dock"), tone: "#f6cf85", angle: -0.64 },
            { text: qsTr("tes applis"), tone: "#9ff0c4", angle: 0.64 },
            { text: "Airi", tone: "#ff9fd0", angle: 2.5 }
        ]

        delegate: NAstre {
            id: part

            required property var modelData
            required property int index

            readonly property real arrived: splash.step(1000 + index * 420, 1000)
            readonly property real away: (splash.radius * 1.3 + (1 - arrived) * splash.width * 0.5)
                                         * (1 + splash.open * 5)
            readonly property real angle: modelData.angle + (1 - arrived) * 2

            x: splash.centreX + Math.cos(angle) * away - width / 2
            y: splash.centreY + Math.sin(angle) * away * 0.8 - radius
            radius: 14
            tone: modelData.tone
            label: modelData.text
            opacity: arrived
            activeFocusOnTab: false
        }
    }

    NAiri {
        x: splash.centreX - width / 2
        y: splash.centreY - height / 2
        width: splash.radius * 1.05
        opacity: splash.step(500, 800)
        mood: splash.clock > 3200 ? "listening" : "idle"
        animated: splash.animated
    }

    Text {
        x: splash.centreX - width / 2
        y: splash.centreY + splash.radius + 74
        opacity: splash.step(700, 800)
        text: splash.leaving || splash.clock > 3200 ? qsTr("C’est prêt.")
                                                    : qsTr("Te voilà. J’installe ton monde…")
        color: "#b7b2cc"
        font { family: "Ubuntu"; weight: Font.Light; pixelSize: 18 }
    }
}
