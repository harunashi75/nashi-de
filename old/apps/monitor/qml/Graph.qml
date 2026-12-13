import QtQuick
import NashiKit

// Courbe des dernières mesures (la plus récente à droite), avec la
// grille des maquettes. Échelle de 0 à 100, ou automatique.
Item {
    id: graph

    property var values: []
    property var values2: []
    property bool fixedScale: true
    // Plus petite échelle automatique (octets/s)
    property real minimumScale: 1024
    property int samples: 60
    property color color: Theme.accentColor
    property color color2: Theme.accentSecondaryColor
    property bool grid: true
    property color background: Theme.panelColor
    property int radius: Theme.radiusSmall - 4
    readonly property real maximum: {
        if (fixedScale)
            return 100
        let top = minimumScale
        for (const value of values)
            top = Math.max(top, value)
        for (const value of values2)
            top = Math.max(top, value)
        return Fmt.niceMax(top)
    }

    implicitHeight: 120

    onValuesChanged: canvas.requestPaint()
    onValues2Changed: canvas.requestPaint()
    onMaximumChanged: canvas.requestPaint()
    onColorChanged: canvas.requestPaint()
    onColor2Changed: canvas.requestPaint()
    onBackgroundChanged: canvas.requestPaint()
    onWidthChanged: canvas.requestPaint()
    onHeightChanged: canvas.requestPaint()
    Connections {
        target: Theme
        function onDarkModeChanged() { canvas.requestPaint() }
    }

    Canvas {
        id: canvas

        anchors.fill: parent
        renderTarget: Canvas.Image

        function series(ctx, data, line, fill) {
            if (data.length < 2)
                return
            const step = width / (graph.samples - 1)
            const x = i => width - (data.length - 1 - i) * step
            const y = value => height - 1 - Math.min(1, value / graph.maximum) * (height - 2)

            ctx.beginPath()
            ctx.moveTo(x(0), height)
            for (let i = 0; i < data.length; ++i)
                ctx.lineTo(x(i), y(data[i]))
            ctx.lineTo(x(data.length - 1), height)
            ctx.closePath()
            ctx.fillStyle = fill
            ctx.fill()

            ctx.beginPath()
            for (let i = 0; i < data.length; ++i) {
                if (i === 0)
                    ctx.moveTo(x(i), y(data[i]))
                else
                    ctx.lineTo(x(i), y(data[i]))
            }
            ctx.strokeStyle = line
            ctx.lineWidth = 1.6
            ctx.lineJoin = "round"
            ctx.stroke()
        }

        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            ctx.save()
            ctx.beginPath()
            ctx.roundedRect(0, 0, width, height, graph.radius, graph.radius)
            ctx.clip()

            ctx.fillStyle = graph.background
            ctx.fillRect(0, 0, width, height)

            if (graph.grid) {
                ctx.strokeStyle = Theme.hairlineColor
                ctx.lineWidth = 1
                ctx.beginPath()
                for (let i = 1; i < 4; ++i) {
                    ctx.moveTo(0, Math.round(height * i / 4) + 0.5)
                    ctx.lineTo(width, Math.round(height * i / 4) + 0.5)
                }
                for (let i = 1; i < 6; ++i) {
                    ctx.moveTo(Math.round(width * i / 6) + 0.5, 0)
                    ctx.lineTo(Math.round(width * i / 6) + 0.5, height)
                }
                ctx.stroke()
            }

            series(ctx, graph.values, graph.color, Qt.rgba(graph.color.r, graph.color.g, graph.color.b, 0.28))
            series(ctx, graph.values2, graph.color2, Qt.rgba(graph.color2.r, graph.color2.g, graph.color2.b, 0.2))
            ctx.restore()
        }
    }
}
