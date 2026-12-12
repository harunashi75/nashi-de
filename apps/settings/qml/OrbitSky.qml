pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

import NashiKit

// Le ciel d'Orbite, derrière tous les réglages : nuit profonde (ou aube en
// clair), une lueur d'accent au centre et des étoiles qui dérivent
Rectangle {
    id: sky

    property real t: 0

    color: Theme.darkMode ? "#07060d" : "#ece9f8"

    Timer {
        interval: 50
        repeat: true
        running: sky.visible && !Theme.reduceMotion && sky.Window.active
        onTriggered: sky.t += 0.05
    }

    Shape {
        id: glow

        anchors.fill: parent
        anchors.margins: 1

        ShapePath {
            strokeWidth: -1
            fillGradient: RadialGradient {
                centerX: glow.width / 2
                centerY: glow.height / 2
                focalX: centerX
                focalY: centerY
                centerRadius: Math.max(1, Math.max(glow.width, glow.height) * 0.48)
                GradientStop { position: 0; color: Theme.withAlpha(Theme.accentColor, Theme.darkMode ? 0.11 : 0.22) }
                GradientStop { position: 1; color: Theme.withAlpha(Theme.accentColor, 0) }
            }
            PathRectangle { width: glow.width; height: glow.height }
        }
    }

    Repeater {
        model: 110

        Rectangle {
            id: star

            required property int index
            // Places fixes d'une ouverture à l'autre (suite pseudo-aléatoire)
            readonly property real px: (index * 0.61803398875) % 1
            readonly property real py: (index * 0.75487766625) % 1
            readonly property real depth: (index * 0.56984029099) % 1

            width: 1 + depth * 2
            height: width
            radius: width / 2
            // Loin des coins arrondis de la fenêtre
            x: 12 + (px * (sky.width - 24) + sky.t * depth * 6) % Math.max(1, sky.width - 24)
            y: 12 + py * (sky.height - 24)
            color: index % 3 === 0 ? Theme.accentColor : Theme.textColor
            opacity: 0.12 + 0.38 * Math.abs(Math.sin(sky.t * depth + px * 9))
        }
    }
}
