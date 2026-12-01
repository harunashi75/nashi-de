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

    // Grande horloge à droite (maquette : .hero). Masquée par
    // « Interface calme » (Réglages > Accessibilité).
    HeroClock {
        visible: !Theme.calmInterface

        anchors.right: parent.right
        anchors.rightMargin: parent.width * 0.06
        anchors.top: parent.top
        anchors.topMargin: parent.height * 0.19
    }

    // ============================================================
    // Nashi Shell : surfaces layer-shell séparées
    // ============================================================

    // « Ne pas déranger » (Paramètres rapides) : pas de bulle de
    // notification, elles restent dans le centre de notifications
    property bool doNotDisturb: false

    // Ferme les panneaux passagers (avant d'en ouvrir un autre)
    function closeTransientSurfaces() {
        trayPopup.closeTray()
        statusPanel.close()
        popups.closeAll()
        launcherWindow.close()
    }

    // Déclencheurs de la barre du haut : un seul panneau à la fois
    function toggleStatusPanel() {
        trayPopup.closeTray()
        popups.closeAll()
        popups.dismissToast()
        launcherWindow.close()
        statusPanel.toggle()
    }

    function openNotificationsPanel() {
        trayPopup.closeTray()
        statusPanel.close()
        launcherWindow.close()
        popups.toggleNotifications()
    }

    function toggleLauncher() {
        trayPopup.closeTray()
        statusPanel.close()
        popups.closeAll()
        launcherWindow.toggle()
    }

    // Haut : barre en pilule (bureaux, date et heure, notifications,
    // paramètres rapides)
    TopWindow {
        id: topBar

        shell: rootWindow

        onOpenStatusPanel: toggleStatusPanel()
        onOpenNotifications: openNotificationsPanel()
        onShowTrayOverflow: trayPopup.toggleItems()
    }

    TrayPopupWindow {
        id: trayPopup
        topOffset: topBar.barBottom + 14
        overflowItems: topBar.trayOverflow
        onOpened: {
            statusPanel.close()
            popups.closeAll()
            popups.dismissToast()
            launcherWindow.close()
        }
    }

    // Notifications : sous la barre, à droite
    PopupsWindow {
        id: popups

        topOffset: topBar.barBottom + 14
        rightOffset: Theme.desktopSideInset
    }

    Connections {
        target: NotificationManager

        // Pas de bulle si « Ne pas déranger » ou si « Paramètres
        // rapides » occupe déjà sa place : la notification reste dans
        // le centre (pastille sur la cloche)
        function onNotificationAdded(notification) {
            if (!rootWindow.doNotDisturb && !statusPanel.open && !trayPopup.visible)
                popups.showNotification(notification)
        }
    }

    // Lanceur : au-dessus du dock (maquette : bottom 90px)
    LauncherWindow {
        id: launcherWindow

        bottomOffset: mainDock.reservedZone + 8
    }

    // Raccourci global (KWin) : ouvre / ferme le lanceur
    Connections {
        target: Shortcuts

        function onLauncherRequested() {
            rootWindow.toggleLauncher()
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

        onRefreshRequested: AppListModel.loadApplications()
    }

    PickerWindow {
        id: windowPicker
    }

    // Paramètres rapides (bouton d'état de la barre du haut)
    StatusPanelWindow {
        id: statusPanel

        topOffset: topBar.barBottom + 14

        doNotDisturb: rootWindow.doNotDisturb
        onDoNotDisturbToggled: rootWindow.doNotDisturb = !rootWindow.doNotDisturb
    }

    // Dock : ◉ (lanceur), apps épinglées, Paramètres
    DockWindow {
        id: mainDock

        shell: rootWindow

        onToggleLauncher: rootWindow.toggleLauncher()

        onWindowPickerRequested:
            function(windows, appName, appIcon, desktopId) {
                windowPicker.open(
                    windows, appName, appIcon, desktopId
                )
            }
    }
}
