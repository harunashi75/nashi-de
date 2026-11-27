import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

import "island"

// Haut de l'écran, comme dans la maquette : il n'y a plus de barre.
// L'île dynamique est au centre, la pastille d'état à droite.
// Surface layer-shell "Top" ancrée en haut ; elle réserve la place
// de l'île pour que les fenêtres maximisées s'arrêtent dessous.
Window {
    id: topWindow

    required property var shell

    signal openQuickSettings()
    signal openNotifications()

    // ------------------------------------------------------------
    // Géométrie
    // ------------------------------------------------------------

    readonly property int topGap: shell.desktopTopInset      // 14
    readonly property int rowHeight: 44
    readonly property int sideGap: 16

    // Zone réservée : espace au-dessus + île + un peu d'air.
    readonly property int reservedZone: topGap + rowHeight + 6

    // ------------------------------------------------------------
    // Fenêtre
    // ------------------------------------------------------------

    visible: true
    title: "Nashi Top"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    width: shell.width

    // L'île étendue dépasse la zone réservée : la fenêtre grandit
    // (sans changer l'exclusion zone) pour la contenir.
    height: Math.max(
        reservedZone,
        topGap + island.height + 6
    )

    LayerShell.Window.scope: "nashi-top"
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.anchors:
        LayerShell.Window.AnchorTop
        | LayerShell.Window.AnchorLeft
        | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: reservedZone
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityNone

    DynamicIsland {
        id: island

        anchors {
            top: parent.top
            topMargin: topWindow.topGap
            horizontalCenter: parent.horizontalCenter
        }

        dark: shell.darkMode
        accentColor: shell.accentColor
        accentSecondaryColor: shell.accentSecondaryColor
        mutedColor: shell.mutedTextColor

        motionFast: shell.motionFast
        motionNormal: shell.motionNormal
        motionSlow: shell.motionSlow

        notificationCount:
            NotificationManager ? NotificationManager.count : 0

        unreadNotificationCount:
            NotificationManager ? NotificationManager.unreadCount : 0

        onNotificationsRequested: topWindow.openNotifications()

        z: 100
    }

    StatusPill {
        anchors {
            top: parent.top
            topMargin: topWindow.topGap
            right: parent.right
            rightMargin: topWindow.sideGap
        }

        textColor: shell.textColor
        mutedColor: shell.mutedTextColor
        glassColor: shell.glassColor
        borderColor: shell.borderColor
        accentSoftColor: shell.accentSoftColor

        onClicked: topWindow.openQuickSettings()
    }
}
