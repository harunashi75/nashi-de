pragma ComponentBehavior: Bound

import QtQuick
import NashiUI
import NashiKit

// Nashi Flow : un univers. Les étoiles s'écartent de la souris, un clic
// maintenu ouvre un trou noir, une notification passe en comète. Chargé par
// DesktopBackground via un Loader, par-dessus le fond fixe NWallpaper, qui
// reste visible en rendu logiciel.
Item {
    id: flow

    // Bureau caché par une fenêtre : l'animation s'arrête
    property bool covered: false

    readonly property bool animate:
        !covered && !Theme.reduceMotion && !Theme.calmInterface

    // L'heure, en heures décimales
    property real hour: currentHour()
    function currentHour() {
        const now = new Date()
        return now.getHours() + now.getMinutes() / 60
    }

    readonly property var tones: Theme.skyColors(Theme.flowLight, Theme.accentColor,
        ThemeManager.skyFollowsHour ? hour : -1)

    Timer {
        interval: 60000
        repeat: true
        triggeredOnStart: true
        running: ThemeManager.skyFollowsHour
        onTriggered: flow.hour = flow.currentHour()
    }

    ShaderEffect {
        id: sky

        anchors.fill: parent

        // Lues par le shader
        readonly property real itemWidth: width
        readonly property real itemHeight: height
        readonly property real lookX: stars.look.x
        readonly property real lookY: stars.look.y
        readonly property bool light: Theme.flowLight
        property real time: 0
        property color topColor: flow.tones.top
        property color bottomColor: flow.tones.bottom
        property color cloud0: flow.tones.clouds[0]
        property color cloud1: flow.tones.clouds[1]
        property color cloud2: flow.tones.clouds[2]

        Behavior on topColor { ColorAnimation { duration: Theme.motionSlow } }
        Behavior on bottomColor { ColorAnimation { duration: Theme.motionSlow } }
        Behavior on cloud0 { ColorAnimation { duration: Theme.motionSlow } }
        Behavior on cloud1 { ColorAnimation { duration: Theme.motionSlow } }
        Behavior on cloud2 { ColorAnimation { duration: Theme.motionSlow } }

        fragmentShader: Qt.resolvedUrl("flow.frag.qsb")
        blending: false
    }

    StarField {
        id: stars

        anchors.fill: parent
        tint: Theme.accentColor
        light: Theme.flowLight
        brightness: flow.tones.brightness
        pointer: mouse.point.position
        hovering: mouse.hovered && flow.animate
    }

    HoverHandler {
        id: mouse
    }

    // Un simple clic ne fait rien : le trou noir s'ouvre si on insiste
    PointHandler {
        acceptedButtons: Qt.LeftButton
        enabled: flow.animate
        onActiveChanged: {
            if (active) {
                longPress.restart()
            } else {
                longPress.stop()
                stars.holding = false
            }
        }
    }
    Timer {
        id: longPress
        interval: 350
        onTriggered: stars.holding = true
    }

    property real lastTick: 0

    // 30 images par seconde au repos, 60 quand la souris joue avec le ciel
    Timer {
        interval: mouse.hovered ? 16 : 33
        repeat: true
        running: flow.animate && flow.visible
        onRunningChanged: flow.lastTick = 0
        onTriggered: {
            const now = Date.now()
            const elapsed = flow.lastTick > 0 ? Math.min(100, now - flow.lastTick) : interval
            flow.lastTick = now
            stars.advance(elapsed / 1000)
            // Les nébuleuses retombent sur elles-mêmes après 200 π secondes
            sky.time = (sky.time + elapsed / 1000) % (200 * Math.PI)
        }
    }

    // Comètes : étoiles filantes au hasard, et les notifications
    Component {
        id: cometComponent

        Item {
            id: comet

            property string text: ""
            readonly property real length: text ? 190 : 90
            readonly property real slope: text ? 0.12 : 0.45

            NumberAnimation on x {
                to: comet.text ? flow.width + 220 : comet.x + 600
                duration: comet.text ? Math.max(4000, (flow.width - comet.x) * 5.5) : 900
                onFinished: comet.destroy()
            }
            NumberAnimation on y {
                to: comet.y + (comet.text ? (flow.width - comet.x) * comet.slope : 600 * comet.slope)
                duration: comet.text ? Math.max(4000, (flow.width - comet.x) * 5.5) : 900
            }
            NumberAnimation on opacity {
                running: comet.text === ""
                from: 1
                to: 0
                duration: 900
                easing.type: Easing.InQuad
            }

            Rectangle {
                x: -width
                y: -height / 2
                width: comet.length
                height: comet.text ? 3 : 1.5
                transformOrigin: Item.Right
                rotation: Math.atan(comet.slope) * 180 / Math.PI
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0; color: "transparent" }
                    GradientStop { position: 1; color: Theme.hue(0.95) }
                }
            }
            Rectangle {
                visible: comet.text !== ""
                x: -5
                y: -5
                width: 10
                height: 10
                radius: 5
                color: Theme.hue(1)
            }
            Text {
                visible: comet.text !== ""
                x: 14
                y: -height - 2
                textFormat: Text.PlainText
                text: comet.text
                color: Theme.flowLight ? "#1a1530" : "#f3f0ff"
                font.pixelSize: 13
            }
        }
    }

    function launch(text) {
        cometComponent.createObject(flow, {
            text: text,
            x: text ? -20 : Math.random() * width,
            y: height * (text ? 0.16 + Math.random() * 0.25 : Math.random() * 0.5)
        })
    }

    Timer {
        interval: 6000
        repeat: true
        running: flow.animate && flow.visible && !flow.tones.day
        onTriggered: {
            interval = 3000 + Math.random() * 9000
            flow.launch("")
        }
    }

    Connections {
        target: NotificationManager
        function onNotificationAdded(notification) {
            if (flow.animate && !ThemeManager.doNotDisturb)
                flow.launch(String(notification.summary ?? "").slice(0, 60))
        }
    }
}
