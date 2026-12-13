import QtQuick

// Nashi Flow arrêté sur une image : même ciel et mêmes nébuleuses que
// ui/wallpaper/flow.frag, avec des étoiles posées. Utilisé par le bureau sous
// Flow, par l'accueil et par les aperçus de Réglages (à n'importe quelle
// taille).
Item {
    id: wallpaper

    // La version claire de Flow
    property bool light: false
    // Heure de la journée, ou -1 pour la nuit
    property real hour: -1

    readonly property var colors: Theme.skyColors(light, Theme.accentColor, hour)

    implicitWidth: 1280
    implicitHeight: 720
    clip: true

    onColorsChanged: canvas.requestPaint()

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: wallpaper.colors.top }
            GradientStop { position: 1; color: wallpaper.colors.bottom }
        }
    }

    Canvas {
        id: canvas

        anchors.fill: parent

        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            const w = width, h = height, s = Math.max(w, h)
            const rgba = (c, a) => "rgba(" + Math.round(c.r * 255) + "," + Math.round(c.g * 255) + ","
                + Math.round(c.b * 255) + "," + a + ")"

            const places = [[0.22, 0.72, 0.38, 0.13], [0.78, 0.28, 0.32, 0.1], [0.55, 0.9, 0.3, 0.09]]
            places.forEach((place, i) => {
                const x = w * place[0], y = h * place[1], r = s * place[2]
                const glow = ctx.createRadialGradient(x, y, 0, x, y, r)
                glow.addColorStop(0, rgba(wallpaper.colors.clouds[i], place[3] * (wallpaper.light ? 1.6 : 1)))
                glow.addColorStop(1, rgba(wallpaper.colors.clouds[i], 0))
                ctx.fillStyle = glow
                ctx.fillRect(x - r, y - r, r * 2, r * 2)
            })

            // Toujours les mêmes étoiles
            let seed = 7
            const random = () => (seed = seed * 16807 % 2147483647) / 2147483647
            const count = Math.max(40, Math.min(900, Math.round(w * h / 2600)))
            const tone = wallpaper.light ? "#6b5bb8" : "#ebe8ff"
            for (let i = 0; i < count; ++i) {
                const x = random() * w, y = random() * h, z = Math.pow(random(), 2)
                ctx.globalAlpha = wallpaper.colors.brightness * (0.3 + z * 0.7)
                ctx.fillStyle = random() < 0.22 ? Theme.accentColor : tone
                ctx.beginPath()
                ctx.arc(x, y, 0.35 + z * Math.min(1.6, s / 500), 0, 2 * Math.PI)
                ctx.fill()
            }
        }
    }
}
