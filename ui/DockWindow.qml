import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

// Dock en vraie surface layer-shell :
//  - couche "Top", ancré en bas (le compositeur le centre),
//  - réserve sa place : les fenêtres maximisées s'arrêtent au-dessus.
//
// Dock et DockItem lisent leurs couleurs via Window.window : cette
// fenêtre relaie donc le thème de la fenêtre principale.
Window {
    id: dockWindow

    required property var shell

    signal toggleLauncher()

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
    // Thème relayé depuis la fenêtre principale
    // ------------------------------------------------------------

    readonly property color accentColor: shell.accentColor
    readonly property color accentSecondaryColor: shell.accentSecondaryColor
    readonly property color borderColor: shell.borderColor
    readonly property color cardColor: shell.cardColor
    readonly property color dockColor: shell.dockColor
    readonly property color hairlineColor: shell.hairlineColor
    readonly property color strongGlassColor: shell.strongGlassColor
    readonly property color textColor: shell.textColor
    readonly property color mutedTextColor: shell.mutedTextColor
    readonly property color subtleTextColor: shell.subtleTextColor
    readonly property bool darkMode: shell.darkMode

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
