import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

import "island"

// Panneau du haut en vraie surface layer-shell :
//  - posé sur la couche "Top" (au-dessus des fenêtres),
//  - ancré en haut, de gauche à droite,
//  - réserve sa place (exclusion zone) : les fenêtres maximisées
//    s'arrêtent sous lui.
//
// PanelTop et Launcher lisent leurs couleurs via Window.window :
// cette fenêtre relaie donc le thème de la fenêtre principale.
Window {
    id: panelWindow

    required property var shell

    signal openQuickSettings()
    signal openNotifications()

    // ------------------------------------------------------------
    // Géométrie
    // ------------------------------------------------------------

    readonly property int barHeight: 48
    readonly property int topGap: 10
    readonly property int sideGap: 12

    // Zone réservée : espace au-dessus + barre.
    readonly property int reservedZone: topGap + barHeight

    // Hauteur du lanceur ouvert (12 d'espace + 440 de lanceur + marge).
    readonly property int launcherSpace: 12 + 440 + 8

    function triggerLauncher() {
        panel.triggerLauncher()
        // Nécessaire pour que la recherche reçoive le clavier.
        panelWindow.requestActivate()
    }

    // ------------------------------------------------------------
    // Thème relayé depuis la fenêtre principale
    // ------------------------------------------------------------

    readonly property color accentColor: shell.accentColor
    readonly property color accentSecondaryColor: shell.accentSecondaryColor
    readonly property color accentSoftColor: shell.accentSoftColor
    readonly property color accentSofterColor: shell.accentSofterColor
    readonly property string serifFamily: shell.serifFamily
    readonly property bool darkMode: shell.darkMode
    readonly property color glassColor: shell.glassColor
    readonly property color strongGlassColor: shell.strongGlassColor
    readonly property color borderColor: shell.borderColor
    readonly property color hairlineColor: shell.hairlineColor
    readonly property color textColor: shell.textColor
    readonly property color mutedTextColor: shell.mutedTextColor
    readonly property color subtleTextColor: shell.subtleTextColor

    // ------------------------------------------------------------
    // Fenêtre
    // ------------------------------------------------------------

    visible: true
    title: "Nashi Panel"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint

    // Ne pas hériter de la fenêtre principale comme parent.
    transientParent: null

    // L'île étendue dépasse la zone réservée : la fenêtre grandit
    // (sans modifier l'exclusion zone) pour la contenir.
    readonly property int islandTop: shell.desktopTopInset
    readonly property int islandNeeded:
        islandTop + island.height + 6

    width: shell.width
    height: Math.max(
        reservedZone + (panel.launcherOpen ? launcherSpace : 0),
        islandNeeded
    )

    LayerShell.Window.scope: "nashi-panel"
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.anchors:
        LayerShell.Window.AnchorTop
        | LayerShell.Window.AnchorLeft
        | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: reservedZone
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityOnDemand

    PanelTop {
        id: panel

        anchors.top: parent.top
        anchors.topMargin: panelWindow.topGap
        anchors.left: parent.left
        anchors.leftMargin: panelWindow.sideGap
        anchors.right: parent.right
        anchors.rightMargin: panelWindow.sideGap

        onOpenQuickSettings: panelWindow.openQuickSettings()
        onOpenNotifications: panelWindow.openNotifications()
    }

    DynamicIsland {
        id: island

        anchors {
            top: parent.top
            topMargin: panelWindow.islandTop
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

        onNotificationsRequested: panelWindow.openNotifications()

        z: 100
    }
}
