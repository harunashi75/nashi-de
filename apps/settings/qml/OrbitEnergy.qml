import QtQuick

import NashiKit
import NashiSettings

// Énergie : une sphère de liquide (la batterie) qu'on agite plus ou moins
OrbitScene {
    id: scene

    readonly property var ranked: ["power-saver", "balanced", "performance"]
        .filter(id => PowerSettings.performanceChoices.indexOf(id) >= 0)
    property string draft: ""
    readonly property string tempo: draft !== "" ? draft : PowerSettings.activePerformance
    // 0 calme, 0.5 équilibre, 1 puissance
    readonly property real pace: tempo === "power-saver" ? 0.1 : tempo === "performance" ? 1 : 0.5
    readonly property bool battery: PowerControl.batteryAvailable
    readonly property real fill: battery ? PowerControl.batteryPercent / 100 : 0.72
    readonly property string mood: tempo === "power-saver" ? qsTr("au calme")
        : tempo === "performance" ? qsTr("à pleine puissance") : qsTr("en équilibre")
    readonly property string headline: {
        if (!battery)
            return qsTr("Sur secteur")
        const minutes = PowerControl.batteryMinutes
        if (minutes <= 0)
            return PowerControl.batteryPercent + " %"
        return qsTr("%1 h %2").arg(Math.floor(minutes / 60)).arg((minutes % 60 < 10 ? "0" : "") + minutes % 60)
    }

    name: qsTr("Énergie")
    page: "power"
    help: ranked.length > 1 ? qsTr("Glisse à gauche pour durer, à droite pour la puissance.")
                            : qsTr("Cet ordinateur ne propose pas de modes de puissance.")
    status: (battery ? PowerControl.batteryPercent + " %" : qsTr("sur secteur"))
        + (ranked.length > 1 ? "  ·  " + mood : "")

    onPaceChanged: repaint()
    onFillChanged: repaint()

    function step(dx, dy) {
        const i = ranked.indexOf(PowerSettings.activePerformance)
        const next = ranked[Math.max(0, Math.min(ranked.length - 1, i + dx))]
        if (dx !== 0 && next)
            PowerSettings.setActivePerformance(next)
    }

    painter: (ctx, w, h) => {
        const x = w / 2, y = h / 2
        const r = reach * (compact ? 0.72 : 0.9)
        if (!compact)
            glow(ctx, x, y, reach * 1.35, 0.1 + pace * 0.3, pace * 0.2)
        ctx.save()
        ctx.beginPath()
        ctx.arc(x, y, r, 0, 2 * Math.PI)
        ctx.fillStyle = tint(0.1)
        ctx.fill()
        ctx.clip()
        const surface = y + r - fill * r * 2
        for (let k = 0; k < 3; ++k) {
            ctx.beginPath()
            ctx.moveTo(x - r, y + r)
            for (let i = -r; i <= r + 6; i += 6)
                ctx.lineTo(x + i, surface + Math.sin(i / r * (3 + k) + t * (1 + pace * 5) + k * 2) * r * (0.02 + pace * 0.09))
            ctx.lineTo(x + r, y + r)
            ctx.closePath()
            ctx.fillStyle = tint(0.3, k * 0.08)
            ctx.fill()
        }
        ctx.restore()
        ctx.strokeStyle = tint(0.7)
        ctx.lineWidth = 1.2
        ctx.beginPath()
        ctx.arc(x, y, r, 0, 2 * Math.PI)
        ctx.stroke()
    }

    Column {
        anchors.centerIn: parent
        visible: !scene.compact
        spacing: 4

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: scene.headline
            color: Theme.textColor
            font.pixelSize: 46
            font.weight: Font.Light
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: scene.ranked.length > 1
            text: scene.mood
            color: Theme.textColor
            font.pixelSize: 16
        }
    }

    MouseArea {
        anchors.fill: parent
        enabled: !scene.compact && scene.ranked.length > 1
        preventStealing: true

        property real from: 0
        property int start: 0

        onPressed: mouse => {
            scene.remember(scene.name)
            from = mouse.x
            start = Math.max(0, scene.ranked.indexOf(PowerSettings.activePerformance))
        }
        onPositionChanged: mouse => {
            const i = Math.max(0, Math.min(scene.ranked.length - 1, start + Math.round((mouse.x - from) / 90)))
            scene.draft = scene.ranked[i]
        }
        onReleased: {
            if (scene.draft !== "")
                PowerSettings.setActivePerformance(scene.draft)
            scene.draft = ""
        }
    }
}
