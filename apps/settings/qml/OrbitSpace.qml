pragma ComponentBehavior: Bound

import QtQuick

import NashiKit
import NashiSettings

// Espace : la gravité des fenêtres
OrbitScene {
    id: scene

    readonly property var modes: [qsTr("Libre"), qsTr("Harmonie"), qsTr("Immersion")]
    readonly property var told: [
        qsTr("Tes fenêtres restent où tu les poses."),
        qsTr("Les fenêtres se rangent toutes seules."),
        qsTr("Les fenêtres se rangent et les barres s’effacent.")
    ]
    readonly property int gravity: !ThemeManager.spatial ? 0 : ThemeManager.autoHideBars ? 2 : 1

    name: qsTr("Espace")
    page: "windows"
    help: qsTr("Choisis la gravité de tes fenêtres. ") + told[gravity]
    status: modes[gravity]

    onGravityChanged: repaint()

    function choose(i) {
        scene.remember(scene.name)
        ThemeManager.spatial = i > 0
        if (i > 0)
            ThemeManager.autoHideBars = i === 2
        scene.say(told[i])
    }
    function step(dx, dy) {
        if (dx !== 0)
            choose(Math.max(0, Math.min(2, gravity + dx)))
    }

    painter: (ctx, w, h) => {
        const R = reach * (compact ? 0.72 : 0.8)
        const x = w / 2, y = h / 2 - (compact ? 0 : 24)
        const windows = gravity === 0
            ? [[-0.5, -0.28, 0.75, 0.55], [0.42, -0.33, 0.6, 0.45], [0.14, 0.34, 0.7, 0.5]]
            : [[-0.42, 0, 0.78, 1.1], [0.42, -0.29, 0.78, 0.52], [0.42, 0.29, 0.78, 0.52]]
        // Le bord de l'écran, avec ou sans barres
        if (!compact) {
            ctx.strokeStyle = tint(0.25)
            ctx.lineWidth = 1
            ctx.beginPath()
            ctx.roundedRect(x - R * 1.1, y - R * 0.82, R * 2.2, R * 1.64, 18, 18)
            ctx.stroke()
            if (gravity < 2) {
                disc(ctx, x, y - R * 0.71, 5, tint(0.7))
                ctx.fillStyle = tint(0.5)
                ctx.beginPath()
                ctx.roundedRect(x - R * 0.35, y + R * 0.66, R * 0.7, 9, 4, 4)
                ctx.fill()
            }
        }
        const scale = R * (gravity === 2 ? 1.18 : 1)
        windows.forEach((r, i) => {
            const drift = gravity === 0 ? Math.sin(t * 0.7 + i * 2) * 0.03 : 0
            ctx.beginPath()
            ctx.roundedRect(x + (r[0] + drift - r[2] / 2) * scale, y + (r[1] + drift - r[3] / 2) * scale,
                            r[2] * scale, r[3] * scale, 10, 10)
            ctx.fillStyle = tint(0.24, i * 0.09)
            ctx.fill()
            ctx.strokeStyle = tint(0.75, i * 0.09)
            ctx.lineWidth = 1.2
            ctx.stroke()
        })
    }

    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        y: scene.height / 2 + scene.reach * 0.82
        visible: !scene.compact
        spacing: 10

        Repeater {
            model: scene.compact ? [] : scene.modes

            OrbitPill {
                required property string modelData
                required property int index

                text: modelData
                selected: index === scene.gravity
                onClicked: scene.choose(index)
            }
        }
    }
}
