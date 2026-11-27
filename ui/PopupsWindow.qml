import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

import "notifications"

// Réglages rapides, centre de notifications et popup de notification :
// une seule surface sur la couche "Overlay", collée en haut à droite
// sous le panneau. Elle n'est affichée que si l'un des trois est
// visible, sinon elle bloquerait les clics vers les applications.
Window {
    id: popupsWindow

    required property var shell

    // Position : sous la zone réservée du panneau.
    property int topOffset: 68
    property int rightOffset: 12

    function toggleQuickSettings() {
        notificationCenter.close()
        quickSettings.toggle()
    }

    function toggleNotifications() {
        quickSettings.close()
        notificationCenter.toggle()
    }

    function closeAll() {
        quickSettings.close()
        notificationCenter.close()
    }

    function showNotification(notification) {
        notificationPopup.showNotification(notification)
    }

    // ------------------------------------------------------------
    // Thème relayé depuis la fenêtre principale
    // (QuickSettings et ses cartes lisent Window.window)
    // ------------------------------------------------------------

    readonly property color accentColor: shell.accentColor
    readonly property color accentSecondaryColor: shell.accentSecondaryColor
    readonly property string serifFamily: shell.serifFamily
    readonly property bool darkMode: shell.darkMode
    readonly property color borderColor: shell.borderColor
    readonly property color controlColor: shell.controlColor
    readonly property color hairlineColor: shell.hairlineColor
    readonly property color textColor: shell.textColor
    readonly property color mutedTextColor: shell.mutedTextColor
    readonly property color subtleTextColor: shell.subtleTextColor
    readonly property string nashiPalette: shell.nashiPalette
    readonly property string themeMode: shell.themeMode

    function cycleTheme() {
        shell.cycleTheme()
    }

    // ------------------------------------------------------------
    // Fenêtre
    // ------------------------------------------------------------

    readonly property int contentWidth: 360

    visible: quickSettings.visible
             || notificationCenter.visible
             || notificationPopup.visible

    title: "Nashi Popups"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    width: contentWidth
    height: Math.max(
        quickSettings.visible ? quickSettings.height : 0,
        notificationCenter.visible ? notificationCenter.height : 0,
        notificationPopup.visible ? notificationPopup.height : 0,
        1
    )

    LayerShell.Window.scope: "nashi-popups"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors:
        LayerShell.Window.AnchorTop | LayerShell.Window.AnchorRight
    LayerShell.Window.margins.top: topOffset
    LayerShell.Window.margins.right: rightOffset
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityNone

    QuickSettings {
        id: quickSettings

        anchors.top: parent.top
        anchors.right: parent.right
    }

    NotificationCenter {
        id: notificationCenter

        anchors.top: parent.top
        anchors.right: parent.right

        visible: false

        textColor: shell.textColor
        mutedColor: shell.mutedTextColor
        accentColor: shell.accentColor

        surfaceColor: shell.strongGlassColor
        cardColor: shell.cardColor
        hairlineColor: shell.hairlineColor
    }

    NotificationPopup {
        id: notificationPopup

        anchors.top: parent.top
        anchors.right: parent.right

        popupColor: shell.strongGlassColor
        borderColor: shell.hairlineColor
        textColor: shell.textColor
        mutedColor: shell.mutedTextColor
    }
}
