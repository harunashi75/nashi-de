import QtQuick

// Un astre : disque qui luit, teinté d'après l'accent. On le place par son
// centre (cx, cy) ; ce qu'on y met est centré dessus.
Item {
    id: orb

    property real cx: 0
    property real cy: 0
    property real radius: 24
    // Décalage de teinte depuis l'accent, en tours
    property real hue: 0
    property real strength: 0.2
    property bool selected: false

    x: cx - radius
    y: cy - radius
    width: radius * 2
    height: radius * 2

    readonly property color tone: Theme.hue(1, hue)

    Canvas {
        id: halo

        anchors.centerIn: parent
        width: orb.radius * 4
        height: width

        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            const c = width / 2
            const g = ctx.createRadialGradient(c, c, 0, c, c, Math.max(1, c))
            g.addColorStop(0, Theme.hue(0.4, orb.hue))
            g.addColorStop(1, Theme.hue(0, orb.hue))
            ctx.fillStyle = g
            ctx.fillRect(0, 0, width, height)
        }

        Connections {
            target: orb
            function onHueChanged() { halo.requestPaint() }
        }
        Connections {
            target: Theme
            function onAccentColorChanged() { halo.requestPaint() }
            function onDarkModeChanged() { halo.requestPaint() }
        }
    }

    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: Theme.withAlpha(orb.tone, orb.selected ? 0.45 : orb.strength)
        border.width: orb.selected ? 2 : 1
        border.color: Theme.withAlpha(orb.tone, 0.8)
    }
}
