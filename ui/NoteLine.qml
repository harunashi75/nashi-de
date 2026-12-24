pragma ComponentBehavior: Bound

import QtQuick
import NashiUI
import NashiKit

// Une notification, écrite un instant au-dessus de la ligne : sa phrase, ce
// qu'elle propose, et « plus tard », qui la laisse dans la liste. Elle attend
// tant que le pointeur est dessus.
Item {
    id: line

    // Celle de NotificationManager ; null : rien
    property var note: null
    // Gardée le temps du fondu
    property var shown: ({})
    readonly property bool hovered: hover.hovered
    readonly property bool open: note !== null

    // Le premier bouton proposé : un clic sur elle (« default »), sinon le sien
    readonly property string action: {
        const actions = shown.actions ?? []
        return actions.indexOf("default") % 2 === 0 ? "default" : actions[0] ?? ""
    }
    readonly property string actionLabel: {
        const actions = shown.actions ?? []
        // Une seule langue : « voir », quoi que dise l'application de son clic
        return action === "" ? "" : action === "default" ? qsTr("voir") : actions[1] ?? ""
    }

    signal acted(string key)
    signal later()

    // Le corps peut porter un peu de balisage (la norme le permet)
    function plain(text) {
        return String(text ?? "").replace(/<[^>]*>/g, "").replace(/&lt;/g, "<").replace(/&gt;/g, ">")
            .replace(/&quot;/g, "\"").replace(/&apos;|&#39;/g, "'").replace(/&amp;/g, "&").replace(/\s+/g, " ").trim()
    }

    onNoteChanged: {
        if (note === null)
            return
        shown = note
        rest.restart()
    }

    implicitHeight: Math.max(message.implicitHeight, 20)
    visible: opacity > 0
    opacity: open ? 1 : 0
    Behavior on opacity { NumberAnimation { duration: Calme.normal } }

    Accessible.role: Accessible.AlertMessage
    Accessible.name: message.text

    Timer {
        id: rest
        interval: Math.max(12000, 6000 * ThemeManager.displayTime)
        running: line.open && !hover.hovered
        onTriggered: line.later()
    }
    HoverHandler {
        id: hover
        margin: 10
    }

    Text {
        id: message

        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(implicitWidth, line.width - words.width - 20)
        textFormat: Text.PlainText
        elide: Text.ElideRight
        maximumLineCount: 1
        text: [line.plain(line.shown.summary) || line.plain(line.shown.appName), line.plain(line.shown.body)]
            .filter(part => part !== "").join(" · ")
        color: line.shown.urgency === 2 ? Calme.warm : Calme.ink
        font { family: Calme.font; pixelSize: Theme.scaled(15) }
    }
    Row {
        id: words

        anchors { right: parent.right; verticalCenter: parent.verticalCenter }
        spacing: 16

        Text {
            objectName: "act"
            visible: text !== ""
            textFormat: Text.PlainText
            text: line.actionLabel
            color: actPress.lit ? Calme.ink : Calme.soft
            font { family: Calme.font; pixelSize: Theme.scaled(15) }
            NPress { id: actPress; onClicked: line.acted(line.action) }
        }
        Text {
            objectName: "later"
            text: qsTr("plus tard")
            color: laterPress.lit ? Calme.ink : Calme.soft
            font { family: Calme.font; pixelSize: Theme.scaled(15) }
            NPress { id: laterPress; onClicked: line.later() }
        }
    }
}
