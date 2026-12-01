import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Dock en vraie surface layer-shell :
//  - couche "Top", ancré en bas (le compositeur le centre),
//  - réserve sa place : les fenêtres maximisées s'arrêtent au-dessus.
Window {
    id: dockWindow

    // Fenêtre de fond du shell (plein écran) : sert pour la largeur
    required property Window shell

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

    readonly property int availableWidth: shell.width > 24 ? shell.width
        : shell.screen ? shell.screen.width : 800
    readonly property int bottomGap: Theme.desktopBottomInset
    readonly property int reservedZone: dock.height + bottomGap

    // Marge au-dessus du dock pour les info-bulles.
    readonly property int tooltipHeadroom: 44

    // ------------------------------------------------------------
    // ------------------------------------------------------------

    // ------------------------------------------------------------
    // Fenêtre
    // ------------------------------------------------------------

    visible: true
    title: "Nashi Dock"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    width: dock.width
    height: reservedZone + tooltipHeadroom

    LayerShell.Window.scope: "nashi-dock"
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.anchors: LayerShell.Window.AnchorBottom
    LayerShell.Window.exclusionZone: reservedZone
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityNone

    Dock {
        id: dock

        anchors.bottom: parent.bottom
        anchors.bottomMargin: dockWindow.bottomGap
        anchors.horizontalCenter: parent.horizontalCenter

        maximumWidth: Math.max(1, dockWindow.availableWidth - 24)

        onContextRequested: (desktopId, name, center) => {
            dockWindow.contextRequested({
                id: desktopId,
                name: name,
                center: center + (dockWindow.availableWidth - dockWindow.width) / 2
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
