pragma ComponentBehavior: Bound

import QtQuick

// La constellation d'Airi, comme à l'écran de démarrage : 24 étoiles en orbite
// qui s'allument avec l'avancement, reliées entre elles
Item {
    id: constellation

    // De 0 à 1
    property real progress: 0
    property bool running: true
    property real radius: width * 0.36

    readonly property int count: 24
    property real turn: 0

    Behavior on progress {
        enabled: !Theme.reduceMotion
        NumberAnimation { duration: 600; easing.type: Easing.OutCubic }
    }
    NumberAnimation on turn {
        running: constellation.running && constellation.visible && !Theme.reduceMotion
        from: 0
        to: 2 * Math.PI
        duration: 52000
        loops: Animation.Infinite
    }

    Rectangle {
        anchors.centerIn: parent
        width: 2 * constellation.radius
        height: width
        radius: constellation.radius
        color: "transparent"
        border.color: Theme.withAlpha(Theme.accentColor, 0.16)
    }

    Repeater {
        model: constellation.count

        delegate: Item {
            id: mark

            required property int index

            readonly property real lit:
                Math.max(0, Math.min(1, constellation.progress * constellation.count - index))
            readonly property real angle:
                -Math.PI / 2 + index * 2 * Math.PI / constellation.count + constellation.turn
            readonly property real before: angle - 2 * Math.PI / constellation.count

            x: constellation.width / 2 + Math.cos(angle) * constellation.radius
            y: constellation.height / 2 + Math.sin(angle) * constellation.radius
            opacity: lit
            visible: lit > 0

            // Le fil vers l'étoile précédente
            Rectangle {
                readonly property real tx: (Math.cos(mark.before) - Math.cos(mark.angle)) * constellation.radius
                readonly property real ty: (Math.sin(mark.before) - Math.sin(mark.angle)) * constellation.radius

                visible: mark.index > 0
                width: Math.hypot(tx, ty)
                height: 1
                antialiasing: true
                transformOrigin: Item.Left
                rotation: Math.atan2(ty, tx) * 180 / Math.PI
                color: Theme.withAlpha(Theme.accentColor, 0.5)
            }
            Rectangle {
                x: -13; y: -13; width: 26; height: 26; radius: 13
                color: Theme.withAlpha(Theme.accentColor, 0.2)
            }
            Rectangle {
                x: -4.5; y: -4.5; width: 9; height: 9; radius: 4.5
                color: Theme.darkMode ? "#f3f0ff" : Theme.accentColor
            }
        }
    }
}
