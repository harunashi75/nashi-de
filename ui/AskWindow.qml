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
        // La notification laisse la place, et reste dans la liste
        note = null
        reply = text
        replyWarm = warm === true
        replyTimer.restart()
    }
    Timer {
        id: replyTimer
        interval: 6000 * ThemeManager.displayTime
        onTriggered: {
            askWindow.reply = ""
            askWindow.note = askWindow.waitingNote
            askWindow.waitingNote = null
        }
    }

    // Une notification qui arrive : écrite au-dessus de la ligne, ou des
    // points quand elle est cachée. Elle ne coupe jamais une réponse
    property var note: null
    property var waitingNote: null
    function notify(notification) {
        if (reply !== "")
            waitingNote = notification
        else
            note = notification
    }
    Connections {
        target: NotificationManager
        // Lue ou retirée ailleurs
        function onNotificationsChanged() {
            const waits = item => item !== null
                && NotificationManager.notifications.some(n => n.id === item.id && !n.read)
            if (askWindow.note !== null && !waits(askWindow.note))
                askWindow.note = null
            if (askWindow.waitingNote !== null && !waits(askWindow.waitingNote))
                askWindow.waitingNote = null
        }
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
        return TaskManager.windows.some(window => !window.minimized
            && Calme.inSpace(window)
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
    // Spatial remet aussitôt cette fenêtre à sa place, au-dessus de la ligne
    // (LibreOffice s'ouvre maximisé). S'effacer entre-temps agrandirait la place
    // disponible, et la ligne reviendrait par-dessus la fenêtre
    function willBePlaced(window) {
        return TaskManager.spatialEnabled && window.tileable && !window.fullScreen
            && window.desktops.length === 1
    }

    // Une fenêtre maximisée du bureau courant occupe cet écran
    readonly property bool covered: {
        return TaskManager.windows.some(window => window.maximized && !window.minimized
            && !willBePlaced(window)
            && window.screen === screenName
            && Calme.inSpace(window))
    }
    readonly property bool wanted: !autoHide || !covered || opened || askBar.menuOpen
    property bool revealed: true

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
        } else if ((hover.hovered && !noteLine.hovered) === revealed) {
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
        onTriggered: askWindow.revealed = askWindow.wanted || (hover.hovered && !noteLine.hovered)
    }

    // Le haut de l'écran reste au bord (EdgeWindow)
    readonly property int topReserved: 34
    readonly property string screenName: screenInfo ? screenInfo.name : ""

    function open(text) {
        reply = ""
        note = null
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
    // Jusqu'au bord : les points y sont, et le pointeur s'y sent
    height: Math.max(64, (screenInfo ? screenInfo.height : 600) - topReserved)
    title: "Nashi Ask"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint

    // « dock » : sans animation de KWin, et reconnu par le script nashi-bridge
    LayerShell.Window.scope: "dock"
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.anchors: LayerShell.Window.AnchorBottom
    // Toujours réservée, même sans fenêtre : une fenêtre qu'on remet (Alt+Tab)
    // doit trouver tout de suite la bonne place, pas attendre que la ligne
    // sache qu'elle est revenue. Devant une fenêtre maximisée, seulement la
    // bande des points
    LayerShell.Window.exclusionZone: autoHide && covered ? dotsStrip : 50 + bottomOffset
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityOnDemand

    // Un autre élément a pris le clavier : la demande est abandonnée
    onActiveChanged: {
        if (!active) {
            asking = false
            askBar.reset()
            askBar.focusLine()
        }
    }

    // Les points des fenêtres, sous le trait. Devant une fenêtre maximisée ils
    // restent seuls, dans une bande plus fine tout en bas
    readonly property int dotsStrip: 16
    readonly property real dotsHeight: dotsStrip + (bottomOffset - 2 - dotsStrip) * reveal

    readonly property rect inputRect: {
        const tall = askBar.panelShown ? askBar.implicitHeight : askBar.barItem.height
        const wide = askBar.panelShown ? width : askBar.barItem.width
        const left = Math.floor((width - wide) / 2)
        // Cachée : la bande des points, qui la rappelle. Revenue devant une
        // fenêtre maximisée : jusqu'au bord, pour que le pointeur ne la perde
        // pas dans l'écart du dessous.
        if (autoHide && covered) {
            const depth = !revealed && reveal === 0 ? dotsStrip : Math.ceil(tall) + bottomOffset
            return Qt.rect(left, height - depth, Math.ceil(wide), depth)
        }
        return Qt.rect(left, height - tall - bottomOffset - liftShown, Math.ceil(wide), Math.ceil(tall))
    }
    // À part de la ligne : entre les deux, au repos, on touche les activités
    readonly property rect dotsRect: dots.visible
        ? Qt.rect(Math.floor(dots.x), Math.floor(dots.y), Math.ceil(dots.width), Math.ceil(dots.height))
        : Qt.rect(0, 0, 0, 0)
    readonly property rect noteRect: noteLine.open && noteLine.visible
        ? Qt.rect(Math.floor(noteBack.x), Math.floor(noteBack.y), Math.ceil(noteBack.width), Math.ceil(noteBack.height))
        : Qt.rect(0, 0, 0, 0)
    function updateMask() {
        WindowMask.setInputRect(askWindow, inputRect, dotsRect, noteRect)
    }
    onNoteRectChanged: updateMask()
    onInputRectChanged: updateMask()
    onDotsRectChanged: updateMask()
    Component.onCompleted: {
        revealed = wanted
        updateMask()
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
        anchors.bottomMargin: askWindow.bottomOffset
            - (1 - askWindow.reveal) * (askWindow.bottomOffset + height) + askWindow.liftShown
        maximumHeight: askWindow.height - askWindow.liftShown - askWindow.bottomOffset
        // Cachée sous le bord, sa lueur déborderait sur les points
        opacity: askWindow.reveal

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
        onWindowsRequested: dots.takeFocus()
    }

    // Un fond si une fenêtre flottante passe dessous, comme pour la ligne
    Rectangle {
        anchors { fill: dots; leftMargin: -8; rightMargin: -8 }
        radius: 8
        color: Calme.paper
        visible: dots.visible && askWindow.underLine(-askWindow.bottomOffset, dots.height)
    }

    WindowDots {
        id: dots

        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom }
        anchors.bottomMargin: askWindow.liftShown
        width: implicitWidth
        height: askWindow.dotsHeight

        windows: TaskManager.windows
        spaceIds: WorkspaceControl.desktopIds
        spaceNames: WorkspaceControl.names
        currentSpace: WorkspaceControl.currentIndex
        maximumWidth: askBar.barItem.width

        onPicked: internalId => TaskManager.restoreWindow(internalId)
        onMoved: (internalId, space) => TaskManager.moveWindow(internalId, space)
        onLeaveRequested: text => {
            askBar.focusLine()
            askBar.type(text)
        }
    }

    // On arrive dans un autre espace : son nom, un instant. Un court délai,
    // le temps que la liste des fenêtres suive
    property string spaceId: ""
    property bool arrived: false
    readonly property string spaceTitle: TaskManager.windows.some(window => Calme.inSpace(window))
        ? WorkspaceControl.currentName : qsTr("espace vide")
    Connections {
        target: WorkspaceControl
        function onCurrentChanged() {
            const id = WorkspaceControl.desktopIds[WorkspaceControl.currentIndex] ?? ""
            if (id === "" || id === askWindow.spaceId)
                return
            const first = askWindow.spaceId === ""
            askWindow.spaceId = id
            if (!first)
                arrival.restart()
        }
    }
    Timer {
        id: arrival
        interval: 90
        onTriggered: {
            askWindow.arrived = true
            departure.restart()
        }
    }
    Timer {
        id: departure
        interval: 1600 * ThemeManager.displayTime
        onTriggered: askWindow.arrived = false
    }

    // Le nom d'une fenêtre, au survol de son point, ou celui de l'espace
    Rectangle {
        anchors { fill: dotName; margins: -6; leftMargin: -14; rightMargin: -14 }
        radius: 12
        color: Calme.paper
        visible: dotName.visible && askWindow.windowed
        opacity: dotName.opacity
    }

    Text {
        id: dotName

        // Gardé le temps du fondu
        property string shown: ""
        readonly property string wanted: askBar.panelShown ? "" : dots.label !== "" ? dots.label
            : askWindow.arrived ? askWindow.spaceTitle : ""
        onWantedChanged: if (wanted !== "") shown = wanted

        anchors {
            horizontalCenter: parent.horizontalCenter
            bottom: parent.bottom
            // Au-dessus de la ligne ; cachée, juste au-dessus des points
            bottomMargin: askWindow.dotsStrip + 12 + askWindow.liftShown
                + askWindow.reveal * (askWindow.bottomOffset + askBar.barItem.height - askWindow.dotsStrip)
        }
        width: Math.min(implicitWidth, askBar.barItem.width - 28)
        visible: opacity > 0
        opacity: wanted !== "" ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: Calme.fast } }
        textFormat: Text.PlainText
        elide: Text.ElideRight
        maximumLineCount: 1
        text: shown
        color: Calme.ink
        font { family: Calme.font; pixelSize: Theme.scaled(14) }
    }

    // Une notification, au même endroit que la réponse
    Rectangle {
        id: noteBack
        anchors { fill: noteLine; margins: -9; leftMargin: -14; rightMargin: -14 }
        radius: 10
        color: Calme.paper
        border { width: 1; color: Calme.track }
        visible: noteLine.visible
        opacity: noteLine.opacity
    }
    NoteLine {
        id: noteLine

        anchors {
            horizontalCenter: parent.horizontalCenter
            bottom: parent.bottom
            bottomMargin: askWindow.dotsStrip + 18 + askWindow.liftShown
                + askWindow.reveal * (askWindow.bottomOffset + askBar.barItem.height - askWindow.dotsStrip)
        }
        width: askBar.barItem.width - 28
        note: askBar.panelShown || dotName.wanted !== "" ? null : askWindow.note
        onHoveredChanged: askWindow.updateReveal()
        onActed: key => NotificationManager.invokeAction(askWindow.note.id, key)
        onLater: askWindow.note = null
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
        opacity: askWindow.reply !== "" && !askBar.panelShown && dotName.wanted === "" ? 1 : 0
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
