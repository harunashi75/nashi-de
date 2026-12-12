import QtQuick

import NashiKit

// Base d'un astre d'Orbite. « compact » : sa miniature, qui montre son état ;
// sinon la scène où on le façonne à la main.
Item {
    id: scene

    property bool compact: true
    // Secondes écoulées, pour le mouvement (figé si le mouvement est réduit)
    property real t: 0

    property string name: ""
    property string help: ""
    property string status: ""
    // Page classique qui donne tous les détails
    property string page: ""

    // Dessin : (contexte, largeur, hauteur)
    property var painter: null

    // Rayon de la scène
    readonly property real reach: compact ? Math.min(width, height) / 2
                                          : Math.max(60, Math.min(width * 0.3, (height - 90) / 2, 230))

    // Juste avant un changement : l'état est gardé pour remonter le temps
    signal remember(string what)
    // Ce qu'Airi en dit
    signal say(string text)
    // Ouvrir une page classique
    signal details(string page)

    // Couleur dérivée de l'accent : décalage de teinte (en tours) et opacité
    function tint(alpha, shift) {
        const c = Theme.accentColor
        return Qt.hsla((Math.max(0, c.hslHue) + (shift || 0) + 1) % 1, 0.9, Theme.darkMode ? 0.74 : 0.55, alpha)
    }
    function disc(ctx, x, y, r, color) {
        ctx.fillStyle = color
        ctx.beginPath()
        ctx.arc(x, y, Math.max(0, r), 0, 2 * Math.PI)
        ctx.fill()
    }
    function glow(ctx, x, y, r, alpha, shift) {
        const g = ctx.createRadialGradient(x, y, 0, x, y, Math.max(1, r))
        g.addColorStop(0, tint(alpha, shift))
        g.addColorStop(1, tint(0, shift))
        disc(ctx, x, y, r, g)
    }
    function wave(ctx, x, y, r, amplitude, time, shift, lobes) {
        ctx.beginPath()
        for (let i = 0; i <= 96; ++i) {
            const a = i / 96 * 2 * Math.PI
            const q = r + Math.sin(a * lobes + time * 2) * amplitude + Math.sin(a * (lobes - 3) - time * 3) * amplitude * 0.6
            if (i === 0)
                ctx.moveTo(x + Math.cos(a) * q, y + Math.sin(a) * q)
            else
                ctx.lineTo(x + Math.cos(a) * q, y + Math.sin(a) * q)
        }
        ctx.closePath()
        ctx.strokeStyle = tint(0.75, shift)
        ctx.lineWidth = 1.6
        ctx.stroke()
    }
    function repaint() {
        canvas.requestPaint()
    }

    onTChanged: repaint()
    onStatusChanged: repaint()

    Canvas {
        id: canvas

        anchors.fill: parent
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            if (scene.painter)
                scene.painter(ctx, width, height)
        }
    }
}
