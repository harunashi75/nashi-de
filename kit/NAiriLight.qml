import QtQuick
import QtQuick.Shapes

// Airi en Calme : une petite lumière et deux yeux. Elle respire, flotte un
// peu, cligne des yeux de temps en temps, regarde le pointeur ou la ligne où
// l'on écrit, se vexe d'une erreur et sourit quand on entre. Maquette :
// design/calme/ecrans.html.
//
// Ne dépend que de QtQuick : l'écran de connexion, le verrouillage (chargé par
// KScreenLocker) et le démarrage l'utilisent aussi.
//
// mood : "idle", "sleep", "happy" ou "sad". listen() : un instant d'écoute
// (on vient de taper un caractère).
Item {
    id: airi

    property real size: 72
    property string mood: "idle"
    // Faux : immobile (mouvement réduit, contraste renforcé)
    property bool animated: true
    // Regard, de -1 à 1 sur chaque axe
    property real lookX: 0
    property real lookY: 0
    // Anneau de chargement, de 0 à 1 ; négatif : pas d'anneau
    property real progress: -1

    property color light: "#e3c27e"
    property color ink: "#ecebe8"
    property color background: "#0c0c0d"
    property color bad: "#e08a8a"

    readonly property bool asleep: mood === "sleep"
    readonly property bool happy: mood === "happy"
    readonly property bool sad: mood === "sad"

    // Écoute : le halo s'élargit un instant et les yeux regardent en bas
    function listen() {
        if (!animated)
            return
        glance = 1
        glanceTimer.restart()
        listening.restart()
    }

    function mix(a, b, t) {
        return Qt.rgba(a.r * t + b.r * (1 - t), a.g * t + b.g * (1 - t), a.b * t + b.b * (1 - t), 1)
    }
    function alpha(c, a) {
        return Qt.rgba(c.r, c.g, c.b, a)
    }

    implicitWidth: size
    implicitHeight: size
    width: size
    height: size

    // États animés
    property real breath: 0
    property real float: 0
    property real pulse: 1
    property real shakeX: 0
    property bool blinking: false
    property real glance: 0

    SequentialAnimation on breath {
        running: airi.animated && airi.visible
        loops: Animation.Infinite
        NumberAnimation { to: 1; duration: airi.asleep ? 4500 : 2750; easing.type: Easing.InOutSine }
        NumberAnimation { to: 0; duration: airi.asleep ? 4500 : 2750; easing.type: Easing.InOutSine }
    }
    SequentialAnimation on float {
        running: airi.animated && airi.visible
        loops: Animation.Infinite
        NumberAnimation { to: 1; duration: 3500; easing.type: Easing.InOutSine }
        NumberAnimation { to: 0; duration: 3500; easing.type: Easing.InOutSine }
    }
    SequentialAnimation {
        id: listening
        NumberAnimation { target: airi; property: "pulse"; to: 1.25; duration: 440; easing.type: Easing.OutCubic }
        NumberAnimation { target: airi; property: "pulse"; to: 1; duration: 660; easing.type: Easing.InOutSine }
    }
    Timer {
        id: glanceTimer
        interval: 1100
        onTriggered: airi.glance = 0
    }
    SequentialAnimation {
        id: shake
        NumberAnimation { target: airi; property: "shakeX"; to: -5; duration: 110 }
        NumberAnimation { target: airi; property: "shakeX"; to: 5; duration: 225 }
        NumberAnimation { target: airi; property: "shakeX"; to: 0; duration: 115 }
    }
    onMoodChanged: if (sad && animated) shake.restart()

    // Un clignement de temps en temps, jamais en dormant
    Timer {
        interval: 2600 + Math.random() * 3600
        running: airi.animated && airi.visible && !airi.asleep
        repeat: true
        onTriggered: {
            interval = 2600 + Math.random() * 3600
            if (Math.random() < 0.5) {
                airi.blinking = true
                unblink.restart()
            }
        }
    }
    Timer {
        id: unblink
        interval: 130
        onTriggered: airi.blinking = false
    }

    transform: Translate { x: airi.shakeX }

    // Le halo
    Shape {
        id: glow

        readonly property real radius: airi.size * 1.1
        anchors.centerIn: parent
        width: radius * 2
        height: radius * 2
        preferredRendererType: Shape.CurveRenderer
        scale: (0.92 + 0.14 * airi.breath) * airi.pulse
        opacity: (0.55 + 0.45 * airi.breath) * (airi.asleep ? 0.55 : 1)

        ShapePath {
            strokeWidth: -1
            fillGradient: RadialGradient {
                centerX: glow.radius
                centerY: glow.radius
                centerRadius: glow.radius
                focalX: glow.radius
                focalY: glow.radius
                GradientStop { position: 0; color: airi.alpha(airi.light, 0.32) }
                GradientStop { position: 0.54; color: airi.alpha(airi.light, 0.1) }
                GradientStop { position: 0.93; color: airi.alpha(airi.light, 0) }
            }
            PathAngleArc {
                centerX: glow.radius
                centerY: glow.radius
                radiusX: glow.radius
                radiusY: glow.radius
                sweepAngle: 360
            }
        }
    }

    Item {
        id: body

        anchors.fill: parent
        transform: Translate { y: -3 * airi.float }

        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeWidth: 1
                strokeColor: airi.sad ? airi.alpha(airi.bad, 0.55) : airi.alpha(airi.light, 0.45)
                fillGradient: RadialGradient {
                    centerX: airi.size * 0.42
                    centerY: airi.size * 0.36
                    centerRadius: airi.size * 0.864
                    focalX: airi.size * 0.42
                    focalY: airi.size * 0.36
                    GradientStop { position: 0; color: airi.mix(airi.light, airi.background, 0.3) }
                    GradientStop { position: 0.7; color: airi.mix(airi.light, airi.background, 0.12) }
                }
                PathAngleArc {
                    centerX: airi.size / 2
                    centerY: airi.size / 2
                    radiusX: airi.size / 2 - 0.5
                    radiusY: airi.size / 2 - 0.5
                    sweepAngle: 360
                }
            }
        }

        // Les yeux
        Row {
            id: eyes

            readonly property real reach: airi.size * 0.05
            x: (airi.size - width) / 2 + (airi.glance > 0 ? 0 : airi.lookX * reach)
            y: airi.size * 0.47 - height / 2 + (airi.glance > 0 ? airi.size * 0.06 : airi.lookY * reach)
            spacing: airi.size * 0.17
            Behavior on x { enabled: airi.animated; NumberAnimation { duration: 500; easing.type: Easing.OutCubic } }
            Behavior on y { enabled: airi.animated; NumberAnimation { duration: 500; easing.type: Easing.OutCubic } }

            Repeater {
                model: 2

                Item {
                    width: airi.size * 0.13
                    height: airi.size * 0.2

                    Rectangle {
                        visible: !airi.happy
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: airi.size * 0.07
                        height: airi.blinking || airi.asleep ? 2
                              : airi.sad ? airi.size * 0.1 : airi.size * 0.2
                        y: (parent.height - height) / 2 + (airi.asleep ? 2 : airi.sad ? 3 : 0)
                        radius: width / 2
                        color: airi.ink
                        Behavior on height { enabled: airi.animated; NumberAnimation { duration: 250 } }
                    }

                    // Content : des yeux en arc
                    Shape {
                        visible: airi.happy
                        anchors.centerIn: parent
                        width: airi.size * 0.13
                        height: airi.size * 0.08
                        preferredRendererType: Shape.CurveRenderer

                        ShapePath {
                            strokeWidth: 2
                            strokeColor: airi.ink
                            fillColor: "transparent"
                            capStyle: ShapePath.RoundCap
                            startX: 1
                            startY: airi.size * 0.08
                            PathArc {
                                x: airi.size * 0.13 - 1
                                y: airi.size * 0.08
                                radiusX: airi.size * 0.065 - 1
                                radiusY: airi.size * 0.08 - 1
                            }
                        }
                    }
                }
            }
        }
    }

    // L'anneau de chargement (démarrage)
    Shape {
        id: ring

        property real shown: Math.max(0, Math.min(1, airi.progress))
        Behavior on shown { enabled: airi.animated; NumberAnimation { duration: 1000; easing.type: Easing.InOutSine } }

        visible: airi.progress >= 0
        anchors.centerIn: parent
        width: airi.size + 28
        height: airi.size + 28
        opacity: 0.55
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeWidth: 1
            strokeColor: airi.light
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            PathAngleArc {
                centerX: ring.width / 2
                centerY: ring.height / 2
                radiusX: ring.width / 2 - 1
                radiusY: ring.height / 2 - 1
                startAngle: -90
                sweepAngle: 360 * ring.shown
            }
        }
    }
}
