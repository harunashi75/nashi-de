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

    // Teintes de l'accent : elles glissent quand il change
    readonly property var tones: Theme.flowColors(light, Theme.accentColor)
    property color topColor: tones.top
    property color bottomColor: tones.bottom
    property color auraColor: tones.aura
    property color ribbon0: tones.ribbons[0]
    property color ribbon1: tones.ribbons[1]
    property color ribbon2: tones.ribbons[2]
    property color ribbon3: tones.ribbons[3]

    Behavior on topColor { ColorAnimation { duration: Theme.motionSlow } }
    Behavior on bottomColor { ColorAnimation { duration: Theme.motionSlow } }
    Behavior on auraColor { ColorAnimation { duration: Theme.motionSlow } }
    Behavior on ribbon0 { ColorAnimation { duration: Theme.motionSlow } }
    Behavior on ribbon1 { ColorAnimation { duration: Theme.motionSlow } }
    Behavior on ribbon2 { ColorAnimation { duration: Theme.motionSlow } }
    Behavior on ribbon3 { ColorAnimation { duration: Theme.motionSlow } }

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
