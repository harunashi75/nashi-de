pragma ComponentBehavior: Bound

import QtQuick

import NashiKit
import NashiSettings

// Ambiance : une nébuleuse. De gauche à droite la couleur, de haut en bas le
// jour, le rythme des heures et la nuit.
OrbitScene {
    id: scene

    readonly property var palettes: ThemeManager.palettes()
    readonly property var modes: ["light", "auto", "dark"]
    readonly property int hue: Math.max(0, palettes.indexOf(ThemeManager.palette))
    readonly property int hour: Math.max(0, modes.indexOf(ThemeManager.mode))

    name: qsTr("Ambiance")
    page: "appearance"
    help: qsTr("Promène ton doigt : de gauche à droite la couleur, en haut le jour, en bas la nuit, au milieu selon l’heure.")
    status: (hour === 0 ? qsTr("Jour") : hour === 2 ? qsTr("Nuit") : qsTr("Au fil des heures"))
        + "  ·  " + (Theme.accentNames[ThemeManager.palette] || "")

    // Place du repère, en fraction de la scène
    function markX(i) { return 0.5 + (i / Math.max(1, palettes.length - 1) - 0.5) * 0.66 }
    function markY(i) { return 0.5 + (i - 1) * 0.3 }

    function choose(i, m) {
        if (palettes[i] !== ThemeManager.palette)
            ThemeManager.palette = palettes[i]
        if (modes[m] !== ThemeManager.mode)
            ThemeManager.mode = modes[m]
    }
    function step(dx, dy) {
        choose(Math.max(0, Math.min(palettes.length - 1, hue + dx)), Math.max(0, Math.min(2, hour + dy)))
    }

    painter: (ctx, w, h) => {
        const R = reach
        if (compact) {
            for (let i = 0; i < 4; ++i)
                glow(ctx, w / 2 + Math.cos(t * 0.6 + i * 1.6) * R * 0.3, h / 2 + Math.sin(t * 0.8 + i * 2) * R * 0.3,
                     R * 0.66, 0.6, (i - 1.5) * 0.11)
            return
        }
        for (let i = 0; i < palettes.length; ++i) {
            const color = Theme.accents[palettes[i]]
            const x = markX(i) * w + Math.cos(t * 0.3 + i) * 18
            const y = h / 2 + Math.sin(t * 0.4 + i * 1.9) * h * 0.14
            const g = ctx.createRadialGradient(x, y, 0, x, y, R)
            g.addColorStop(0, Qt.alpha(color, i === hue ? 0.45 : 0.22))
            g.addColorStop(1, Qt.alpha(color, 0))
            disc(ctx, x, y, R, g)
        }
        const mx = markX(hue) * w, my = markY(hour) * h
        glow(ctx, mx, my, 80, 0.8, 0)
        ctx.strokeStyle = Theme.textColor
        ctx.lineWidth = 2
        ctx.beginPath()
        ctx.arc(mx, my, 17 + Math.sin(t * 3) * 2, 0, 2 * Math.PI)
        ctx.stroke()
    }

    Repeater {
        model: scene.compact ? [] : [qsTr("jour"), qsTr("selon l’heure"), qsTr("nuit")]

        Text {
            required property string modelData
            required property int index

            x: 12
            y: scene.markY(index) * scene.height - height / 2
            text: modelData
            color: index === scene.hour ? Theme.textColor : Theme.mutedTextColor
            font.pixelSize: 13
        }
    }

    MouseArea {
        anchors.fill: parent
        enabled: !scene.compact
        preventStealing: true

        function follow(mouse) {
            const i = Math.round(((mouse.x / width - 0.5) / 0.66 + 0.5) * (scene.palettes.length - 1))
            const m = Math.round((mouse.y / height - 0.5) / 0.3 + 1)
            scene.choose(Math.max(0, Math.min(scene.palettes.length - 1, i)), Math.max(0, Math.min(2, m)))
        }
        onPressed: mouse => {
            scene.remember(scene.name)
            follow(mouse)
        }
        onPositionChanged: mouse => follow(mouse)
    }
}
