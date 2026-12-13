pragma ComponentBehavior: Bound

import QtQuick
import NashiKit

// Plus de grille : le temps est un fleuve, on est au présent. On glisse pour
// voyager, on tire un moment pour le déplacer.
NScene {
    id: view

    required property var store

    signal edited(var event)
    signal saved(string date)

    readonly property real hourPixels: Math.max(14, stageItem.width * 0.55 / 24)
    // Heures d'écart entre le milieu de l'écran et maintenant
    property real offset: 0
    property double now: Date.now()
    readonly property double middle: now + offset * 3600000

    // Les jours en vue ; « revision » réévalue après une écriture
    readonly property string firstDay: key(new Date(middle - stageItem.width / hourPixels * 1800000 - 86400000))
    readonly property int dayCount: Math.ceil(stageItem.width / hourPixels / 24) + 3
    readonly property var moments: collect(firstDay, dayCount, store.revision)

    help: qsTr("Glisse le fleuve pour voyager dans le temps, tire un moment pour le déplacer, touche-le pour le changer.")
    placeholder: qsTr("Dis-le : « dentiste demain 10 h »")

    Timer {
        interval: 30000
        repeat: true
        running: view.visible
        onTriggered: view.now = Date.now()
    }
    onVisibleChanged: if (visible) now = Date.now()

    function key(d) { return Qt.formatDate(d, "yyyy-MM-dd") }

    // Une heure prise au milieu du jour quand le moment n'en a pas
    function stamp(event) {
        const d = event.date.split("-")
        const h = (event.time || "12:00").split(":")
        return new Date(+d[0], d[1] - 1, +d[2], +h[0], +h[1]).getTime()
    }

    function collect(first, count, revision) {
        const p = first.split("-")
        let list = []
        for (let i = 0; i < count; ++i)
            list = list.concat(store.eventsOn(key(new Date(+p[0], p[1] - 1, +p[2] + i, 12))))
        return list.sort((a, b) => stamp(a) - stamp(b))
    }

    function xOf(time) { return cx + (time - middle) / 3600000 * hourPixels }
    function riverY(x) {
        const hours = (middle - now) / 3600000 + (x - cx) / hourPixels
        return cy + Math.sin(hours / 7) * reach * 0.32
    }

    function when(time, timed) {
        const day = new Date(time).toLocaleDateString(Qt.locale(), "dddd d MMMM")
        return timed ? day + ", " + new Date(time).toLocaleTimeString(Qt.locale(), Locale.ShortFormat) : day
    }

    function plain(text) {
        return text.toLocaleLowerCase().normalize("NFD").replace(/[̀-ͯ]/g, "")
    }

    // « dentiste demain 10 h », « cinéma lundi à 20h30 », « train 24/12 »
    onAsked: phrase => {
        const today = new Date()
        let title = " " + phrase + " "
        let date = new Date(today.getFullYear(), today.getMonth(), today.getDate(), 12)
        let time = ""

        const clock = title.match(/\s(?:à\s+|a\s+|at\s+)?([01]?\d|2[0-3])\s*(?:h|:)\s*([0-5]\d)?(?=\s)/i)
        if (clock) {
            time = clock[1].padStart(2, "0") + ":" + (clock[2] || "00")
            title = title.replace(clock[0], " ")
        }

        const numeric = title.match(/\s(?:le\s+)?(\d{1,2})\/(\d{1,2})(?=\s)/)
        if (numeric && +numeric[2] >= 1 && +numeric[2] <= 12 && +numeric[1] >= 1 && +numeric[1] <= 31) {
            date = new Date(today.getFullYear(), numeric[2] - 1, +numeric[1], 12)
            if (date.getTime() < today.getTime() - 86400000)
                date.setFullYear(date.getFullYear() + 1)
            title = title.replace(numeric[0], " ")
        } else {
            const days = ["dimanche", "lundi", "mardi", "mercredi", "jeudi", "vendredi", "samedi"]
            const english = ["sunday", "monday", "tuesday", "wednesday", "thursday", "friday", "saturday"]
            for (const word of title.trim().split(/\s+/)) {
                const w = plain(word)
                let ahead = -1
                if (w === "aujourd'hui" || w === "aujourd’hui" || w === "today")
                    ahead = 0
                else if (w === "demain" || w === "tomorrow")
                    ahead = 1
                else if (days.indexOf(w) >= 0 || english.indexOf(w) >= 0)
                    ahead = (Math.max(days.indexOf(w), english.indexOf(w)) - today.getDay() + 7) % 7 || 7
                if (ahead >= 0) {
                    date.setDate(date.getDate() + ahead)
                    title = title.replace(" " + word + " ", " ")
                    break
                }
            }
        }

        title = title.trim().replace(/\s+/g, " ")
        if (title === "") {
            say(qsTr("Quel moment veux-tu noter ?"))
            return
        }
        const event = { id: "", title: title, date: key(date), time: time, color: "#b7a8ff", note: "" }
        if (!store.save(event)) {
            say(store.error)
            return
        }
        offset = (stamp(event) - now) / 3600000
        say(qsTr("Noté : %1, %2.").arg(title).arg(when(stamp(event), time !== "")))
        saved(event.date)
    }

    function move(event, time) {
        const d = new Date(Math.round(time / 900000) * 900000)
        const next = Object.assign({}, event)
        next.date = key(d)
        if (event.time)
            next.time = Qt.formatTime(d, "HH:mm")
        if (next.date === event.date && next.time === event.time)
            return
        if (store.save(next)) {
            say(qsTr("« %1 » : %2.").arg(next.title).arg(when(stamp(next), !!next.time)))
            saved(next.date)
        }
    }

    // Le fleuve, ses midis et ses minuits
    Canvas {
        id: river

        anchors.fill: parent
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            ctx.strokeStyle = Theme.hue(0.55, 0)
            ctx.lineWidth = 2
            ctx.beginPath()
            for (let x = 0; x <= width + 12; x += 12)
                x === 0 ? ctx.moveTo(x, view.riverY(x)) : ctx.lineTo(x, view.riverY(x))
            ctx.stroke()

            const start = new Date(view.middle - view.cx / view.hourPixels * 3600000)
            start.setHours(start.getHours() - start.getHours() % 6, 0, 0, 0)
            ctx.textAlign = "center"
            ctx.font = "11px sans-serif"
            for (let time = start.getTime(); view.xOf(time) < width; time += 6 * 3600000) {
                const x = view.xOf(time)
                const d = new Date(time)
                const midnight = d.getHours() < 3
                ctx.fillStyle = Theme.hue(midnight ? 0.95 : 0.45, 0)
                ctx.beginPath()
                ctx.arc(x, view.riverY(x), midnight ? 5 : 2, 0, 2 * Math.PI)
                ctx.fill()
                if (midnight) {
                    ctx.fillStyle = Theme.mutedTextColor
                    ctx.fillText(d.toLocaleDateString(Qt.locale(), "ddd d MMM"), x, height - 8)
                    ctx.strokeStyle = Theme.hue(0.12, 0)
                    ctx.lineWidth = 1
                    ctx.beginPath()
                    ctx.moveTo(x, view.riverY(x))
                    ctx.lineTo(x, height - 22)
                    ctx.stroke()
                }
            }
        }
    }
    onMiddleChanged: river.requestPaint()
    onHourPixelsChanged: river.requestPaint()
    onReachChanged: river.requestPaint()

    MouseArea {
        anchors.fill: parent

        property real last

        cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
        onPressed: mouse => last = mouse.x
        onPositionChanged: mouse => {
            view.offset -= (mouse.x - last) / view.hourPixels
            last = mouse.x
        }
        onWheel: wheel => view.offset -= (wheel.angleDelta.y + wheel.angleDelta.x) / 40
    }

    // Maintenant
    Item {
        x: view.xOf(view.now)
        y: view.riverY(x)

        NOrb {
            radius: 12 + Math.sin(view.t * 3) * 2
            strength: 0.1
        }
        Text {
            anchors.horizontalCenter: parent.left
            y: 18
            text: qsTr("maintenant")
            color: Theme.accentTextColor
            font.pixelSize: 12
        }
    }

    Repeater {
        model: view.moments

        delegate: Item {
            id: moment

            required property var modelData
            required property int index

            readonly property double time: view.stamp(modelData)
            property real dragged: 0
            readonly property real px: view.xOf(time) + dragged
            readonly property real anchor: view.riverY(px)
            // Au-dessus puis au-dessous, de plus en plus loin quand ils se serrent
            readonly property int side: index % 2 === 0 ? -1 : 1
            readonly property real lift: 46 + (index % 4 > 1 ? 56 : 0)

            z: grip.pressed ? 2 : 1
            visible: px > -90 && px < view.stageItem.width + 90

            Rectangle {
                x: moment.px
                y: moment.side < 0 ? moment.anchor - moment.lift : moment.anchor
                width: 1
                height: moment.lift
                color: Theme.hue(0.35, 0)
            }

            NOrb {
                id: orb

                cx: moment.px
                cy: moment.anchor + moment.side * moment.lift
                radius: 22
                hue: (moment.index % 5) * 0.05 - 0.1
                strength: moment.time < view.now ? 0.08 : 0.35
                selected: grip.pressed

                activeFocusOnTab: true
                Accessible.role: Accessible.Button
                Accessible.name: label.text + ", " + view.when(moment.time, !!moment.modelData.time)
                Keys.onReturnPressed: view.edited(moment.modelData)

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 5
                    width: 6
                    height: 6
                    radius: 3
                    color: moment.modelData.color || Theme.accentColor
                }

                Text {
                    anchors.centerIn: parent
                    text: moment.modelData.time
                        ? new Date(moment.time).toLocaleTimeString(Qt.locale(), Locale.ShortFormat) : "·"
                    color: Theme.textColor
                    font.pixelSize: 11
                }

                Text {
                    id: label

                    anchors.horizontalCenter: parent.horizontalCenter
                    y: moment.side < 0 ? -height - 3 : parent.height + 3
                    width: Math.min(implicitWidth, 150)
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: moment.modelData.title
                    color: Theme.textColor
                    font.pixelSize: 13
                }

                MouseArea {
                    id: grip

                    property real from
                    property bool moved: false

                    anchors.fill: parent
                    cursorShape: pressed ? Qt.ClosedHandCursor : Qt.PointingHandCursor
                    onPressed: mouse => {
                        from = mapToItem(view.stageItem, mouse.x, mouse.y).x
                        moved = false
                    }
                    onPositionChanged: mouse => {
                        const x = mapToItem(view.stageItem, mouse.x, mouse.y).x
                        if (!moved && Math.abs(x - from) < 6)
                            return
                        moved = true
                        moment.dragged = x - from
                    }
                    onReleased: {
                        if (!moved) {
                            view.edited(moment.modelData)
                            return
                        }
                        const time = moment.time + moment.dragged / view.hourPixels * 3600000
                        moment.dragged = 0
                        view.move(moment.modelData, time)
                    }
                }
            }
        }
    }

    NPill {
        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 26 }
        visible: Math.abs(view.offset) > 8
        text: qsTr("revenir à maintenant")
        onClicked: view.offset = 0
    }
}
