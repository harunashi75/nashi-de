import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Calme : la ligne d'intention, la seule chose toujours là. Au repos, le
// script KWin lui donne le clavier : on écrit sans cliquer. Avec des
// fenêtres elle réserve sa place en bas. Devant une fenêtre maximisée
// (ThemeManager.autoHideBars) elle se cache et lui laisse tout l'écran ;
// elle revient quand le pointeur touche le bord. Au-dessus du trait, la
// réponse de la dernière demande s'affiche quelques secondes.
// La surface garde sa taille ; seule la zone qui reçoit le pointeur suit la
// barre.
Window {
    id: askWindow

    required property var screenInfo
    property int bottomOffset: Calme.lineBottom
    // Au repos la ligne monte, au-dessus des activités ; devant des fenêtres,
    // elle redescend. Elle monte dans la surface : la marge et la zone
    // réservée à KWin ne bougent pas, les fenêtres gardent leur place.
    readonly property real lift: windowed ? 0 : Calme.restLineBottom - Calme.lineBottom
    property real liftShown: lift
    Behavior on liftShown { NumberAnimation { duration: Calme.normal; easing.type: Easing.OutCubic } }

    // La lumière d'Airi
    property bool pleased: false
    property bool failed: false

    // La réponse de la dernière demande, puis plus rien
    property string reply: ""
    property bool replyWarm: false
    function say(text, warm) {
        if (!text)
            return
        reply = text
        replyWarm = warm === true
        replyTimer.restart()
    }
    Timer {
        id: replyTimer
        interval: 6000 * ThemeManager.displayTime
        onTriggered: askWindow.reply = ""
    }

    signal leaveRequested()

    // L'utilisateur demande quelque chose (Meta, clic ou frappe)
    property bool asking: false
    readonly property bool opened: asking || askBar.searching
    // Pour Airi (AiriWindow.qml) : une demande est écrite, et la largeur
    // actuelle de la barre
    readonly property bool searching: askBar.searching
    readonly property real barWidth: askBar.barItem.width

    // Une fenêtre du bureau courant, non réduite, touche ce rectangle
    // (en coordonnées du bureau entier)
    function windowOver(left, top, width, height) {
        const desktop = WorkspaceControl.desktopIds[WorkspaceControl.currentIndex]
        return TaskManager.windows.some(window => !window.minimized
            && (!desktop || window.desktops.length === 0 || window.desktops.includes(desktop))
            && window.x < left + width && window.x + window.width > left
            && window.y < top + height && window.y + window.height > top)
    }

    readonly property bool windowed: screenInfo !== null
        && windowOver(screenInfo.virtualX, screenInfo.virtualY, screenInfo.width, screenInfo.height)

    // La même question pour une bande à la largeur de la ligne, à « above »
    // pixels de son bas et haute de « tall »
    function underLine(above, tall) {
        if (!screenInfo || (autoHide && reveal === 0))
            return false
        const wide = askBar.barItem.width
        const bottom = screenInfo.virtualY + screenInfo.height - bottomOffset - liftShown
        return windowOver(screenInfo.virtualX + (screenInfo.width - wide) / 2,
                          bottom - above - tall, wide, tall)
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

    // Le haut de l'écran reste au bord (EdgeWindow)
    readonly property int topReserved: 34
    readonly property string screenName: screenInfo ? screenInfo.name : ""

    function open(text) {
        reply = ""
        asking = true
        askBar.prepare(text)
        TaskManager.focusAsk(screenName)
    }

    // Un Wi-Fi protégé choisi dans le contrôle éphémère : son mot de passe
    function password(ssid) {
        open("")
        askBar.askPassword(ssid)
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
    width: Math.min(640, screenInfo ? screenInfo.width - 32 : 640)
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
    // Toujours réservée, même sans fenêtre : une fenêtre qu'on remet (Alt+Tab)
    // doit trouver tout de suite la bonne place, pas attendre que la ligne
    // sache qu'elle est revenue
    LayerShell.Window.exclusionZone: autoHide && covered ? 0
        : autoHide ? 50 + bottomOffset : 50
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
        const tall = askBar.panelShown ? askBar.implicitHeight : askBar.barItem.height
        const wide = askBar.panelShown ? width : askBar.barItem.width
        const left = Math.floor((width - wide) / 2)
        if (!autoHide)
            return Qt.rect(left, height - tall - liftShown, Math.ceil(wide), Math.ceil(tall))
        // Cachée : un liseré au bord. Visible : jusqu'au bord, pour que le
        // pointeur ne la perde pas dans l'écart du dessous.
        const depth = !revealed && reveal === 0 ? hiddenStrip
            : Math.ceil(tall) + bottomOffset + liftShown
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
                - (1 - askWindow.reveal) * (askWindow.bottomOffset + height) + askWindow.liftShown
            : askWindow.liftShown
        maximumHeight: askWindow.height - askWindow.liftShown - (askWindow.autoHide ? askWindow.bottomOffset : 0)

        overWindows: askWindow.windowed
        backed: askWindow.underLine(0, barItem.height)
        unread: NotificationManager.unreadCount
        notifications: NotificationManager.notifications.filter(n => !n.read)
        pleased: askWindow.pleased
        failed: askWindow.failed
        bottomOffset: askWindow.bottomOffset + askWindow.liftShown

        onActivationRequested: {
            if (!askWindow.asking) {
                askWindow.asking = true
                TaskManager.focusAsk(askWindow.screenName)
            }
        }
        onCloseRequested: askWindow.close()
        onLeaveRequested: askWindow.leaveRequested()
    }

    // La réponse : une ligne au-dessus du trait, qui s'efface seule. Sur une
    // fenêtre, elle a son fond
    Rectangle {
        x: answer.x - 14
        y: answer.y - 6
        width: answer.width + 28
        height: answer.height + 12
        radius: 12
        color: Calme.paper
        visible: answer.visible && askWindow.underLine(askBar.barItem.height + 6, answer.height + 12)
        opacity: answer.opacity
    }

    Text {
        id: answer


        anchors {
            bottom: askBar.bottom
            bottomMargin: askBar.barItem.height + 12
        }
        width: askBar.barItem.width - 28
        x: (askWindow.width - askBar.barItem.width) / 2 + 28
        horizontalAlignment: Text.AlignLeft
        visible: opacity > 0
        opacity: askWindow.reply !== "" && !askBar.panelShown ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: Calme.normal } }
        textFormat: Text.PlainText
        elide: Text.ElideRight
        maximumLineCount: 2
        wrapMode: Text.Wrap
        text: askWindow.reply
        color: askWindow.replyWarm ? Calme.warm : Calme.ink
        font { family: Calme.font; pixelSize: Theme.scaled(15) }
        Accessible.role: Accessible.StaticText
        Accessible.name: text
    }
}
