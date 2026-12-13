pragma ComponentBehavior: Bound

import QtQuick
import NashiKit

// L'ordinateur est vivant : chaque programme est une cellule. Sa taille, c'est
// la mémoire ; son battement, le processeur.
NScene {
    id: view

    required property var processes

    property string chosen: ""
    property var doomed: null
    property string find: ""

    // Arrêter ou endormir ceux-là figerait la session : on les regarde seulement
    readonly property var vital: /^(kwin|nashi-desktop|nashi-session|systemd|\(sd-pam\)|dbus|Xwayland|pipewire|wireplumber|sddm|greetd|polkit|nashi-monitor)/

    help: qsTr("Chaque programme est une cellule : sa taille, c’est la mémoire ; son battement, le processeur. Touche-en une, ou lance-la dehors pour l’arrêter.")
    placeholder: qsTr("Cherche un programme, ou « qui consomme ? »")
    chips: [qsTr("qui consomme ?")]

    ListModel { id: cells }

    function sync() {
        if (!visible)
            return
        const list = processes.cells(14)
        const names = list.map(c => c.name)
        for (let i = cells.count - 1; i >= 0; --i)
            if (names.indexOf(cells.get(i).name) < 0)
                cells.remove(i)
        for (const cell of list) {
            let at = 0
            while (at < cells.count && cells.get(at).name !== cell.name)
                ++at
            if (at === cells.count)
                cells.append(cell)
            else
                cells.set(at, cell)
        }
        arrange()
    }

    // La place de chaque cellule : elle la garde, et les voisines se poussent
    property var places: ({})

    function radiusOf(memory) {
        return Math.min(58, 14 + Math.sqrt(memory / 1048576) * 1.1)
    }

    function arrange() {
        const w = stageItem.width, h = stageItem.height
        if (w <= 0 || h <= 0)
            return
        const list = []
        for (let i = 0; i < cells.count; ++i) {
            const cell = cells.get(i)
            const old = places[cell.name]
            const r = radiusOf(cell.memory)
            list.push({ name: cell.name, r: r,
                        x: old ? old.x : cx + Math.cos(i * 2.4) * reach * 0.8 * Math.sqrt(i),
                        y: old ? old.y : cy + Math.sin(i * 2.4) * reach * 0.45 * Math.sqrt(i) })
        }
        for (let pass = 0; pass < 60; ++pass) {
            for (let i = 0; i < list.length; ++i) {
                const a = list[i]
                for (let j = i + 1; j < list.length; ++j) {
                    const b = list[j]
                    const dx = b.x - a.x, dy = b.y - a.y
                    const d = Math.max(1, Math.hypot(dx, dy))
                    const push = (a.r + b.r + 20 - d) / 2
                    if (push <= 0)
                        continue
                    a.x -= dx / d * push
                    a.y -= dy / d * push
                    b.x += dx / d * push
                    b.y += dy / d * push
                }
                a.x = Math.max(a.r, Math.min(w - a.r, a.x))
                a.y = Math.max(a.r, Math.min(h - a.r - 16, a.y))
            }
        }
        const next = {}
        for (const cell of list)
            next[cell.name] = cell
        places = next
    }
    Connections {
        target: view.stageItem
        function onWidthChanged() { view.arrange() }
        function onHeightChanged() { view.arrange() }
    }

    Connections {
        target: view.processes
        function onTotalsChanged() { view.sync() }
    }
    onVisibleChanged: sync()
    Component.onCompleted: sync()

    function size(bytes) {
        return bytes > 1073741824 ? qsTr("%1 Go").arg((bytes / 1073741824).toFixed(1))
            : qsTr("%1 Mo").arg(Math.round(bytes / 1048576))
    }

    function act(key, name, action) {
        if (!processes.send(key, action))
            say(qsTr("Impossible d’agir sur « %1 » (autre compte ou déjà terminé).").arg(name))
        else
            say(action === "stop" ? qsTr("%1 dort.").arg(name)
                : action === "cont" ? qsTr("%1 se réveille.").arg(name) : qsTr("J’ai demandé à %1 de s’arrêter.").arg(name))
        processes.refresh()
    }

    onTypedChanged: find = typed.trim().toLocaleLowerCase()
    onAsked: phrase => {
        const list = processes.cells(40)
        if (/consomme|rame|using|slow/i.test(phrase)) {
            const top = list.slice().sort((a, b) => b.cpu - a.cpu)[0]
            if (top) {
                chosen = top.name
                say(qsTr("C’est %1 qui travaille le plus : %2 % du processeur, %3.")
                    .arg(top.name).arg(top.cpu.toFixed(1)).arg(size(top.memory)))
            }
            return
        }
        const match = list.find(c => c.name.toLocaleLowerCase().includes(phrase.toLocaleLowerCase()))
        if (match)
            chosen = match.name
        else
            say(qsTr("Je ne vois pas ce programme."))
    }

    Repeater {
        model: cells

        delegate: NOrb {
            id: cell

            required property string key
            required property string name
            required property real cpu
            required property real memory
            required property int count
            required property bool own
            required property bool stopped
            required property int index

            readonly property bool locked: !own || view.vital.test(name)
            readonly property bool matches: view.find !== "" && name.toLocaleLowerCase().includes(view.find)
            property real px: -1
            property real py: -1

            cx: px >= 0 ? px : view.places[name]?.x ?? view.cx
            cy: py >= 0 ? py : view.places[name]?.y ?? view.cy
            radius: view.radiusOf(memory)
            hue: Math.min(0.35, cpu / 40) - 0.05
            strength: stopped ? 0.04 : 0.14 + Math.min(0.4, cpu / 30)
            selected: view.chosen === name || matches
            opacity: stopped ? 0.55 : 1
            scale: stopped ? 1 : 1 + Math.sin(view.t * (2 + cpu / 2) + index) * Math.min(0.09, 0.01 + cpu / 250)
            z: grip.pressed ? 2 : 1

            Behavior on radius { NumberAnimation { duration: Theme.motionSlow } }
            Behavior on x { enabled: cell.px < 0; NumberAnimation { duration: Theme.motionSlow } }
            Behavior on y { enabled: cell.py < 0; NumberAnimation { duration: Theme.motionSlow } }

            activeFocusOnTab: true
            Accessible.role: Accessible.Button
            Accessible.name: name
            Keys.onReturnPressed: view.chosen = name

            Rectangle {
                anchors.centerIn: parent
                width: parent.width * 0.25
                height: width
                radius: width / 2
                color: cell.tone
                opacity: cell.stopped ? 0.3 : 0.85
            }
            Text {
                anchors { top: parent.bottom; topMargin: 1; horizontalCenter: parent.horizontalCenter }
                width: Math.min(implicitWidth, 130)
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: cell.name
                color: Theme.textColor
                font.pixelSize: 11
            }

            MouseArea {
                id: grip

                property point from
                property bool moved: false

                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onPressed: mouse => {
                    from = mapToItem(view.stageItem, mouse.x, mouse.y)
                    moved = false
                }
                onPositionChanged: mouse => {
                    const at = mapToItem(view.stageItem, mouse.x, mouse.y)
                    if (cell.locked || (!moved && Math.hypot(at.x - from.x, at.y - from.y) < 8))
                        return
                    if (!moved) {
                        cell.px = cell.cx
                        cell.py = cell.cy
                        moved = true
                    }
                    cell.px += at.x - from.x
                    cell.py += at.y - from.y
                    from = at
                }
                onReleased: {
                    if (!moved) {
                        view.chosen = view.chosen === cell.name ? "" : cell.name
                        view.doomed = null
                        return
                    }
                    // Loin du centre : on propose de l'arrêter
                    if (Math.hypot((cell.px - view.cx) / 1.6, cell.py - view.cy) > view.reach * 1.05)
                        view.doomed = { key: cell.key, name: cell.name }
                    cell.px = cell.py = -1
                }
            }
        }
    }

    // La cellule touchée : ce qu'elle prend, et ce qu'on peut lui faire
    Rectangle {
        id: card

        readonly property var info: {
            view.t
            for (let i = 0; i < cells.count; ++i)
                if (cells.get(i).name === view.chosen)
                    return cells.get(i)
            return null
        }

        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom }
        visible: info !== null && view.doomed === null
        width: facts.width + 24
        height: facts.height + 18
        radius: 20
        color: Theme.withAlpha(Theme.basePanelColor, 0.92)
        border.color: Theme.outlineColor
        z: 5

        Column {
            id: facts

            anchors.centerIn: parent
            spacing: 6

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                textFormat: Text.PlainText
                text: card.info ? qsTr("%1 · %2 % · %3 · %n processus", "", card.info.count)
                    .arg(card.info.name).arg(card.info.cpu.toFixed(1)).arg(view.size(card.info.memory)) : ""
                color: Theme.textColor
                font.pixelSize: 13
            }
            Row {
                id: actions

                readonly property bool locked: !card.info || !card.info.own || view.vital.test(card.info.name)

                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 6

                NPill {
                    visible: !actions.locked
                    text: card.info && card.info.stopped ? qsTr("réveiller") : qsTr("endormir")
                    onClicked: view.act(card.info.key, card.info.name, card.info.stopped ? "cont" : "stop")
                }
                NPill {
                    visible: !actions.locked
                    text: qsTr("arrêter")
                    onClicked: view.doomed = { key: card.info.key, name: card.info.name }
                }
                Text {
                    visible: actions.locked
                    text: qsTr("La session en a besoin : je ne la touche pas.")
                    color: Theme.mutedTextColor
                    font.pixelSize: 12
                }
            }
        }
    }

    Column {
        anchors { right: parent.right; bottom: parent.bottom; bottomMargin: 8 }
        visible: view.doomed !== null
        spacing: 6
        z: 6

        NHold {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("maintiens pour arrêter")
            onHeld: {
                view.act(view.doomed.key, view.doomed.name, "term")
                view.doomed = null
            }
        }
        NPill {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("laisser")
            onClicked: view.doomed = null
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            textFormat: Text.PlainText
            text: view.doomed?.name ?? ""
            color: Theme.textColor
            font.pixelSize: 12
        }
    }
}
