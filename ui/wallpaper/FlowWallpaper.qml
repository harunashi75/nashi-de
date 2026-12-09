import QtQuick
import NashiUI
import NashiKit

// Nashi Flow : le fond animé, un shader (flow.frag) sans moteur web.
// Chargé par DesktopBackground via un Loader, par-dessus le fond fixe
// NWallpaper, qui reste visible en rendu logiciel.
ShaderEffect {
    id: flow

    // Bureau caché par une fenêtre : l'animation s'arrête
    property bool covered: false

    readonly property bool animate:
        !covered && !Theme.reduceMotion && !Theme.calmInterface

    // Lues par le shader
    readonly property bool light: Theme.flowLight
    readonly property real itemWidth: width
    readonly property real itemHeight: height
    property real time: 0

    property real lastTick: 0

    fragmentShader: Qt.resolvedUrl("flow.frag.qsb")
    blending: false

    // 30 images par seconde suffisent à un mouvement aussi lent
    Timer {
        interval: 33
        repeat: true
        running: flow.animate && flow.visible
        onRunningChanged: flow.lastTick = 0
        onTriggered: {
            const now = Date.now()
            const elapsed = flow.lastTick > 0 ? Math.min(100, now - flow.lastTick) : 33
            flow.lastTick = now
            // Toutes les ondes retombent sur elles-mêmes après 400 π
            flow.time = (flow.time + elapsed * 0.000405) % (400 * Math.PI)
        }
    }
}
