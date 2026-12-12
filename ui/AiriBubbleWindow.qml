pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

import "notifications"

// La bulle d'Airi : les notifications du système, ce qu'elle remarque et ses
// propositions quand on clique sur elle. Au-dessus du robot du bureau ; s'il
// n'est pas à l'écran (fenêtre agrandie, dock, autre écran), un petit Airi
// vient au coin avec sa bulle.
// La surface garde sa taille ; seules la bulle et le robot reçoivent le
// pointeur.
Window {
    id: bubbleWindow

    required property var screenInfo
    // Le robot du bureau (AiriWindow.qml), quand il est à cet écran
    property bool robotShown: false
    property real robotX: 0
    property int robotSize: 88
    property int robotMargin: 0

    signal centerRequested()

    // Ce que la bulle montre, ou null : { type, header, title, body, id,
    // actions (notification), choices [{ label, run }], urgent }
    property var message: null
    // Les notifications qui attendent leur tour
    property var queue: []
    property bool closing: false
    readonly property bool speaking: message !== null
    readonly property int waiting: queue.length

    // Au-delà, elles sont résumées plutôt que dites une par une
    readonly property int queueLimit: 3

    function notify(notification) {
        const next = {
            type: "notification",
            header: notification.appName || qsTr("Notification"),
            title: String(notification.summary ?? ""),
            body: String(notification.body ?? ""),
            id: notification.id ?? 0,
            actions: notification.actions ?? [],
            urgent: notification.urgency === 2,
            choices: []
        }
        // La même, mise à jour : elle change sur place
        if (message?.type === "notification" && message.id === next.id) {
            display(next)
            return
        }
        if (message?.type === "notification") {
            queue = queue.filter(item => item.id !== next.id).concat([next])
            if (!message.urgent)
                restartTimer(3500)
            return
        }
        display(next)
    }

    // Une remarque d'Airi ; les notifications passent devant
    function say(title, body, choices) {
        if (message?.type === "notification")
            return false
        display({ type: "remark", header: "Airi", title: title, body: body ?? "", id: 0, actions: [],
                  urgent: false, choices: choices ?? [] })
        return true
    }

    function ask(title, choices) {
        if (message?.type === "notification") {
            next()
            return
        }
        display({ type: "menu", header: "Airi", title: title, body: "", id: 0, actions: [],
                  urgent: false, choices: choices })
    }

    // Un panneau s'ouvre ou on ne veut plus être dérangé
    function clear() {
        queue = []
        close()
    }

    function close() {
        hideTimer.stop()
        if (message !== null) {
            closing = true
            closeTimer.restart()
        }
    }

    // La suivante, sinon on se tait
    function next() {
        if (queue.length === 0) {
            close()
            return
        }
        if (queue.length > queueLimit) {
            const count = queue.length
            queue = []
            display({ type: "notification", header: "Airi", title: qsTr("%n autres notifications", "", count),
                      body: "", id: -1, actions: [], urgent: false,
                      choices: [{ label: qsTr("Les voir"), run: () => bubbleWindow.centerRequested() }] })
            return
        }
        const rest = queue.slice(1)
        const first = queue[0]
        queue = rest
        display(first)
    }

    function display(content) {
        closeTimer.stop()
        closing = false
        message = content
        // Critique : elle reste jusqu'à ce qu'on la ferme
        if (content.urgent)
            hideTimer.stop()
        else
            restartTimer(content.type === "menu" || content.actions.length > 0 ? 12000
                : queue.length > 0 ? 3500 : content.type === "remark" ? 5000 : 6500)
    }

    function restartTimer(duration) {
        hideTimer.interval = duration
        if (!hover.hovered)
            hideTimer.restart()
    }

    Timer {
        id: hideTimer

        onTriggered: bubbleWindow.next()
    }

    // Le temps du fondu de sortie
    Timer {
        id: closeTimer

        interval: Theme.motionNormal
        onTriggered: {
            bubbleWindow.message = null
            bubbleWindow.closing = false
        }
    }

    visible: message !== null
    width: screenInfo ? screenInfo.width : 1280
    height: Math.min(560, screenInfo ? screenInfo.height : 560)
    title: "Nashi Airi Bulle"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    LayerShell.Window.scope: "nashi-popups"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors: LayerShell.Window.AnchorBottom | LayerShell.Window.AnchorLeft
        | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone

    // Le robot que la bulle désigne : celui du bureau, ou le sien
    readonly property int ownSize: 72
    readonly property real headX: robotShown ? robotX + robotSize / 2 : width - 16 - ownSize / 2
    readonly property real headTop: robotShown ? height - robotMargin - robotSize : height - 16 - ownSize

    readonly property rect inputRect: {
        const left = robotShown ? bubble.x : Math.min(bubble.x, width - 16 - ownSize)
        const right = robotShown ? bubble.x + bubble.width : Math.max(bubble.x + bubble.width, width - 16)
        const bottom = robotShown ? bubble.y + bubble.height + 12 : height - 16
        return Qt.rect(left, bubble.y, Math.ceil(right - left), Math.ceil(bottom - bubble.y))
    }
    onInputRectChanged: WindowMask.setInputRect(bubbleWindow, inputRect)
    onVisibleChanged: if (visible) WindowMask.setInputRect(bubbleWindow, inputRect)

    NAiri {
        visible: !bubbleWindow.robotShown
        x: parent.width - 16 - width
        y: parent.height - 16 - height
        width: bubbleWindow.ownSize
        mood: bubbleWindow.message?.urgent ? "error" : "happy"
        animated: visible && !Theme.reduceMotion
        opacity: bubble.opacity
    }

    // La pointe, vers la tête d'Airi
    Rectangle {
        width: 16
        height: 16
        x: Math.max(bubble.x + 22, Math.min(bubble.x + bubble.width - 38, bubbleWindow.headX - 8))
        y: bubble.y + bubble.height - 9
        rotation: 45
        color: bubble.color
        border.width: 1
        border.color: bubble.border.color
        opacity: bubble.opacity
    }

    Rectangle {
        id: bubble

        width: Math.min(344, bubbleWindow.width - 24)
        height: column.implicitHeight + 28
        x: Math.max(12, Math.min(bubbleWindow.width - width - 12, bubbleWindow.headX - 72))
        y: bubbleWindow.headTop - height - 14
        radius: 24
        color: Theme.strongGlassColor
        border.width: 1
        border.color: bubbleWindow.message?.urgent ? Theme.dangerColor : Theme.hairlineColor

        opacity: bubbleWindow.speaking && !bubbleWindow.closing ? 1 : 0
        scale: opacity < 1 ? 0.94 + 0.06 * opacity : 1
        transformOrigin: Item.Bottom
        Behavior on opacity {
            NumberAnimation { duration: Theme.motionNormal; easing.type: Easing.OutCubic }
        }

        Accessible.role: Accessible.AlertMessage
        Accessible.name: (bubbleWindow.message?.header ?? "") + " : " + (bubbleWindow.message?.title ?? "")

        HoverHandler {
            id: hover

            onHoveredChanged: {
                if (hovered)
                    hideTimer.stop()
                else if (bubbleWindow.message && !bubbleWindow.message.urgent && !bubbleWindow.closing)
                    hideTimer.restart()
            }
        }

        // Le clic sur une notification : son action « default »
        MouseArea {
            readonly property bool hasDefault: (bubbleWindow.message?.actions.indexOf("default") ?? -1) % 2 === 0

            anchors.fill: parent
            cursorShape: hasDefault ? Qt.PointingHandCursor : Qt.ArrowCursor
            onClicked: {
                if (!hasDefault)
                    return
                NotificationManager.invokeAction(bubbleWindow.message.id, "default")
                bubbleWindow.next()
            }
        }

        Column {
            id: column

            x: 18
            y: 14
            width: parent.width - 36
            spacing: 5

            Text {
                width: parent.width - 28
                textFormat: Text.PlainText
                elide: Text.ElideRight
                text: (bubbleWindow.message?.header ?? "")
                    + (bubbleWindow.waiting > 0 ? "  ·  +" + bubbleWindow.waiting : "")
                color: Theme.accentTextColor
                font { family: "Ubuntu"; pixelSize: 12; weight: Font.DemiBold }
            }
            Text {
                width: parent.width
                visible: text !== ""
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                maximumLineCount: 3
                elide: Text.ElideRight
                text: bubbleWindow.message?.title ?? ""
                color: Theme.textColor
                font { family: "Ubuntu"; pixelSize: 15; weight: Font.Medium }
            }
            Text {
                width: parent.width
                visible: text !== ""
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                maximumLineCount: 5
                elide: Text.ElideRight
                text: bubbleWindow.message?.body ?? ""
                color: Theme.mutedTextColor
                font { family: "Ubuntu"; pixelSize: 13 }
            }
            NotificationActions {
                topPadding: 5
                notificationId: bubbleWindow.message?.id ?? 0
                actions: bubbleWindow.message?.actions ?? []
                onInvoked: bubbleWindow.next()
            }
            Flow {
                width: parent.width
                visible: choices.count > 0
                topPadding: 5
                spacing: 6

                Repeater {
                    id: choices

                    model: bubbleWindow.message?.choices ?? []

                    delegate: ShellButton {
                        required property var modelData

                        implicitHeight: 32
                        text: modelData.label
                        onClicked: {
                            const run = modelData.run
                            bubbleWindow.close()
                            run()
                        }
                    }
                }
            }
        }

        ShellButton {
            anchors { top: parent.top; right: parent.right; topMargin: 8; rightMargin: 8 }
            implicitWidth: 28
            implicitHeight: 28
            quiet: true
            text: "✕"
            Accessible.name: qsTr("Fermer la bulle")
            onClicked: bubbleWindow.next()
        }
    }
}
