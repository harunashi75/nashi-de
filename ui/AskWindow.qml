import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// La barre « Demande » de la maquette Nashi Vision : une seule barre,
// toujours là, au-dessus des fenêtres. Sur le bureau vide elle est large,
// avec ses suggestions, et le script KWin lui donne le clavier : on écrit
// sans cliquer. Avec des fenêtres elle se resserre en bas et réserve sa
// place. Devant une fenêtre maximisée (ThemeManager.autoHideBars) elle se
// cache et lui laisse tout l'écran ; elle revient quand le pointeur touche
// le bord.
// La surface garde sa taille ; seule la zone qui reçoit le pointeur suit la
// barre.
Window {
    id: askWindow

    required property var screenInfo
    property int bottomOffset: 28

    signal pulseRequested()
    signal airiTrick(string name)

    // L'utilisateur demande quelque chose (Meta, clic ou frappe)
    property bool asking: false
    readonly property bool opened: asking || askBar.searching
    // Pour Airi (AiriWindow.qml) : une demande est écrite, et la largeur
    // actuelle de la barre
    readonly property bool searching: askBar.searching
    readonly property real barWidth: askBar.barItem.width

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

    readonly property bool autoHide: ThemeManager.autoHideBars
    // Une fenêtre maximisée du bureau courant occupe cet écran
    readonly property bool covered: {
        const desktop = WorkspaceControl.desktopIds[WorkspaceControl.currentIndex]
        return TaskManager.windows.some(window => window.maximized && !window.minimized
            && window.screen === screenName
            && (!desktop || window.desktops.length === 0 || window.desktops.includes(desktop)))
    }
    readonly property bool wanted: !autoHide || !covered || opened || askBar.menuOpen
    property bool revealed: true
    readonly property int hiddenStrip: 3

    // 0 = cachée sous le bord, 1 = en place
    property real reveal: revealed ? 1 : 0
    Behavior on reveal {
        NumberAnimation {
            duration: Theme.motionNormal
            easing.type: Easing.OutCubic
        }
    }

    function updateReveal() {
        if (wanted) {
            revealTimer.stop()
            revealed = true
        } else if (hover.hovered === revealed) {
            revealTimer.stop()
        } else {
            revealTimer.restart()
        }
    }

    onWantedChanged: updateReveal()

    // Court délai à l'apparition, plus long avant de se cacher
    Timer {
        id: revealTimer

        interval: askWindow.revealed ? 400 : 120
        onTriggered: askWindow.revealed = askWindow.wanted || hover.hovered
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
    // Masquable, la surface descend jusqu'au bord pour y sentir le pointeur
    height: Math.max(64, (screenInfo ? screenInfo.height : 600)
        - (autoHide ? 0 : bottomOffset) - topReserved)
    title: "Nashi Ask"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint

    // « dock » : sans animation de KWin, et reconnu par le script nashi-bridge
    LayerShell.Window.scope: "dock"
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.anchors: LayerShell.Window.AnchorBottom
    LayerShell.Window.margins.bottom: autoHide ? 0 : bottomOffset
    // Masquable, la surface touche le bord : l'écart du bas est à réserver
    LayerShell.Window.exclusionZone: !windowed || (autoHide && covered) ? 0
        : autoHide ? 52 + bottomOffset : 52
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
        const left = Math.floor((width - wide) / 2)
        if (!autoHide)
            return Qt.rect(left, height - tall, Math.ceil(wide), Math.ceil(tall))
        // Cachée : un liseré au bord. Visible : jusqu'au bord, pour que le
        // pointeur ne la perde pas dans l'écart du dessous.
        const depth = !revealed && reveal === 0 ? hiddenStrip
            : Math.ceil(tall) + bottomOffset
        return Qt.rect(left, height - depth, Math.ceil(wide), depth)
    }
    onInputRectChanged: WindowMask.setInputRect(askWindow, inputRect)
    Component.onCompleted: {
        revealed = wanted
        WindowMask.setInputRect(askWindow, inputRect)
    }

    HoverHandler {
        id: hover

        onHoveredChanged: askWindow.updateReveal()
    }

    AskBar {
        id: askBar

        width: parent.width
        height: implicitHeight
        anchors.bottom: parent.bottom
        anchors.bottomMargin: askWindow.autoHide
            ? askWindow.bottomOffset
                - (1 - askWindow.reveal) * (askWindow.bottomOffset + height)
            : 0
        maximumHeight: askWindow.height - (askWindow.autoHide ? askWindow.bottomOffset : 0)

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
        onAiriTrick: name => askWindow.airiTrick(name)
    }
}
