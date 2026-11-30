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

    // Recherche : centre de la pastille en coordonnées écran
    signal searchRequested(real screenX, real screenCenterY)

    // Bulle au-dessus du dock : abscisse du bouton en coordonnées écran
    signal popupRequested(string mode, real screenX)
    signal windowPickerRequested(
        var windows,
        string appName,
        string appIcon,
        string desktopId
    )

    // Abscisse écran du bouton Contrôles (pour les déclencheurs qui
    // ne viennent pas du dock : pastille d'état, étagère).
    function controlScreenX() {
        return (shell.width - dock.width) / 2 + dock.controlCenterX()
    }

    // ------------------------------------------------------------
    // Géométrie
    // ------------------------------------------------------------

    readonly property int bottomGap: 18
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

        onToggleLauncher: dockWindow.toggleLauncher()

        onSearchRequested: dockWindow.searchRequested(
            (shell.width - dock.width) / 2 + dock.searchCenterX(),
            shell.height - dockWindow.bottomGap - dock.height / 2
        )

        onPopupRequested: function(mode, centerX) {
            // Le dock est centré par le compositeur : son bord gauche
            // est à (largeur écran - largeur dock) / 2.
            dockWindow.popupRequested(
                mode,
                (shell.width - dock.width) / 2 + centerX
            )
        }

        onWindowPickerRequested:
            function(windows, appName, appIcon, desktopId) {
                dockWindow.windowPickerRequested(
                    windows, appName, appIcon, desktopId
                )
            }
    }
}
