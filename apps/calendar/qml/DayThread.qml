pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit

// Le jour choisi, en fil : les heures descendent, chaque événement se tient à
// la sienne, et un trait de lumière dit où l'on en est aujourd'hui.
// Des événements trop proches écartent le fil au lieu de se recouvrir : la
// suite descend d'autant, heures comprises, et l'ordre reste juste.
Flickable {
    id: view

    // [{ time, title, note, color }] dans l'ordre de l'heure
    property var events: []
    // L'heure qu'il est, en heures (14.5), ou -1 si ce jour n'est pas aujourd'hui
    property real now: -1

    signal activated(var event)

    readonly property var allDay: events.filter(event => !event.time)
    readonly property var timed: events.filter(event => event.time)
    readonly property real firstHour: Math.min(7, timed.length ? Math.floor(hourOf(timed[0])) : 7,
        now >= 0 ? Math.floor(now) : 7)
    readonly property real lastHour: Math.max(23, timed.length ? Math.ceil(hourOf(timed[timed.length - 1])) : 23,
        now >= 0 ? Math.ceil(now) : 23)
    // La place d'un événement sur le fil
    readonly property real step: Theme.scaled(40)
    readonly property real room: height - whole.height - 2 * margin
    readonly property real margin: Theme.scaled(12)
    // Ce que les événements trop proches ajoutent, à une échelle donnée
    readonly property var plan: {
        const smallest = Theme.scaled(20)
        const hours = lastHour - firstHour
        // Écarter prend de la place : on resserre les heures pour tenir, sans
        // descendre sous le lisible. Au-delà, le fil défile
        let scale = Math.max(smallest, room / hours)
        let laid = lay(scale)
        for (let i = 0; i < 6 && laid.total > room && scale > smallest; ++i) {
            scale = Math.max(smallest, scale - (laid.total - room) / hours)
            laid = lay(scale)
        }
        return laid
    }

    function hourOf(event) {
        const parts = event.time.split(":")
        return Number(parts[0]) + Number(parts[1]) / 60
    }

    function lay(scale) {
        const tops = []
        let shift = 0
        let last = -step
        for (const event of timed) {
            const wanted = (hourOf(event) - firstHour) * scale + shift
            const top = Math.max(wanted, last + step)
            shift += top - wanted
            last = top
            tops.push(top)
        }
        const end = Math.max((lastHour - firstHour) * scale + shift, last + step / 2)
        return { scale: scale, tops: tops, total: end }
    }

    // La hauteur d'une heure sur le fil, après les événements déjà passés
    function at(hour, plan, included) {
        let shift = 0
        for (let i = 0; i < timed.length; ++i) {
            const when = hourOf(timed[i])
            if (when > hour || (when === hour && !included))
                break
            shift = plan.tops[i] - (when - firstHour) * plan.scale
        }
        return (hour - firstHour) * plan.scale + shift
    }

    // Fil plus long que la vue : le premier événement, ou l'heure qu'il est
    function showStart() {
        const wanted = now >= 0 ? at(now, plan, true) : timed.length ? plan.tops[0] : 0
        contentY = Math.max(0, Math.min(contentHeight - height, whole.height + wanted - height / 3))
    }

    clip: true
    boundsBehavior: Flickable.StopAtBounds
    contentHeight: whole.height + plan.total + 2 * margin
    ScrollBar.vertical: NScrollBar {}

    component Said: Item {
        id: said

        required property var event
        property bool past: false

        height: view.step
        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: (event.time ? event.time + ", " : "") + event.title
        Accessible.onPressAction: view.activated(event)
        Keys.onSpacePressed: view.activated(event)
        Keys.onReturnPressed: view.activated(event)
        Keys.onEnterPressed: view.activated(event)

        HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: view.activated(said.event) }

        Rectangle {
            anchors { fill: parent; leftMargin: 10; rightMargin: 4; topMargin: 1; bottomMargin: 1 }
            radius: Theme.radiusSmall
            color: hover.hovered || said.activeFocus ? Theme.veilColor : "transparent"
        }
        Rectangle {
            id: dot

            y: title.y + (title.height - height) / 2
            width: 7
            height: 7
            radius: 3.5
            color: said.event.color
        }
        Text {
            id: title

            anchors { left: dot.right; right: parent.right; leftMargin: 12; rightMargin: 8 }
            y: 2
            textFormat: Text.PlainText
            elide: Text.ElideRight
            text: said.event.title
            color: said.past && !hover.hovered ? Theme.mutedTextColor : Theme.textColor
            font.pixelSize: Theme.scaled(14)
        }
        Text {
            anchors { left: title.left; right: title.right; top: title.bottom }
            textFormat: Text.PlainText
            elide: Text.ElideRight
            text: [said.event.time || qsTr("toute la journée"), (said.event.note || "").split("\n")[0]]
                .filter(part => part !== "").join(" · ")
            color: Theme.subtleTextColor
            font.pixelSize: Theme.fontSmall
        }
    }

    // Toute la journée : hors des heures, au-dessus du fil
    Column {
        id: whole

        width: view.width
        bottomPadding: view.allDay.length ? 6 : 0

        Repeater {
            model: view.allDay
            delegate: Said {
                required property var modelData

                event: modelData
                width: whole.width
            }
        }
    }

    Item {
        id: thread

        x: Theme.scaled(44)
        y: whole.height + view.margin
        width: view.width - x
        height: view.plan.total

        Rectangle {
            width: 1
            height: parent.height
            color: Theme.lineColor
        }

        // Une heure sur deux
        Repeater {
            model: Math.floor(view.lastHour / 2) - Math.ceil(view.firstHour / 2) + 1

            delegate: Text {
                required property int index
                readonly property int hour: (Math.ceil(view.firstHour / 2) + index) * 2

                x: -implicitWidth - 10
                y: view.at(hour, view.plan, false) - height / 2
                text: qsTr("%1 h").arg(hour)
                color: Theme.subtleTextColor
                font.pixelSize: Theme.scaled(11)
            }
        }

        Repeater {
            model: view.timed

            delegate: Said {
                required property var modelData
                required property int index

                event: modelData
                past: view.now >= 0 && view.hourOf(modelData) < view.now
                x: -3
                // Le point sur l'heure, pas le haut de la rangée
                y: (view.plan.tops[index] ?? 0) - 2 - Theme.scaled(9)
                width: thread.width + 3
            }
        }

        // Maintenant
        Item {
            visible: view.now >= 0
            y: view.at(view.now, view.plan, true)
            width: parent.width

            Rectangle {
                // Un événement tout proche : le trait ne barre pas son titre
                visible: !view.plan.tops.some(top => Math.abs(top - parent.y) < Theme.scaled(14))
                width: parent.width
                height: 1
                color: Theme.withAlpha(Theme.accentColor, 0.55)
            }
            Rectangle {
                x: -8
                y: -8
                width: 17
                height: 17
                radius: 8.5
                color: Theme.withAlpha(Theme.accentColor, 0.22)
            }
            Rectangle {
                x: -4
                y: -4
                width: 9
                height: 9
                radius: 4.5
                color: Theme.accentColor
            }
        }
    }
}
