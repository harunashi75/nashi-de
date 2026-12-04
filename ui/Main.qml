import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

import NashiUI
import NashiKit

Window {
    id: rootWindow

    width: screen ? screen.width : 800
    height: screen ? screen.height : 600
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
        visible: ThemeManager.desktopClock && !Theme.calmInterface
        compact: rootWindow.width < 650

        anchors.right: parent.right
        anchors.rightMargin: parent.width * 0.06
        anchors.top: parent.top
        anchors.topMargin: parent.height * 0.19
    }

    // ============================================================
    // Nashi Shell : surfaces layer-shell séparées
    // ============================================================

    // Ferme les panneaux passagers (avant d'en ouvrir un autre)
    function closeTransientSurfaces() {
        desktopMenu.close()
        trayPopup.closeTray()
        statusPanel.close()
        popups.closeAll()
        launcherWindow.close()
    }

    // Déclencheurs de la barre du haut : un seul panneau à la fois
    function toggleStatusPanel(page) {
        desktopMenu.close()
        trayPopup.closeTray()
        popups.closeAll()
        popups.dismissToast()
        launcherWindow.close()
        statusPanel.toggle(page)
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

        onOpenPanel: page => toggleStatusPanel(page)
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
        rightOffset: topBar.sideGap
    }

    Connections {
        target: NotificationManager

        // Pas de bulle si « Ne pas déranger » ou si « Paramètres
        // rapides » occupe déjà sa place : la notification reste dans
        // le centre (pastille sur la cloche)
        function onNotificationAdded(notification) {
            if (!ThemeManager.doNotDisturb && ThemeManager.notificationBanners
                && !statusPanel.open && !trayPopup.visible)
                popups.showNotification(notification)
        }
    }

    Connections {
        target: ThemeManager

        function onDoNotDisturbChanged() {
            if (ThemeManager.doNotDisturb)
                popups.dismissToast()
        }

        function onNotificationBannersChanged() {
            if (!ThemeManager.notificationBanners)
                popups.dismissToast()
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

        function onClipboardRequested() {
            rootWindow.toggleStatusPanel("clipboard")
        }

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
            hardwareOsd.show("volume")
        }

        function onMuteToggleRequested() {
            AudioControl.toggleMute()
            hardwareOsd.show("volume")
        }
    }

    Connections {
        target: DisplayControl
        function onBrightnessIndicator(level) { hardwareOsd.show("brightness", level) }
    }

    Connections {
        target: AudioControl
        function onMicrophoneToggled(muted) { hardwareOsd.show("microphone", muted ? 0 : 1) }
    }

    HardwareOsdWindow {
        id: hardwareOsd

        bottomOffset: mainDock.reservedZone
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

        bottomOffset: mainDock.reservedZone + 8
    }

    // Dock : ◉ (lanceur), apps épinglées, Paramètres
    DockWindow {
        id: mainDock

        shell: rootWindow
        holdOpen: statusPanel.page === "dock" || windowPicker.visible

        onToggleLauncher: rootWindow.toggleLauncher()

        onContextRequested: app => {
            rootWindow.closeTransientSurfaces()
            statusPanel.openDockMenu(app)
        }

        onWindowPickerRequested:
            function(windows, appName, appIcon, desktopId) {
                windowPicker.open(
                    windows, appName, appIcon, desktopId
                )
            }
    }
}
