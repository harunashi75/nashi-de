import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// La barre « Demande » de la maquette Nashi Vision : une seule barre,
// toujours là, au-dessus des fenêtres. Sur le bureau vide elle est large,
// avec ses suggestions, et le script KWin lui donne le clavier : on écrit
// sans cliquer. Avec des fenêtres elle se resserre en bas et réserve sa
// place. La surface garde sa taille ; seule la zone qui reçoit le pointeur
// suit la barre.
Window {
    id: askWindow

    required property var screenInfo
    property int bottomOffset: 28

    signal pulseRequested()

    // L'utilisateur demande quelque chose (Meta, clic ou frappe)
    property bool asking: false
    readonly property bool opened: asking || askBar.searching

    // Une fenêtre du bureau courant, non réduite, est sur cet écran
    readonly property bool windowed: {
        if (!screenInfo)
            return false
        const left = screenInfo.virtualX
        const top = screenInfo.virtualY
        const right = left + screenInfo.width
        const bottom = top + screenInfo.height
        const desktop = WorkspaceControl.desktopIds[WorkspaceControl.currentIndex]
        return TaskManager.windows.some(window => !window.minimized
            && (!desktop || window.desktops.length === 0 || window.desktops.includes(desktop))
            && window.x < right && window.x + window.width > left
            && window.y < bottom && window.y + window.height > top)
    }

    // Place du haut de l'écran, laissée à la barre du haut
    readonly property int topReserved: Theme.desktopContentTop
    readonly property string screenName: screenInfo ? screenInfo.name : ""

    function open(text) {
        asking = true
        askBar.prepare(text)
        TaskManager.focusAsk(screenName)
    }

    // Rend le clavier à la fenêtre qui l'avait
    function close() {
        if (!opened)
            return
        asking = false
        askBar.reset()
        TaskManager.releaseAsk()
    }

    function toggle() {
        if (opened)
            close()
        else
            open()
    }

    // Suite d'une frappe commencée sur le bureau
    function type(text) {
        if (!opened)
            open(text)
        else
            askBar.type(text)
    }

    visible: true
    width: Math.min(760, screenInfo ? screenInfo.width - 32 : 760)
    height: Math.max(64, (screenInfo ? screenInfo.height : 600) - bottomOffset - topReserved)
    title: "Nashi Ask"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint

    // « dock » : sans animation de KWin, et reconnu par le script nashi-bridge
    LayerShell.Window.scope: "dock"
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.anchors: LayerShell.Window.AnchorBottom
    LayerShell.Window.margins.bottom: bottomOffset
    LayerShell.Window.exclusionZone: windowed ? 52 : 0
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityOnDemand

    // Un autre élément a pris le clavier : la demande est abandonnée
    onActiveChanged: {
        if (!active) {
            asking = false
            askBar.reset()
        }
    }

    readonly property rect inputRect: {
        if (askBar.menuOpen)
            return Qt.rect(0, 0, width, height)
        const tall = askBar.panelShown || askBar.chipsShown
            ? askBar.implicitHeight : askBar.barItem.height
        const wide = askBar.panelShown || askBar.chipsShown
            ? width : askBar.barItem.width
        return Qt.rect(Math.floor((width - wide) / 2), height - tall,
            Math.ceil(wide), Math.ceil(tall))
    }
    onInputRectChanged: WindowMask.setInputRect(askWindow, inputRect)
    Component.onCompleted: WindowMask.setInputRect(askWindow, inputRect)

    AskBar {
        id: askBar

        width: parent.width
        height: implicitHeight
        anchors.bottom: parent.bottom
        maximumHeight: askWindow.height

        compact: askWindow.windowed && !searching
        chipsAllowed: ThemeManager.desktopClock && !Theme.calmInterface
            && !askWindow.windowed && askWindow.width >= 618

        onActivationRequested: {
            if (!askWindow.asking) {
                askWindow.asking = true
                TaskManager.focusAsk(askWindow.screenName)
            }
        }
        onCloseRequested: askWindow.close()
        onPulseRequested: askWindow.pulseRequested()
    }
}
