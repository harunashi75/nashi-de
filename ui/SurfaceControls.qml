import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

import NashiUI
import NashiKit

// Nashi Spatial : les commandes d'une surface sans barre de titre. Elles
// dorment dans la marge au-dessus d'elle et descendent quand le pointeur
// s'y arrête ; le reste du temps rien n'est pris à l'application.
Window {
    id: controls

    required property string surfaceId
    required property var screenInfo

    // Marge laissée par Spatial autour des surfaces (spatialcontroller.cpp)
    readonly property int gap: 12
    readonly property var surface: TaskManager.windows.find(
        window => window.internalId === surfaceId) ?? null
    property bool revealed: false

    visible: surface !== null
    title: "Nashi Surface"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    width: pill.width
    height: gap + pill.height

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
        id: pill

        y: controls.gap
        width: row.implicitWidth + 12
        height: 44
        radius: 22
        color: Theme.strongGlassColor
        border.color: Theme.hairlineColor
        border.width: 1

        opacity: controls.revealed ? 1 : 0
        visible: opacity > 0
        Behavior on opacity {
            NumberAnimation { duration: Theme.motionFast }
        }

        Row {
            id: row

            anchors.centerIn: parent
            spacing: 4

            PanelButton {
                implicitHeight: 32
                text: controls.surface && controls.surface.spatial === "focus"
                    ? qsTr("Mosaïque") : qsTr("Focus")
                onClicked: TaskManager.focusSurface(controls.surfaceId)
            }
            PanelButton {
                implicitHeight: 32
                visible: !!controls.surface && controls.surface.spatial === "coexist"
                enabled: !!controls.surface && !controls.surface.spatialLocked
                text: "−"
                Accessible.name: qsTr("Plus petite")
                onClicked: TaskManager.resizeSurface(controls.surfaceId, -1)
            }
            PanelButton {
                implicitHeight: 32
                visible: !!controls.surface && controls.surface.spatial === "coexist"
                enabled: !!controls.surface && !controls.surface.spatialLocked
                text: "+"
                Accessible.name: qsTr("Plus grande")
                onClicked: TaskManager.resizeSurface(controls.surfaceId, 1)
            }
            PanelButton {
                implicitHeight: 32
                text: controls.surface && controls.surface.spatialLocked
                    ? qsTr("Déverrouiller") : qsTr("Verrouiller")
                onClicked: TaskManager.lockLayout(controls.surfaceId)
            }
            PanelButton {
                implicitHeight: 32
                text: qsTr("Réduire")
                onClicked: TaskManager.minimizeWindow(controls.surfaceId)
            }
            PanelButton {
                implicitHeight: 32
                text: "×"
                Accessible.name: qsTr("Fermer")
                onClicked: TaskManager.closeWindow(controls.surfaceId)
            }
        }
    }
}
