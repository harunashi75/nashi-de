import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Calme, au travail : il n'y a plus de barre en haut. Le pointeur qui touche
// le bord fait apparaître une ligne : l'heure, ce qui attend, l'état de
// l'ordinateur, et « repos » pour revenir au bureau. Caché, le bord ne
// prend qu'un pixel aux fenêtres.
Window {
    id: edge

    required property var screenInfo
    signal askRequested(string text)

    property bool revealed: false
    // Venu par Tab depuis la ligne vide : il reste tant qu'on y est
    property bool keyboard: false

    function open() {
        keyboard = true
        revealed = true
        Qt.callLater(() => {
            edge.requestActivate()
            const first = parts.nextItemInFocusChain(true)
            if (first)
                first.forceActiveFocus(Qt.TabFocusReason)
        })
    }

    function leave() {
        keyboard = false
        revealed = hover.hovered
    }

    onActiveChanged: if (!active && keyboard) leave()
    property date now: new Date()

    readonly property int unread: NotificationManager.unreadCount

    readonly property string status: {
        const parts = []
        if (PowerControl.batteryAvailable)
            parts.push((PowerControl.batteryCharging ? qsTr("en charge %1 %") : qsTr("%1 %"))
                .arg(PowerControl.batteryPercent))
        if (NetworkControl && NetworkControl.networkAvailable)
            parts.push(!NetworkControl.networkConnected ? qsTr("hors ligne")
                : NetworkControl.ssid !== "" ? NetworkControl.ssid : qsTr("en ligne"))
        if (ThemeManager.doNotDisturb)
            parts.push(qsTr("calme"))
        // « ne retiens rien » : on le voit, pour ne pas l'oublier
        if (Memory.paused)
            parts.push(qsTr("mémoire en pause"))
        return parts.join("   ")
    }

    visible: true
    title: "Nashi Edge"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    height: 34

    // Pas « dock » : le script KWin donne le clavier au seul « dock », la ligne
    LayerShell.Window.scope: "nashi-edge"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors: LayerShell.Window.AnchorTop
        | LayerShell.Window.AnchorLeft | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity: keyboard
        ? LayerShell.Window.KeyboardInteractivityOnDemand
        : LayerShell.Window.KeyboardInteractivityNone

    // Caché : un pixel en haut ; révélé : toute la ligne
    readonly property rect inputRect: revealed ? Qt.rect(0, 0, width, height) : Qt.rect(0, 0, width, 1)
    onInputRectChanged: WindowMask.setInputRect(edge, inputRect)
    Component.onCompleted: WindowMask.setInputRect(edge, inputRect)

    // Un court délai avant d'apparaître : traverser le bord ne suffit pas
    Timer {
        id: revealTimer
        interval: edge.revealed ? 500 : 220
        onTriggered: edge.revealed = hover.hovered || edge.keyboard
    }

    Timer {
        interval: 1000
        running: edge.revealed
        repeat: true
        triggeredOnStart: true
        onTriggered: edge.now = new Date()
    }

    HoverHandler {
        id: hover
        onHoveredChanged: revealTimer.restart()
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.withAlpha(Calme.bg, 0.92)
        opacity: edge.revealed ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: Calme.fast } }

        Row {
            id: parts

            anchors.centerIn: parent
            spacing: 18

            Keys.onEscapePressed: {
                edge.leave()
                edge.askRequested("")
            }

            component Part: Text {
                property bool action: false
                signal clicked()
                color: action && partPress.lit ? Calme.ink : Calme.soft
                font { family: Calme.font; pixelSize: Theme.scaled(13) }
                Accessible.role: Accessible.StaticText
                Accessible.name: text
                Accessible.ignored: action
                NPress {
                    id: partPress
                    enabled: parent.action
                    onClicked: parent.clicked()
                }
            }
            component Dot: Text {
                text: "·"
                color: Calme.trace
                font { family: Calme.font; pixelSize: Theme.scaled(13) }
            }

            Part {
                text: Qt.formatTime(edge.now, Qt.locale().timeFormat(Locale.ShortFormat).toLowerCase().indexOf("a") >= 0
                    ? "h:mm" : "HH:mm")
                color: Calme.ink
            }
            // L'activité en cours : la toucher montre les activités (et « ranger »)
            Dot { visible: Activities.current !== "" }
            Part {
                visible: Activities.current !== ""
                action: true
                text: Activities.current
                color: Calme.light
                onClicked: edge.askRequested(qsTr("activités"))
            }
            Dot { visible: edge.unread > 0 }
            Part {
                visible: edge.unread > 0
                action: true
                text: qsTr("%n notification(s)", "", edge.unread)
                color: Calme.warm
                onClicked: edge.askRequested(qsTr("notifications"))
            }
            Dot { visible: edge.status !== "" }
            Part {
                visible: edge.status !== ""
                text: edge.status
            }
            Dot {}
            Part {
                action: true
                text: qsTr("repos")
                onClicked: {
                    edge.keyboard = false
                    edge.revealed = false
                    AppLauncher.showDesktop()
                }
            }
        }
    }
}
