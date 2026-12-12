pragma ComponentBehavior: Bound

import QtQuick
import NashiKit

// Plus de touches : les nombres sont des galets. On en pose un sur un autre,
// puis on choisit comment les unir. Ce sont les résultats de l'historique.
NScene {
    id: view

    required property var calculator

    // Galet posé sur un autre : { a: celui qu'on tient, b: celui d'en dessous }
    property var choice: null

    readonly property var stones: calculator.history.slice(0, 7)


    help: stones.length
        ? qsTr("Pose un galet sur un autre pour les unir. Touche-le pour le reprendre, jette-le dans le trou noir pour l’oublier.")
        : qsTr("Écris un nombre ou un calcul : il devient un galet.")
    placeholder: qsTr("Un nombre ou un calcul : « 15 % de 80 »")
    chips: stones.length ? [] : ["128", "42 × 3", qsTr("15 % de 80")]

    onStonesChanged: choice = null
    onAsked: phrase => {
        if (!calculator.compute(phrase))
            say(qsTr("Ce calcul ne tient pas debout."))
    }

    function unite(operator) {
        const a = stones[choice.a].result
        const b = stones[choice.b].result
        choice = null
        if (!calculator.compute("(" + b + ")" + operator + "(" + a + ")"))
            say(qsTr("Diviser par zéro ? Même dans quarante ans, non."))
    }

    NHole {
        id: hole

        cx: view.stageItem.width - 44
        cy: view.stageItem.height - 44
        visible: view.stones.length > 0
    }

    Repeater {
        model: view.stones

        delegate: NOrb {
            id: stone

            required property var modelData
            required property int index

            // En spirale autour du centre, le plus récent au milieu
            readonly property real angle: index * 2.4 - Math.PI / 2
            readonly property real spread: view.reach * 0.55 * Math.sqrt(index)
            property real dx: 0
            property real dy: 0
            property bool moved: false

            cx: Math.max(radius, Math.min(view.stageItem.width - radius,
                    view.cx + Math.cos(angle) * spread * 1.35)) + dx
            cy: Math.max(radius, Math.min(view.stageItem.height - radius - 16,
                    view.cy + Math.sin(angle) * spread * 0.8)) + dy
                + (grip.pressed ? 0 : Math.sin(view.t + index * 2) * 3)
            radius: Math.min(56, 28 + String(modelData.result).length * 3)
            hue: (index * 0.07) - 0.1
            selected: grip.pressed || (view.choice !== null && (view.choice.a === index || view.choice.b === index))
            z: grip.pressed ? 2 : 1

            activeFocusOnTab: true
            Accessible.role: Accessible.Button
            Accessible.name: value.text
            Keys.onReturnPressed: view.calculator.recall(index)
            Keys.onDeletePressed: view.calculator.forget(index)

            Text {
                id: value

                anchors.centerIn: parent
                width: parent.width - 8
                horizontalAlignment: Text.AlignHCenter
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 9
                elide: Text.ElideRight
                text: view.calculator.pretty(stone.modelData.result)
                color: Theme.textColor
                font.pixelSize: 20
            }

            Text {
                anchors { top: parent.bottom; topMargin: 3; horizontalCenter: parent.horizontalCenter }
                width: Math.min(implicitWidth, 150)
                elide: Text.ElideLeft
                text: view.calculator.pretty(stone.modelData.expression)
                visible: stone.modelData.expression !== stone.modelData.result
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontCaption
            }

            MouseArea {
                id: grip

                property point from

                anchors.fill: parent
                cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor

                onPressed: mouse => {
                    from = mapToItem(view.stageItem, mouse.x, mouse.y)
                    stone.moved = false
                    view.choice = null
                }
                onPositionChanged: mouse => {
                    const at = mapToItem(view.stageItem, mouse.x, mouse.y)
                    if (!stone.moved && Math.hypot(at.x - from.x, at.y - from.y) < 6)
                        return
                    stone.moved = true
                    stone.dx += at.x - from.x
                    stone.dy += at.y - from.y
                    from = at
                }
                onReleased: {
                    if (!stone.moved) {
                        view.calculator.recall(stone.index)
                        view.say(qsTr("Repris : %1").arg(value.text))
                        return
                    }
                    if (hole.swallows(stone.cx, stone.cy, stone.radius * 0.5)) {
                        view.calculator.forget(stone.index)
                        return
                    }
                    const under = view.stoneUnder(stone)
                    if (under >= 0)
                        view.choice = { a: stone.index, b: under,
                                        x: stone.cx, y: stone.cy - stone.radius - 28 }
                }
            }
        }
        onItemAdded: (index, item) => view.live[index] = item
    }

    property var live: []

    function stoneUnder(held) {
        for (let i = 0; i < stones.length; ++i) {
            const other = live[i]
            if (other && other !== held
                    && Math.hypot(other.cx - held.cx, other.cy - held.cy) < other.radius + held.radius * 0.4)
                return i
        }
        return -1
    }

    Row {
        x: view.choice ? Math.max(0, Math.min(view.stageItem.width - width, view.choice.x - width / 2)) : 0
        y: view.choice ? Math.max(0, view.choice.y - height / 2) : 0
        z: 3
        visible: view.choice !== null
        spacing: 6

        Repeater {
            model: [{ label: "+", op: "+" }, { label: "−", op: "-" }, { label: "×", op: "*" }, { label: "÷", op: "/" }]

            delegate: NPill {
                required property var modelData

                selected: true
                text: modelData.label
                font.pixelSize: 16
                onClicked: view.unite(modelData.op)
            }
        }
    }

    NHold {
        anchors { left: parent.left; bottom: parent.bottom; bottomMargin: 34 }
        visible: view.stones.length > 0
        width: 70
        height: 70
        text: qsTr("tout oublier")
        onHeld: view.calculator.clearHistory()
    }
}
