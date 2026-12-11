import QtQuick
import QtQuick.Effects
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Indicateur temporaire au-dessus du dock.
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

    // Panneau Vision : la carte de la maquette ; sinon la pastille classique
    readonly property bool vision: ThemeManager.topStyle === "vision"

    // Marge autour de la carte Vision, pour son ombre
    readonly property int halo: vision ? 36 : 0

    readonly property string iconName: mode === "brightness" ? "display-brightness-symbolic"
        : mode === "microphone"
            ? (level ? "audio-input-microphone-symbolic" : "microphone-sensitivity-muted-symbolic")
        : muted || level === 0 ? "audio-volume-muted-symbolic"
        : level < 34 ? "audio-volume-low-symbolic"
        : level < 67 ? "audio-volume-medium-symbolic"
        : "audio-volume-high-symbolic"

    // Part remplie de la jauge, de 0 à 1
    readonly property real fraction: muted ? 0 : Math.max(0, Math.min(100, level)) / 100

    readonly property Item card: vision ? visionCard : classicCard

    visible: shown || card.opacity > 0
    title: "Nashi OSD"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowTransparentForInput
    transientParent: null

    width: card.width + 2 * halo
    height: card.height + 20 + halo

    // Le dock ne réserve sa place qu'en mode « toujours visible » : on
    // ignore les zones réservées (-1) et on compte sa hauteur nous-mêmes.
    LayerShell.Window.scope: "nashi-osd"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors: LayerShell.Window.AnchorBottom
    LayerShell.Window.margins.bottom: bottomOffset - halo / 2
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityNone

    Timer {
        id: hideTimer

        interval: 1200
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
        id: visionCard

        visible: osdWindow.vision
        width: 340
        height: content.implicitHeight + 40

        x: osdWindow.halo
        y: osdWindow.halo / 2 + (osdWindow.shown ? 0 : 14)

        opacity: osdWindow.shown ? 1 : 0
        scale: osdWindow.shown ? 1 : 0.96

        Behavior on opacity {
            NumberAnimation {
                duration: Theme.motionFast
            }
        }

        Behavior on y {
            NumberAnimation {
                duration: Theme.motionNormal
                easing.type: Easing.OutCubic
            }
        }

        Behavior on scale {
            NumberAnimation {
                duration: Theme.motionNormal
                easing.type: Easing.OutCubic
            }
        }

        RectangularShadow {
            anchors.fill: surface
            radius: surface.radius
            blur: 28
            offset.y: 8
            color: Theme.shadowColor
        }

        Rectangle {
            id: surface

            anchors.fill: parent
            radius: 28
            color: Theme.glass(Theme.withAlpha(Theme.basePanelColor, 0.94))
            border.color: Theme.hairlineColor
            border.width: 1
        }

        Column {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 24
            anchors.rightMargin: 24
            anchors.verticalCenter: parent.verticalCenter

            spacing: 14

            Item {
                width: parent.width
                height: 44

                Row {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 10

                    NIcon {
                        anchors.verticalCenter: parent.verticalCenter
                        name: osdWindow.iconName
                        tint: Theme.accentTextColor
                        size: 18
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: osdWindow.mode === "brightness" ? qsTr("LUMINOSITÉ")
                            : osdWindow.mode === "microphone" ? qsTr("MICRO")
                            : qsTr("VOLUME")
                        color: Theme.subtleTextColor
                        font { family: "Ubuntu"; pixelSize: 12; letterSpacing: 2.4 }
                    }
                }

                Text {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter

                    text: osdWindow.mode === "microphone"
                        ? (osdWindow.level ? qsTr("Réactivé") : qsTr("Coupé"))
                        : osdWindow.muted ? qsTr("Muet")
                        : qsTr("%1 %").arg(osdWindow.level)
                    color: Theme.textColor
                    font {
                        family: "Ubuntu"
                        weight: Font.Light
                        pixelSize: osdWindow.mode === "microphone" || osdWindow.muted ? 28 : 40
                        features: { "tnum": 1 }
                    }
                }
            }

            // Jauge à halo (le micro n'en a pas)
            Rectangle {
                id: meter

                visible: osdWindow.mode !== "microphone"
                width: parent.width
                height: 8
                radius: 4
                color: Theme.surfaceHoverColor

                RectangularShadow {
                    anchors.fill: fill
                    visible: fill.width > 0
                    radius: fill.radius
                    blur: 16
                    color: Theme.withAlpha(Theme.accentColor, 0.65)
                }

                Rectangle {
                    id: fill

                    width: meter.width * osdWindow.fraction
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
        }
    }
}
