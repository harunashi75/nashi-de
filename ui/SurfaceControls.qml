import QtQuick
import QtQuick.Shapes
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

import NashiUI
import NashiKit

// Nashi Spatial : les commandes d'une surface sans barre de titre. Un petit
// trait à l'accent, dans la marge au-dessus de la fenêtre active, dit où
// elles sont ; le pointeur s'y arrête et il s'ouvre en mots. Fermé, rien
// n'est pris à l'application.
Window {
    id: controls

    required property string surfaceId
    required property var screenInfo

    // Marge laissée par Spatial autour des surfaces (spatialcontroller.cpp)
    readonly property int gap: 12
    readonly property var surface: TaskManager.windows.find(
        window => window.internalId === surfaceId) ?? null
    property bool revealed: false

    // Une surface seule sur son écran n'a rien à mettre au premier plan
    readonly property bool alone: surface !== null && !TaskManager.windows.some(
        window => window.internalId !== surfaceId && window.screen === surface.screen
            && !!window.spatial && window.spatial !== "dormant" && !window.minimized
            && Calme.inSpace(window))

    visible: surface !== null && !!surface.active
    title: "Nashi Surface"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    width: Math.max(200, veil.width)
    height: gap + veil.height

    LayerShell.Window.scope: "nashi-surface"
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.anchors: LayerShell.Window.AnchorTop | LayerShell.Window.AnchorLeft
    LayerShell.Window.margins.left: surface && screenInfo
        ? Math.max(0, Math.round(surface.x - screenInfo.virtualX + (surface.width - width) / 2)) : 0
    LayerShell.Window.margins.top: surface && screenInfo
        ? Math.max(0, Math.round(surface.y - screenInfo.virtualY - gap)) : 0
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone

    readonly property rect inputRect: revealed
        ? Qt.rect(0, 0, width, height)
        : Qt.rect(Math.floor((width - 200) / 2), 0, 200, gap)
    onInputRectChanged: WindowMask.setInputRect(controls, inputRect)
    onVisibleChanged: WindowMask.setInputRect(controls, inputRect)
    Component.onCompleted: WindowMask.setInputRect(controls, inputRect)

    // De nouvelles marges ne sont appliquées qu'avec une image
    readonly property point place: Qt.point(LayerShell.Window.margins.left, LayerShell.Window.margins.top)
    onPlaceChanged: controls.requestUpdate()
    onSurfaceChanged: controls.requestUpdate()

    HoverHandler {
        id: hover
    }

    // Un passage ne suffit pas ; on laisse le temps de revenir
    Timer {
        interval: controls.revealed ? 500 : 180
        running: hover.hovered !== controls.revealed
        onTriggered: controls.revealed = hover.hovered
    }

    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 4
        width: hover.hovered ? 56 : 40
        height: 3
        radius: 1.5
        color: Theme.accentColor

        opacity: controls.revealed ? 0 : 1
        Behavior on opacity {
            NumberAnimation { duration: Theme.motionFast }
        }
        Behavior on width {
            NumberAnimation { duration: Theme.motionFast }
        }
    }

    // Les mots, sur un voile doux qui les détache de l'application
    Item {
        id: veil

        anchors.horizontalCenter: parent.horizontalCenter
        y: controls.gap - 1
        width: row.implicitWidth + 72
        height: 36

        opacity: controls.revealed ? 1 : 0
        visible: opacity > 0
        Behavior on opacity {
            NumberAnimation { duration: Theme.motionFast }
        }

        // Un disque aplati à la taille du voile
        Shape {
            width: veil.width
            height: veil.width
            preferredRendererType: Shape.CurveRenderer
            transform: Scale { yScale: veil.height / veil.width }

            ShapePath {
                strokeColor: "transparent"
                fillGradient: RadialGradient {
                    centerX: veil.width / 2
                    centerY: veil.width / 2
                    focalX: centerX
                    focalY: centerY
                    centerRadius: veil.width / 2

                    GradientStop { position: 0.6; color: Theme.backgroundColor }
                    GradientStop { position: 1; color: Theme.withAlpha(Theme.backgroundColor, 0) }
                }

                PathAngleArc {
                    centerX: veil.width / 2
                    centerY: veil.width / 2
                    radiusX: veil.width / 2
                    radiusY: veil.width / 2
                    sweepAngle: 360
                }
            }
        }

        Row {
            id: row

            anchors.centerIn: parent
            spacing: 22

            NWindowButton {
                visible: !controls.alone
                text: controls.surface && controls.surface.spatial === "focus"
                    ? qsTr("mosaïque") : qsTr("focus")
                onClicked: TaskManager.focusSurface(controls.surfaceId)
            }
            NWindowButton {
                text: qsTr("réduire")
                onClicked: TaskManager.minimizeWindow(controls.surfaceId)
            }
            NWindowButton {
                text: qsTr("fermer")
                onClicked: TaskManager.closeWindow(controls.surfaceId)
            }
        }
    }
}
