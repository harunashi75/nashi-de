import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Dock en vraie surface layer-shell (couche "Top"), ancré en bas, à
// gauche ou à droite. Visibilité (ThemeManager.dockMode) :
//  - "always"   : réserve sa place, les fenêtres maximisées s'arrêtent avant ;
//  - "autohide" : caché, revient quand le pointeur touche le bord ;
//  - "dodge"    : visible tant qu'aucune fenêtre ne le recouvre ;
//  - "hidden"   : pas de dock.
// Avec la barre « Demande » (ThemeManager.bottomStyle), pas de dock non plus.
// La surface garde toujours la même taille (la redimensionner laissait
// des images fantômes) : seule la zone qui reçoit le pointeur change.
// Caché, elle se réduit à un liseré pour laisser passer les clics.
Window {
    id: dockWindow

    // Fenêtre de fond du shell (plein écran) : sert pour les dimensions
    required property Window shell

    // Un menu du dock est ouvert : ne pas se cacher
    property bool holdOpen: false

    signal toggleLauncher()
    signal contextRequested(var app)

    signal windowPickerRequested(
        var windows,
        string appName,
        string appIcon,
        string desktopId
    )

    // ------------------------------------------------------------
    // Géométrie
    // ------------------------------------------------------------

    readonly property string mode: ThemeManager.bottomStyle === "dock"
        ? ThemeManager.dockMode : "hidden"
    readonly property string position: ThemeManager.dockPosition
    readonly property bool vertical: position !== "bottom"

    readonly property int screenWidth: shell.width > 24 ? shell.width
        : shell.screen ? shell.screen.width : 800
    readonly property int screenHeight: shell.height > 24 ? shell.height
        : shell.screen ? shell.screen.height : 600
    // Place prise par la barre du haut
    readonly property int topReserved: Theme.desktopTopInset + Theme.topBarHeight + 6
    readonly property int edgeGap: vertical ? Theme.desktopSideInset : Theme.desktopBottomInset
    readonly property int thickness: Theme.dockHeight + edgeGap

    // Hauteur à laisser libre en bas pour les panneaux du shell
    readonly property int reservedZone: !vertical && mode !== "hidden"
        ? thickness : Theme.desktopBottomInset

    // Marge transparente pour les info-bulles
    readonly property int tooltipHeadroom: vertical ? 220 : 44
    readonly property int hiddenStrip: 3

    // ------------------------------------------------------------
    // Visibilité
    // ------------------------------------------------------------

    // Une fenêtre du bureau courant recouvre la place du dock
    readonly property bool overlapped: {
        if (mode !== "dodge" || !shell.screen)
            return false
        const left = shell.screen.virtualX + (position === "left" ? edgeGap
            : position === "right" ? screenWidth - thickness
            : (screenWidth - dock.width) / 2)
        const top = shell.screen.virtualY + (vertical
            ? topReserved + (screenHeight - topReserved - dock.height) / 2
            : screenHeight - thickness)
        const desktop = WorkspaceControl.desktopIds[WorkspaceControl.currentIndex]
        return TaskManager.windows.some(window => !window.minimized
            && (!desktop || window.desktops.length === 0 || window.desktops.includes(desktop))
            && window.x < left + dock.width && window.x + window.width > left
            && window.y < top + dock.height && window.y + window.height > top)
    }

    readonly property bool wanted: mode === "always" || holdOpen
        || (mode === "dodge" && !overlapped)
    property bool revealed: true

    // 0 = caché, 1 = en place
    property real reveal: revealed ? 1 : 0
    Behavior on reveal {
        NumberAnimation {
            duration: Theme.motionNormal
            easing.type: Easing.OutCubic
        }
    }

    function updateReveal() {
        if (wanted) {
            revealTimer.stop()
            revealed = true
        } else if (hover.hovered === revealed) {
            revealTimer.stop()
        } else {
            revealTimer.restart()
        }
    }

    onWantedChanged: updateReveal()
    Component.onCompleted: {
        revealed = wanted
        applyInputRect()
    }

    // Court délai à l'apparition, plus long avant de se cacher
    Timer {
        id: revealTimer

        interval: dockWindow.revealed ? 400 : 120
        onTriggered: dockWindow.revealed = dockWindow.wanted || hover.hovered
    }

    // ------------------------------------------------------------
    // Fenêtre
    // ------------------------------------------------------------

    readonly property int surfaceThickness: thickness + tooltipHeadroom

    // Bande le long du bord, de la longueur du dock
    readonly property rect inputRect: {
        const depth = !revealed && reveal === 0 ? hiddenStrip : thickness
        const start = Math.floor(((vertical ? height : width) - dock.length) / 2)
        if (position === "left")
            return Qt.rect(0, start, depth, dock.length)
        if (position === "right")
            return Qt.rect(width - depth, start, depth, dock.length)
        return Qt.rect(start, height - depth, dock.length, depth)
    }

    function applyInputRect() {
        WindowMask.setInputRect(dockWindow, inputRect)
    }

    onInputRectChanged: applyInputRect()
    onVisibleChanged: applyInputRect()

    visible: mode !== "hidden"
    title: "Nashi Dock"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    width: vertical ? surfaceThickness : dock.maximumLength
    height: vertical ? dock.maximumLength : surfaceThickness

    LayerShell.Window.scope: "nashi-dock"
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.anchors: position === "left" ? LayerShell.Window.AnchorLeft
        : position === "right" ? LayerShell.Window.AnchorRight
        : LayerShell.Window.AnchorBottom
    LayerShell.Window.exclusionZone: mode === "always" ? thickness : 0
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityNone

    Item {
        anchors.fill: parent

        HoverHandler {
            id: hover

            onHoveredChanged: dockWindow.updateReveal()
        }

        Dock {
            id: dock

            readonly property real slide: (1 - dockWindow.reveal) * dockWindow.thickness

            x: dockWindow.position === "left" ? dockWindow.edgeGap - slide
                : dockWindow.position === "right" ? parent.width - dockWindow.edgeGap - width + slide
                : (parent.width - width) / 2
            y: dockWindow.vertical ? (parent.height - height) / 2
                : parent.height - dockWindow.edgeGap - height + slide
            visible: dockWindow.reveal > 0

            maximumLength: Math.max(1, dockWindow.vertical
                ? dockWindow.screenHeight - dockWindow.topReserved - 24
                : dockWindow.screenWidth - 24)

            onContextRequested: (desktopId, name, center) => {
                dockWindow.contextRequested({
                    id: desktopId,
                    name: name,
                    center: center + (dockWindow.vertical
                        ? dockWindow.topReserved + (dockWindow.screenHeight - dockWindow.topReserved - dock.height) / 2
                        : (dockWindow.screenWidth - dock.width) / 2)
                })
            }

            onToggleLauncher: dockWindow.toggleLauncher()

            onWindowPickerRequested:
                function(windows, appName, appIcon, desktopId) {
                    dockWindow.windowPickerRequested(
                        windows, appName, appIcon, desktopId
                    )
                }
        }
    }
}
