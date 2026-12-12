import QtQuick
import QtQuick.Shapes
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Indicateur temporaire au-dessus du dock : un horizon qui se lève (style
// actuel), ou la pastille classique avec le panneau traditionnel.
Window {
    id: osdWindow

    // Pastille visible (la fenêtre reste ouverte pendant le fondu)
    property bool shown: false

    // Hauteur à laisser libre en bas (place du dock)
    property int bottomOffset: 90

    property string mode: "volume"
    property int hardwareValue: 0

    function show(mode, value) {
        osdWindow.mode = mode
        osdWindow.hardwareValue = value ?? 0
        shown = true
        hideTimer.restart()
    }

    readonly property int level: mode === "volume" ? AudioControl.volume : hardwareValue
    readonly property bool muted: mode === "volume" && AudioControl.muted

    // Panneau Vision : l'horizon ; sinon la pastille classique
    readonly property bool vision: ThemeManager.topStyle === "vision"

    readonly property string iconName: mode === "brightness" ? "display-brightness-symbolic"
        : mode === "microphone"
            ? (level ? "audio-input-microphone-symbolic" : "microphone-sensitivity-muted-symbolic")
        : muted || level === 0 ? "audio-volume-muted-symbolic"
        : level < 34 ? "audio-volume-low-symbolic"
        : level < 67 ? "audio-volume-medium-symbolic"
        : "audio-volume-high-symbolic"

    // Part remplie de la jauge, de 0 à 1
    readonly property real fraction: muted ? 0 : Math.max(0, Math.min(100, level)) / 100

    readonly property Item card: vision ? horizon : classicCard

    visible: shown || card.opacity > 0
    title: "Nashi OSD"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowTransparentForInput
    transientParent: null

    width: card.width
    height: card.height + 20

    // Le dock ne réserve sa place qu'en mode « toujours visible » : on
    // ignore les zones réservées (-1) et on compte sa hauteur nous-mêmes.
    LayerShell.Window.scope: "nashi-osd"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors: LayerShell.Window.AnchorBottom
    LayerShell.Window.margins.bottom: bottomOffset
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityNone

    Timer {
        id: hideTimer

        interval: 1700
        onTriggered: osdWindow.shown = false
    }

    Rectangle {
        id: classicCard

        visible: !osdWindow.vision

        width: 250
        height: 46

        y: osdWindow.shown ? 0 : 20

        radius: 22

        color: Theme.controlColor
        border.color: Theme.borderColor
        border.width: 1

        opacity: osdWindow.shown ? 1 : 0

        Behavior on opacity {
            NumberAnimation {
                duration: 200 * Theme.motionScale
            }
        }

        Behavior on y {
            NumberAnimation {
                duration: 200 * Theme.motionScale
                easing.type: Easing.OutCubic
            }
        }

        Row {
            anchors.fill: parent
            anchors.leftMargin: 16
            anchors.rightMargin: 16

            spacing: 10

            NIcon {
                anchors.verticalCenter: parent.verticalCenter

                name: osdWindow.iconName
                tint: Theme.textColor
                size: 18
            }

            // Barre
            Rectangle {
                id: bar

                visible: osdWindow.mode !== "microphone"
                anchors.verticalCenter: parent.verticalCenter

                width: parent.width - 18 - valueText.width - 2 * parent.spacing
                height: 7
                radius: 4

                color: Theme.panelCardColor

                Rectangle {
                    width: bar.width * osdWindow.fraction
                    height: parent.height
                    radius: parent.radius

                    color: Theme.accentColor

                    Behavior on width {
                        NumberAnimation {
                            duration: 120 * Theme.motionScale
                        }
                    }
                }
            }

            Text {
                id: valueText

                anchors.verticalCenter: parent.verticalCenter

                width: osdWindow.mode === "microphone" ? implicitWidth : 50
                horizontalAlignment: osdWindow.mode === "microphone" ? Text.AlignLeft : Text.AlignRight

                text: osdWindow.mode === "microphone"
                    ? (osdWindow.level ? qsTr("Micro réactivé") : qsTr("Micro coupé"))
                    : osdWindow.muted ? "—" : qsTr("%1 %").arg(osdWindow.level)
                color: Theme.textColor
                font.pixelSize: 13
                font.weight: Font.Bold
            }
        }
    }

    Item {
        id: horizon

        readonly property real reach: 190
        readonly property real centreX: width / 2
        readonly property real centreY: 46 + reach
        // L'arc, en degrés
        readonly property real from: -147.6
        readonly property real sweep: 115.2

        readonly property bool silent: osdWindow.muted || (osdWindow.mode === "microphone" && !osdWindow.level)
        readonly property color tone: silent ? "#ff7a9c"
            : osdWindow.mode === "brightness" ? "#f0c96f" : "#72d5ea"
        property real filled: osdWindow.mode === "microphone" ? (osdWindow.level ? 1 : 0) : osdWindow.fraction
        Behavior on filled { NumberAnimation { duration: 140 * Theme.motionScale } }
        readonly property real angle: (from + sweep * filled) * Math.PI / 180

        property real time: 0
        Timer {
            interval: 50
            repeat: true
            running: horizon.visible && osdWindow.shown && !Theme.reduceMotion
            onTriggered: horizon.time += 0.05
        }

        visible: osdWindow.vision
        width: 440
        height: 160
        y: osdWindow.shown ? 0 : 60
        opacity: osdWindow.shown ? 1 : 0

        Behavior on opacity {
            NumberAnimation { duration: Theme.motionFast }
        }
        Behavior on y {
            NumberAnimation { duration: Theme.motionNormal; easing.type: Easing.OutCubic }
        }

        // Une lueur sombre derrière, pour rester lisible sur tout fond : un
        // rond aplati, qui s'efface avant les bords
        Shape {
            x: horizon.centreX - 100
            y: -20
            width: 200
            height: 200
            transform: Scale { origin.x: 100; origin.y: 100; xScale: 2.2; yScale: 0.9 }

            ShapePath {
                strokeWidth: -1
                fillGradient: RadialGradient {
                    centerX: 100
                    centerY: 100
                    focalX: centerX
                    focalY: centerY
                    centerRadius: 100
                    GradientStop { position: 0; color: Theme.withAlpha(Theme.basePanelColor, 0.94) }
                    GradientStop { position: 0.6; color: Theme.withAlpha(Theme.basePanelColor, 0.72) }
                    GradientStop { position: 1; color: Theme.withAlpha(Theme.basePanelColor, 0) }
                }
                PathAngleArc { centerX: 100; centerY: 100; radiusX: 100; radiusY: 100; sweepAngle: 360 }
            }
        }

        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeWidth: 7
                strokeColor: Theme.withAlpha(horizon.tone, 0.22)
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                PathAngleArc {
                    centerX: horizon.centreX; centerY: horizon.centreY
                    radiusX: horizon.reach; radiusY: horizon.reach
                    startAngle: horizon.from; sweepAngle: horizon.sweep
                }
            }
            ShapePath {
                strokeWidth: 7
                strokeColor: horizon.filled > 0.005 ? horizon.tone : "transparent"
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                PathAngleArc {
                    centerX: horizon.centreX; centerY: horizon.centreY
                    radiusX: horizon.reach; radiusY: horizon.reach
                    startAngle: horizon.from; sweepAngle: horizon.sweep * horizon.filled
                }
            }
        }

        // Le son fait vibrer des étoiles au-dessus de l'arc
        Repeater {
            model: 28

            delegate: Rectangle {
                required property int index
                readonly property real at: (horizon.from + horizon.sweep * index / 27) * Math.PI / 180
                readonly property real away: horizon.reach + 13
                    + Math.abs(Math.sin(horizon.time * 9 + index * 1.9)) * 16 * horizon.filled

                visible: osdWindow.mode === "volume" && !horizon.silent && index / 27 <= horizon.filled
                x: horizon.centreX + Math.cos(at) * away - 1.6
                y: horizon.centreY + Math.sin(at) * away - 1.6
                width: 3.2
                height: width
                radius: 1.6
                color: horizon.tone
                opacity: 0.85
            }
        }

        // L'étoile au bout de l'arc ; ses rayons pour la luminosité
        Item {
            x: horizon.centreX + Math.cos(horizon.angle) * horizon.reach
            y: horizon.centreY + Math.sin(horizon.angle) * horizon.reach
            visible: osdWindow.mode !== "microphone"

            Repeater {
                model: osdWindow.mode === "brightness" ? 8 : 0

                delegate: Rectangle {
                    required property int index

                    y: -1
                    x: 15
                    width: 2 + horizon.filled * 11
                    height: 2
                    radius: 1
                    color: horizon.tone
                    transform: Rotation { origin.x: -15; origin.y: 1; angle: index * 45 + horizon.time * 40 }
                }
            }
            Rectangle {
                x: -18; y: -18; width: 36; height: 36; radius: 18
                color: Theme.withAlpha(horizon.tone, 0.32)
            }
            Rectangle {
                x: -10; y: -10; width: 20; height: 20; radius: 10
                color: "#ffffff"
                border.color: horizon.tone
                border.width: Theme.darkMode ? 0 : 2
            }
        }

        NAiri {
            x: horizon.centreX - 112 - width / 2
            y: 110 - height / 2
            width: 52
            animated: osdWindow.shown && !Theme.reduceMotion
            mood: horizon.silent ? "sleep" : "listening"
        }

        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 66

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: osdWindow.mode === "microphone"
                    ? (osdWindow.level ? qsTr("Micro réactivé") : qsTr("Micro coupé"))
                    : osdWindow.muted ? qsTr("Muet")
                    : qsTr("%1 %").arg(osdWindow.level)
                color: Theme.textColor
                font {
                    family: "Ubuntu"
                    weight: Font.Light
                    pixelSize: osdWindow.mode === "microphone" ? 24 : 34
                    features: { "tnum": 1 }
                }
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: osdWindow.mode === "brightness" ? qsTr("LUMINOSITÉ")
                    : osdWindow.mode === "microphone" ? qsTr("MICRO")
                    : qsTr("VOLUME")
                color: Theme.subtleTextColor
                font { family: "Ubuntu"; pixelSize: 11; letterSpacing: 2.4 }
            }
        }
    }
}
