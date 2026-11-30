import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

import NashiUI
import NashiKit

Window {
    id: rootWindow

    visible: true
    title: "Nashi Desktop"
    color: "transparent"

    flags: Qt.Window | Qt.FramelessWindowHint

    // Fond d'écran : surface layer-shell plein écran sur la couche
    // "Background" (sous toutes les fenêtres). L'exclusion zone à -1
    // lui fait ignorer les zones réservées par le panneau et le dock.
    LayerShell.Window.scope: "nashi-background"
    LayerShell.Window.layer: LayerShell.Window.LayerBackground
    LayerShell.Window.anchors:
        LayerShell.Window.AnchorTop
        | LayerShell.Window.AnchorBottom
        | LayerShell.Window.AnchorLeft
        | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityNone

    // Fond du bureau (couleurs : Theme, voir Theme.qml)
    DesktopBackground {
        anchors.fill: parent
    }

    // Clic droit sur le bureau : menu rapide
    MouseArea {
        anchors.fill: parent

        acceptedButtons: Qt.RightButton

        onPressed: function(mouse) {
            closeTransientSurfaces()
            desktopMenu.openAt(mouse.x, mouse.y)
        }
    }

    // ============================================================
    // Widgets du bureau (couche Background, sous les fenêtres)
    // ============================================================

    // Masquée par « Interface calme » (Réglages > Accessibilité)
    ClockCard {
        visible: !Theme.calmInterface

        anchors.left: parent.left
        anchors.leftMargin: 24
        anchors.top: parent.top
        anchors.topMargin: 76

        textColor: Theme.textColor
        mutedColor: Theme.mutedTextColor
        glassColor: Theme.glassColor
        borderColor: Theme.borderColor
    }

    // ============================================================
    // Nashi Shell : surfaces layer-shell séparées
    // ============================================================

    // Ferme les bulles et panneaux passagers (avant d'en ouvrir un autre)
    function closeTransientSurfaces() {
        statusPanel.close()
        popups.closeAll()
        dockPopup.close()
        dockSearch.close()
    }

    // Déclencheurs partagés (pastille d'état, étagère, île)
    function openControlCenter() {
        statusPanel.close()
        popups.closeAll()
        dockPopup.openAt("control", mainDock.controlScreenX())
    }

    function toggleStatusPanel() {
        dockPopup.close()
        popups.closeAll()
        statusPanel.toggle()
    }

    function openNotificationsPanel() {
        statusPanel.close()
        dockPopup.close()
        popups.toggleNotifications()
    }

    // Haut : île dynamique au centre, pastille d'état à droite
    TopWindow {
        id: topBar

        shell: rootWindow

        onOpenStatusPanel: toggleStatusPanel()
        onOpenNotifications: openNotificationsPanel()
    }

    // Droite : étagère (centre de contrôle, notifications, thème)
    ShelfWindow {
        id: shelf

        onControlCenterRequested: openControlCenter()
        onNotificationsRequested: openNotificationsPanel()
    }

    // Popups : à gauche de l'étagère, sous la ligne de l'île
    PopupsWindow {
        id: popups

        topOffset: shelf.topOffset
        rightOffset: shelf.sideOffset + shelf.width + 12
    }

    Connections {
        target: NotificationManager

        function onNotificationAdded(notification) {
            popups.showNotification(notification)
        }
    }

    LauncherWindow {
        id: launcherWindow
    }

    // Raccourci global (KWin) : ouvre / ferme la Library
    Connections {
        target: Shortcuts

        function onLauncherRequested() {
            launcherWindow.toggle()
        }

        // Touches de volume du clavier (composant KDE « kmix »)
        function onVolumeStepRequested(step) {
            // Monter le son le rétablit, comme sous Plasma
            if (step > 0 && AudioControl.muted)
                AudioControl.setMuted(false)

            AudioControl.setVolume(
                Math.max(0, Math.min(100, AudioControl.volume + step))
            )
            volumeOsd.show()
        }

        function onMuteToggleRequested() {
            AudioControl.toggleMute()
            volumeOsd.show()
        }
    }

    // Indicateur de volume au-dessus du dock
    VolumeOsdWindow {
        id: volumeOsd
    }

    // Menu du clic droit sur le bureau
    DesktopMenuWindow {
        id: desktopMenu

        onLibraryRequested: launcherWindow.toggle()
    }

    // Recherche d'apps du dock
    SearchWindow {
        id: dockSearch

        bottomOffset: mainDock.reservedZone + 16

        onLibraryRequested: launcherWindow.toggle()
    }

    PickerWindow {
        id: windowPicker
    }

    // Panneau d'état (pastille en haut à droite)
    StatusPanelWindow {
        id: statusPanel
    }

    // Bulles au-dessus du dock : Contrôles, Calculatrice
    DockPopupWindow {
        id: dockPopup

        bottomOffset: mainDock.reservedZone + 16
    }

    DockWindow {
        id: mainDock

        shell: rootWindow

        onToggleLauncher: launcherWindow.toggle()

        onSearchRequested: function(screenX, screenCenterY) {
            statusPanel.close()
            popups.closeAll()
            dockPopup.close()
            dockSearch.openAt(screenX, screenCenterY)
        }

        onPopupRequested: function(mode, screenX) {
            statusPanel.close()
            popups.closeAll()
            dockPopup.openAt(mode, screenX)
        }

        onWindowPickerRequested:
            function(windows, appName, appIcon, desktopId) {
                windowPicker.open(
                    windows, appName, appIcon, desktopId
                )
            }
    }
}
