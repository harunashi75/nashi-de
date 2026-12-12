pragma ComponentBehavior: Bound

import QtCore
import QtQuick
import NashiKit

// Plus de liste : chaque note est une pensée qui flotte. Celles qui partagent
// un mot se relient, et on les range où l'on veut.
NScene {
    id: view

    required property var store

    signal opened(var note)

    // Sous le trou noir, en attente de confirmation
    property var doomed: null

    readonly property var all: store.revision >= 0 ? store.notes() : []
    readonly property var found: typed.trim() === "" ? [] : store.notes(typed.trim()).map(n => n.id)
    // Les plus récentes, plus les anciennes que la saisie retrouve
    readonly property var shown: all.filter((n, i) => i < 16 || found.indexOf(n.id) >= 0).slice(0, 28)
    readonly property var places: JSON.parse(memory.places)

    help: all.length
        ? qsTr("Touche une pensée pour l’ouvrir, range-la où tu veux, glisse-la dans le trou noir pour l’oublier.")
        : qsTr("Écris une pensée et lâche-la : elle restera là.")
    placeholder: qsTr("Une pensée, puis Entrée…")

    onAsked: phrase => {
        if (store.save("", phrase, "") !== "")
            say(qsTr("Je la garde."))
    }
    onShownChanged: links.requestPaint()

    Settings {
        id: memory

        category: "orbit"
        property string places: "{}"
    }

    function keep(id, x, y) {
        const next = JSON.parse(memory.places)
        next[id] = [x / stageItem.width, y / stageItem.height]
        memory.places = JSON.stringify(next)
    }

    // Les mots d'au moins cinq lettres, pour relier les sujets voisins
    function words(note) {
        const text = (note.title + " " + note.text.slice(0, 400)).toLocaleLowerCase()
        return text.split(/[^a-z0-9à-öø-ÿœ]+/).filter(w => w.length >= 5)
    }

    property var bubbles: []

    Canvas {
        id: links

        anchors.fill: parent
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            ctx.strokeStyle = Theme.hue(0.6, 0)
            ctx.lineWidth = 1.5
            const list = view.bubbles.slice(0, view.shown.length)
            const sets = list.map(b => b ? new Set(view.words(b.modelData)) : new Set())
            for (let i = 0; i < list.length; ++i) {
                for (let j = i + 1; j < list.length; ++j) {
                    if (!list[i] || !list[j] || ![...sets[i]].some(w => sets[j].has(w)))
                        continue
                    ctx.beginPath()
                    ctx.moveTo(list[i].cx, list[i].cy)
                    ctx.lineTo(list[j].cx, list[j].cy)
                    ctx.stroke()
                }
            }
        }
    }
    onTChanged: links.requestPaint()

    NHole {
        id: hole

        cx: view.stageItem.width - 44
        cy: view.stageItem.height - 44
        visible: view.all.length > 0
    }

    Repeater {
        model: view.shown

        delegate: NOrb {
            id: bubble

            required property var modelData
            required property int index

            readonly property var place: view.places[modelData.id]
            readonly property real angle: index * 2.4 - Math.PI / 2
            readonly property real spread: view.reach * 0.62 * Math.sqrt(index)
            readonly property bool matches: view.found.indexOf(modelData.id) >= 0
            property real px: -1
            property real py: -1

            function inside(value, size) { return Math.max(radius, Math.min(size - radius, value)) }

            cx: px >= 0 ? px : inside(place ? place[0] * view.stageItem.width
                    : view.cx + Math.cos(angle) * spread * 1.45, view.stageItem.width)
            cy: (py >= 0 ? py : inside(place ? place[1] * view.stageItem.height
                    : view.cy + Math.sin(angle) * spread * 0.8, view.stageItem.height))
                + (grip.pressed ? 0 : Math.sin(view.t * 0.8 + index * 2) * 3)
            // Plus la note est longue, plus la pensée pèse
            radius: Math.min(70, 40 + Math.sqrt(modelData.text.length))
            hue: ((modelData.id.charCodeAt(0) + modelData.id.charCodeAt(modelData.id.length - 1)) % 7) * 0.06 - 0.18
            selected: matches || grip.pressed
            opacity: view.found.length && !matches ? 0.3 : 1
            z: grip.pressed ? 2 : 1

            activeFocusOnTab: true
            Accessible.role: Accessible.Button
            Accessible.name: title.text
            Keys.onReturnPressed: view.opened(modelData)
            Keys.onDeletePressed: view.doomed = modelData

            Text {
                id: title

                anchors.centerIn: parent
                width: parent.width - 14
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                maximumLineCount: 3
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: bubble.modelData.title || bubble.modelData.text.slice(0, 60) || qsTr("Sans titre")
                color: Theme.textColor
                font.pixelSize: 12
            }

            MouseArea {
                id: grip

                property point from
                property bool moved: false

                anchors.fill: parent
                cursorShape: pressed ? Qt.ClosedHandCursor : Qt.PointingHandCursor

                onPressed: mouse => {
                    from = mapToItem(view.stageItem, mouse.x, mouse.y)
                    moved = false
                }
                onPositionChanged: mouse => {
                    const at = mapToItem(view.stageItem, mouse.x, mouse.y)
                    if (!moved && Math.hypot(at.x - from.x, at.y - from.y) < 6)
                        return
                    if (!moved) {
                        bubble.px = bubble.cx
                        bubble.py = bubble.cy
                        moved = true
                    }
                    bubble.px = bubble.inside(bubble.px + at.x - from.x, view.stageItem.width)
                    bubble.py = bubble.inside(bubble.py + at.y - from.y, view.stageItem.height)
                    from = at
                    links.requestPaint()
                }
                onReleased: {
                    if (!moved)
                        view.opened(bubble.modelData)
                    else if (hole.swallows(bubble.px, bubble.py, bubble.radius * 0.5))
                        view.doomed = bubble.modelData
                    else
                        view.keep(bubble.modelData.id, bubble.px, bubble.py)
                }
            }
        }
        onItemAdded: (index, item) => {
            view.bubbles[index] = item
            Qt.callLater(links.requestPaint)
        }
    }

    Column {
        anchors { right: parent.right; bottom: parent.bottom; rightMargin: 4; bottomMargin: 80 }
        visible: view.doomed !== null
        spacing: 8
        z: 3

        NHold {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("maintiens pour oublier")
            onHeld: {
                view.store.remove(view.doomed.id)
                view.doomed = null
            }
        }
        NPill {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("garder")
            onClicked: view.doomed = null
        }
    }
}
