import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

import NashiUI
import NashiKit

import "notifications"

// La bulle de notification de la maquette Nashi Vision : une pastille en
// haut au centre. La surface garde sa taille ; seule la pastille reçoit le
// pointeur.
Window {
    id: toastWindow

    function show(notification) {
        pill.showNotification(notification)
    }

    function dismiss() {
        pill.dismiss()
    }

    visible: pill.visible
    title: "Nashi Toast"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    width: 640
    height: 76

    LayerShell.Window.scope: "nashi-popups"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors: LayerShell.Window.AnchorTop
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityNone

    readonly property rect inputRect: Qt.rect(pill.x, 16, Math.ceil(pill.width), pill.height)
    onInputRectChanged: WindowMask.setInputRect(toastWindow, inputRect)
    onVisibleChanged: WindowMask.setInputRect(toastWindow, inputRect)

    NotificationPopup {
        id: pill

        pill: true
        maximumWidth: toastWindow.width
        x: Math.round((parent.width - width) / 2)
        y: 16

        popupColor: Theme.strongGlassColor
        borderColor: Theme.hairlineColor
        textColor: Theme.textColor
        mutedColor: Theme.mutedTextColor
    }
}
