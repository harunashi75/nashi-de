import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

import NashiUI
import NashiKit

// Réglages rapides, centre de notifications et popup de notification :
// une seule surface sur la couche "Overlay", collée en haut à droite
// sous le panneau. Elle n'est affichée que si l'un des trois est
// visible, sinon elle bloquerait les clics vers les applications.
Window {
    id: popupsWindow

    // Position : sous la zone réservée du panneau.
    property int topOffset: 68
    property int rightOffset: 12

    // Pastille en haut au centre, utilisée avec le panneau Vision
    property var toast: null
    // La bulle d'Airi (AiriBubbleWindow.qml) : elle dit les notifications,
    // sauf si on l'a désactivé ou si elle n'est pas là
    property var airi: null
    readonly property bool airiSpeaks: airi !== null && ThemeManager.airiNotifications
        && ThemeManager.airiAvatar && !Theme.calmInterface

    function toggleNotifications() {
        dismissToast()
        notificationCenter.toggle()
    }

    // Un panneau s'ouvre sous la barre : la bulle ne doit pas le cacher
    function dismissToast() {
        notificationPopup.dismiss()
        if (toast)
            toast.dismiss()
        if (airi)
            airi.clear()
    }

    function closeAll() {
        notificationCenter.close()
    }

    function showNotification(notification) {
        // Centre ouvert : la notification y apparaît déjà
        if (notificationCenter.visible)
            return
        if (airiSpeaks)
            airi.notify(notification)
        else if (toast && ThemeManager.topStyle === "vision")
            toast.show(notification)
        else
            notificationPopup.showNotification(notification)
    }

    // ------------------------------------------------------------
    // Fenêtre
    // ------------------------------------------------------------

    readonly property int contentWidth: 350

    visible: notificationCenter.visible
             || notificationPopup.visible

    title: "Nashi Popups"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    width: contentWidth
    height: Math.max(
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

    NotificationCenter {
        id: notificationCenter

        anchors.top: parent.top
        anchors.right: parent.right

        visible: false
    }

    NotificationPopup {
        id: notificationPopup

        anchors.top: parent.top
        anchors.right: parent.right

        popupColor: Theme.strongGlassColor
        borderColor: Theme.hairlineColor
        textColor: Theme.textColor
        mutedColor: Theme.mutedTextColor
    }
}
