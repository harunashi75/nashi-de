pragma ComponentBehavior: Bound

import QtQuick
import NashiKit

// Pas de bulles empilées : Airi répond au centre, et ce qu'elle retient
// gravite autour. On chasse un souvenir pour qu'elle l'oublie.
NScene {
    id: view

    required property var assistant
    property var facts: []
    property var messages: []

    signal spoke(string text)

    // Secondes depuis la dernière parole : les ondes s'agitent puis se calment
    property real stir: 0
    property var doomed: null
    readonly property var said: messages.length >= 2 ? messages[messages.length - 2] : null
    readonly property string answer: messages.length ? messages[messages.length - 1].content : ""

    help: assistant.error !== "" ? assistant.error
        : facts.length ? qsTr("Ce qu’elle retient de toi gravite autour d’elle. Lance un souvenir dehors pour qu’elle l’oublie.")
        : qsTr("Écris-lui. « Retiens que… » ajoute un souvenir.")
    placeholder: qsTr("Écris à %1…").arg(assistant.name)
    chips: messages.length ? [] : ["/aide", qsTr("qu’est-ce que j’ai prévu ?")]

    onAsked: phrase => {
        const memory = phrase.match(/^(?:retiens(?: que)?|remember(?: that)?)\s+(.+)$/i)
        if (memory) {
            if (assistant.addFact(memory[1]))
                say(qsTr("C’est retenu."))
        } else {
            spoke(phrase)
        }
        stir = 2.5
    }
    onTChanged: {
        stir = Math.max(0, stir - 0.04)
        waves.requestPaint()
    }

    Canvas {
        id: waves

        anchors.fill: parent
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            const base = Math.min(view.stageItem.width, view.stageItem.height) * 0.3
            ctx.lineWidth = 1.4
            for (let i = 0; i < 4; ++i) {
                ctx.strokeStyle = Theme.hue(0.4 - i * 0.07, i * 0.05)
                ctx.beginPath()
                for (let k = 0; k <= 90; ++k) {
                    const a = k / 90 * 2 * Math.PI
                    const r = base * (1 + i * 0.13) + Math.sin(a * 7 + view.t * 2 + i) * (3 + view.stir * 5)
                    const x = view.cx + Math.cos(a) * r * 1.35, y = view.cy + Math.sin(a) * r
                    k === 0 ? ctx.moveTo(x, y) : ctx.lineTo(x, y)
                }
                ctx.stroke()
            }
        }
    }

    Column {
        anchors.centerIn: parent
        width: Math.min(360, view.stageItem.width * 0.55)
        spacing: 8

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            textFormat: Text.PlainText
            visible: view.said !== null
            text: view.said ? "« " + view.said.content + " »" : ""
            color: Theme.mutedTextColor
            font.pixelSize: 12
        }
        Flickable {
            width: parent.width
            height: Math.min(reply.implicitHeight, view.stageItem.height * 0.5)
            contentHeight: reply.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            TextEdit {
                id: reply

                width: parent.width
                horizontalAlignment: TextEdit.AlignHCenter
                wrapMode: TextEdit.Wrap
                readOnly: true
                selectByMouse: true
                textFormat: TextEdit.PlainText
                text: view.answer || qsTr("Je suis là.")
                color: Theme.textColor
                selectionColor: Theme.accentColor
                selectedTextColor: Theme.inkColor
                font.pixelSize: view.answer.length > 160 ? 14 : 19
            }
        }
    }

    Repeater {
        model: view.facts.slice(0, 14)

        delegate: NOrb {
            id: memory

            required property string modelData
            required property int index

            readonly property real angle: index / Math.min(14, Math.max(1, view.facts.length)) * 2 * Math.PI + view.t * 0.03
            property real px: -1
            property real py: -1

            cx: px >= 0 ? px : view.cx + Math.cos(angle) * Math.max(120, view.stageItem.width / 2 - 100)
            cy: py >= 0 ? py : view.cy + Math.sin(angle) * Math.max(100, view.stageItem.height / 2 - 30)
            radius: 10
            hue: (modelData.length % 7) * 0.08 - 0.25
            strength: 0.85

            Text {
                anchors { top: parent.bottom; topMargin: 2; horizontalCenter: parent.horizontalCenter }
                width: Math.min(implicitWidth, 150)
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: memory.modelData
                color: Theme.textColor
                font.pixelSize: 11
            }
            MouseArea {
                property point from

                anchors.fill: parent
                anchors.margins: -8
                cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                onPressed: mouse => {
                    from = mapToItem(view.stageItem, mouse.x, mouse.y)
                    memory.px = memory.cx
                    memory.py = memory.cy
                }
                onPositionChanged: mouse => {
                    const at = mapToItem(view.stageItem, mouse.x, mouse.y)
                    memory.px += at.x - from.x
                    memory.py += at.y - from.y
                    from = at
                }
                onReleased: {
                    if (memory.px < 40 || memory.px > view.stageItem.width - 40
                            || memory.py < 20 || memory.py > view.stageItem.height - 20)
                        view.doomed = { index: memory.index, text: memory.modelData }
                    memory.px = memory.py = -1
                }
            }
        }
    }

    Row {
        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom }
        visible: view.doomed !== null
        spacing: 6
        z: 3

        NPill {
            selected: true
            text: qsTr("Oublier « %1 »").arg((view.doomed?.text ?? "").slice(0, 30))
            onClicked: {
                view.assistant.removeFact(view.doomed.index)
                view.doomed = null
            }
        }
        NPill {
            text: qsTr("garder")
            onClicked: view.doomed = null
        }
    }
}
