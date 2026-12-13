import QtQuick

import NashiKit
import NashiSettings

// Lumière : le cercle des 24 heures (le soleil et la lune bornent la
// veilleuse), et au centre la luminosité (vertical) et la chaleur (horizontal)
OrbitScene {
    id: scene

    name: qsTr("Lumière")
    page: "display"
    help: qsTr("Déplace le soleil et la lune pour choisir quand la soirée commence et finit. Au centre, glisse : haut et bas pour la force, gauche et droite pour la chaleur. Un toucher allume la veilleuse.")
    status: (DisplayControl.brightnessAvailable ? DisplayControl.brightness + " %  ·  " : "")
        + (NightLightSettings.running ? qsTr("couleurs chaudes") : qsTr("couleurs franches"))

    // Pendant qu'on glisse ; écrit au relâchement
    property real draftEvening: -1
    property real draftMorning: -1
    property int draftKelvin: -1

    function hours(text, fallback) {
        const parts = text.split(":")
        return parts.length === 2 ? Number(parts[0]) + Number(parts[1]) / 60 : fallback
    }
    function clock(value) {
        const minutes = Math.round(value * 4) * 15 % 1440
        const pad = n => (n < 10 ? "0" : "") + n
        return pad(Math.floor(minutes / 60)) + ":" + pad(minutes % 60)
    }

    readonly property real evening: draftEvening >= 0 ? draftEvening : hours(NightLightSettings.eveningBegin, 20)
    readonly property real morning: draftMorning >= 0 ? draftMorning : hours(NightLightSettings.morningBegin, 7)
    readonly property int kelvin: draftKelvin >= 0 ? draftKelvin : NightLightSettings.temperature
    // Midi en haut
    function angle(hour) { return hour / 24 * 2 * Math.PI + Math.PI / 2 }

    onEveningChanged: repaint()
    onMorningChanged: repaint()
    onKelvinChanged: repaint()

    function step(dx, dy) {
        if (dy !== 0 && DisplayControl.brightnessAvailable)
            DisplayControl.setBrightness(Math.max(5, Math.min(100, DisplayControl.brightness - dy * 5)))
        if (dx !== 0)
            NightLightSettings.setTemperature(Math.max(2000, Math.min(6500, NightLightSettings.temperature - dx * 300)))
    }

    painter: (ctx, w, h) => {
        const x = w / 2, y = h / 2, R = reach
        const level = DisplayControl.brightnessAvailable ? DisplayControl.brightness / 100 : 0.8
        const warm = Math.max(0, Math.min(1, (6500 - kelvin) / 4500))
        if (compact) {
            glow(ctx, x, y, R, 0.25 + level * 0.6, 0)
            disc(ctx, x, y, R * (0.2 + level * 0.25), Qt.hsla(0.12 - warm * 0.05, 1, 0.62 + level * 0.2, 1))
            wave(ctx, x, y, R * 0.74, 2, t, 0, 12)
            return
        }
        glow(ctx, x, y, R * 1.2, 0.12 + level * 0.4, 0)
        disc(ctx, x, y, R * 0.62, Qt.hsla(0.09, 1, 0.55, warm * 0.22))
        const night = (evening - morning + 24) % 24
        for (let i = 0; i < 96; ++i) {
            const hour = i / 4
            const dark = (hour - evening + 24) % 24 > 24 - night ? false : (hour - evening + 24) % 24 < (morning - evening + 24) % 24
            disc(ctx, x + Math.cos(angle(hour)) * R, y + Math.sin(angle(hour)) * R, dark ? 3.2 : 2.2,
                 dark ? Qt.hsla(0.08, 0.95, 0.62, 0.95) : tint(0.4))
        }
        for (const mark of [[evening, "#dfe3ff"], [morning, "#ffd27a"]]) {
            const mx = x + Math.cos(angle(mark[0])) * R, my = y + Math.sin(angle(mark[0])) * R
            glow(ctx, mx, my, 44, 0.7, 0)
            disc(ctx, mx, my, 15, mark[1])
        }
        const now = new Date()
        const hand = angle(now.getHours() + now.getMinutes() / 60)
        disc(ctx, x + Math.cos(hand) * R, y + Math.sin(hand) * R, 5, Theme.textColor)
    }

    Repeater {
        model: scene.compact ? [] : [0, 6, 12, 18]

        Text {
            required property int modelData

            x: scene.width / 2 + Math.cos(scene.angle(modelData)) * (scene.reach + 30) - width / 2
            y: scene.height / 2 + Math.sin(scene.angle(modelData)) * (scene.reach + 30) - height / 2
            text: qsTr("%1 h").arg(modelData)
            color: Theme.mutedTextColor
            font.pixelSize: 12
        }
    }

    Column {
        anchors.centerIn: parent
        visible: !scene.compact
        spacing: 4

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: DisplayControl.brightnessAvailable ? DisplayControl.brightness + " %" : scene.kelvin + " K"
            color: Theme.textColor
            font.pixelSize: 46
            font.weight: Font.Light
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: NightLightSettings.available
                ? qsTr("soirée %1 → %2 · %3 K").arg(scene.clock(scene.evening)).arg(scene.clock(scene.morning)).arg(scene.kelvin)
                : qsTr("Veilleuse indisponible ici")
            color: Theme.mutedTextColor
            font.pixelSize: 13
        }
    }

    MouseArea {
        anchors.fill: parent
        enabled: !scene.compact
        preventStealing: true

        // "evening", "morning" ou "centre"
        property string held: ""
        property point from
        property point last
        property bool moved: false

        function hourAt(x, y) {
            return ((Math.atan2(y - height / 2, x - width / 2) - Math.PI / 2) / (2 * Math.PI) * 24 + 48) % 24
        }
        function near(hour, x, y) {
            return Math.hypot(x - width / 2 - Math.cos(scene.angle(hour)) * scene.reach,
                              y - height / 2 - Math.sin(scene.angle(hour)) * scene.reach) < 34
        }

        onPressed: mouse => {
            scene.remember(scene.name)
            held = near(scene.evening, mouse.x, mouse.y) ? "evening"
                : near(scene.morning, mouse.x, mouse.y) ? "morning" : "centre"
            from = Qt.point(mouse.x, mouse.y)
            last = from
            moved = false
        }
        onPositionChanged: mouse => {
            moved = moved || Math.hypot(mouse.x - from.x, mouse.y - from.y) > 5
            if (!moved)
                return
            if (held === "evening") {
                scene.draftEvening = hourAt(mouse.x, mouse.y)
            } else if (held === "morning") {
                scene.draftMorning = hourAt(mouse.x, mouse.y)
            } else if (Math.abs(mouse.y - from.y) >= Math.abs(mouse.x - from.x)) {
                if (DisplayControl.brightnessAvailable)
                    DisplayControl.setBrightness(Math.round(Math.max(5, Math.min(100,
                        DisplayControl.brightness + (last.y - mouse.y) / scene.reach * 60))))
            } else if (NightLightSettings.available) {
                scene.draftKelvin = Math.round(Math.max(2000, Math.min(6500,
                    scene.kelvin - (mouse.x - last.x) / scene.reach * 2500)))
                NightLightSettings.preview(scene.draftKelvin)
            }
            last = Qt.point(mouse.x, mouse.y)
        }
        onReleased: {
            if (!NightLightSettings.available)
                return
            if (!moved) {
                if (held === "centre") {
                    const on = !NightLightSettings.running
                    NightLightSettings.setNow(on)
                    scene.say(on ? qsTr("Couleurs chaudes, tout de suite.") : qsTr("La veilleuse reprend son rythme."))
                }
                return
            }
            if (scene.draftEvening >= 0 || scene.draftMorning >= 0) {
                const evening = scene.clock(scene.evening), morning = scene.clock(scene.morning)
                NightLightSettings.setMode("Times")
                NightLightSettings.setEveningBegin(evening)
                NightLightSettings.setMorningBegin(morning)
                NightLightSettings.setActive(true)
            }
            if (scene.draftKelvin >= 0) {
                NightLightSettings.stopPreview()
                NightLightSettings.setTemperature(scene.draftKelvin)
            }
            scene.draftEvening = -1
            scene.draftMorning = -1
            scene.draftKelvin = -1
        }
    }
}
