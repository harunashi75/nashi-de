pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiCalendar

NWindow {
    id: window

    required property var store
    required property var importer
    property url initialFile

    // Dates dans la langue du système ; leurs motifs sont traduits
    readonly property var uiLocale: Qt.locale()
    property date today: noon(new Date())
    // Jour sélectionné : il détermine aussi le mois ou la semaine affichés
    property date chosen: today
    property string view: "month"
    // La grille du calendrier plutôt que le fleuve du temps

    readonly property date monthStart: new Date(chosen.getFullYear(), chosen.getMonth(), 1, 12)
    readonly property date gridStart: sunday(view === "week" ? chosen : monthStart)
    readonly property int cellCount: view === "week" ? 7
        : Math.ceil((monthStart.getDay()
            + new Date(chosen.getFullYear(), chosen.getMonth() + 1, 0).getDate()) / 7) * 7
    readonly property var chosenEvents: eventsOn(chosen, store.revision)
    // L'agenda : les jours où il y a quelque chose. Le mois en cours commence
    // aujourd'hui, et déborde de deux semaines sur le suivant
    readonly property bool thisMonth: key(chosen).slice(0, 7) === key(today).slice(0, 7)
    property bool pastShown: false
    readonly property int pastCount: store.revision >= 0 && thisMonth
        ? store.datesInMonth(key(today).slice(0, 7)).filter(k => k < key(today)).length : 0
    readonly property var agendaDays: datesAhead(store.revision)
    onMonthStartChanged: agenda.toTop()
    onViewChanged: agenda.toTop()
    onChosenChanged: Qt.callLater(daily.showStart)
    readonly property bool shortcutsEnabled: !eventDialog.visible && !importDialog.visible
        && !fileDialog.visible

    function noon(d) { return new Date(d.getFullYear(), d.getMonth(), d.getDate(), 12) }
    function addDays(d, n) { return new Date(d.getFullYear(), d.getMonth(), d.getDate() + n, 12) }
    // Semaine du dimanche au samedi
    function sunday(d) { return addDays(d, -d.getDay()) }
    function key(d) { return Qt.formatDate(d, "yyyy-MM-dd") }
    function fromKey(k) {
        const p = k.split("-")
        return new Date(+p[0], p[1] - 1, +p[2], 12)
    }
    function format(d, pattern) { return d.toLocaleDateString(uiLocale, pattern) }
    // « revision » ne sert qu'à réévaluer les liaisons après une écriture
    function eventsOn(d, revision) { return store.eventsOn(key(d)) }

    // [{ day, age, free }] : « age » donne la taille, « free » les jours vides qui suivent
    function datesAhead(revision) {
        const now = key(today)
        let keys = store.datesInMonth(key(chosen).slice(0, 7))
        if (thisMonth) {
            const next = new Date(today.getFullYear(), today.getMonth() + 1, 1, 12)
            const limit = key(addDays(today, 14))
            keys = keys.concat(store.datesInMonth(key(next).slice(0, 7)).filter(k => k <= limit))
                .filter(k => k > now || (pastShown && k < now))
            keys.push(now)
            keys.sort()
        }
        return keys.map((k, i) => {
            const away = Math.round((fromKey(k) - today) / 86400000)
            const next = i + 1 < keys.length ? Math.round((fromKey(keys[i + 1]) - fromKey(k)) / 86400000) - 1 : 0
            return { day: k, age: !thisMonth ? 1 : away < 0 ? -1 : away === 0 ? 0 : away < 7 ? 1 : 2,
                free: away >= 0 || !thisMonth ? next : 0 }
        })
    }

    function dayWord(k) {
        const date = fromKey(k)
        if (k === key(today))
            return qsTr("aujourd’hui")
        if (k === key(addDays(today, 1)))
            return qsTr("demain")
        return format(date, date.getMonth() === chosen.getMonth() ? qsTr("dddd d") : qsTr("dddd d MMMM"))
    }

    // L'heure qu'il est, pour le trait de lumière du fil
    property real hourNow: 0
    function readClock() {
        const now = new Date()
        hourNow = now.getHours() + now.getMinutes() / 60
    }

    // Précédent / suivant : une semaine ou un mois
    function move(step) {
        if (view === "week") {
            chosen = addDays(chosen, step * 7)
            return
        }
        const first = new Date(chosen.getFullYear(), chosen.getMonth() + step, 1, 12)
        const length = new Date(first.getFullYear(), first.getMonth() + 1, 0).getDate()
        chosen = new Date(first.getFullYear(), first.getMonth(), Math.min(chosen.getDate(), length), 12)
    }

    function goToday() {
        today = noon(new Date())
        chosen = today
    }

    // Lire d'abord, annoncer, puis écrire si l'on valide
    function importFile(url) {
        importDialog.found = importer.read(url)
        importDialog.open()
    }

    function newEvent() { eventDialog.openFor(null, key(chosen)) }
    function editEvent(event) { eventDialog.openFor(event, event.date) }

    title: qsTr("Calendrier")
    headerTitle: false
    iconSource: "qrc:/nashi/icons/org.nashi.Calendar.svg"
    glyphSource: "qrc:/qt/qml/NashiKit/icons/app-calendar.svg"
    width: 1000
    height: 700
    minimumWidth: 485
    minimumHeight: 480
    visible: true

    Component.onCompleted: {
        readClock()
        if (initialFile.toString() !== "")
            importFile(initialFile)
    }

    onActiveChanged: {
        if (active) {
            readClock()
            today = noon(new Date())
            store.reload()
        }
    }

    // Passage de minuit, fenêtre ouverte
    Timer {
        interval: 60000
        running: true
        repeat: true
        onTriggered: {
            window.readClock()
            if (window.key(new Date()) !== window.key(window.today))
                window.today = window.noon(new Date())
        }
    }

    Shortcut { sequences: [StandardKey.New]; enabled: window.shortcutsEnabled; onActivated: window.newEvent() }
    Shortcut { sequence: "Ctrl+T"; enabled: window.shortcutsEnabled; onActivated: window.goToday() }
    Shortcut { sequence: "PgUp"; enabled: window.shortcutsEnabled; onActivated: window.move(-1) }
    Shortcut { sequence: "PgDown"; enabled: window.shortcutsEnabled; onActivated: window.move(1) }

    headerItems: [
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu de Nashi Calendar")
            onClicked: appMenu.visible ? appMenu.close() : appMenu.popup(menuButton, width - appMenu.width, height + 8)
        }
    ]


    NMenu {
        id: appMenu

        // Un appui sur le bouton ne ferme pas : son clic s'en charge
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        NMenuItem { text: qsTr("+ Nouvel événement"); onTriggered: window.newEvent() }
        NMenuItem { text: qsTr("Aujourd’hui"); onTriggered: window.goToday() }
        NMenuItem { text: qsTr("Importer un fichier .ics…"); onTriggered: fileDialog.open() }
        NMenuItem { text: qsTr("Vue mensuelle"); checkable: true; checked: window.view === "month"; onTriggered: window.view = "month" }
        NMenuItem { text: qsTr("Vue hebdomadaire"); checkable: true; checked: window.view === "week"; onTriggered: window.view = "week" }
        NMenuItem { text: qsTr("Agenda"); checkable: true; checked: window.view === "agenda"; onTriggered: window.view = "agenda" }
    }

    EventDialog {
        id: eventDialog

        store: window.store
        onSaved: date => window.chosen = window.fromKey(date)
    }

    NFileDialog {
        id: fileDialog

        title: qsTr("Importer un agenda")
        patterns: ["*.ics"]
        onChosenUrls: urls => window.importFile(urls[0])
    }

    NDialog {
        id: importDialog

        property var found: ({ error: "", count: 0 })

        parent: Overlay.overlay
        anchors.centerIn: Overlay.overlay
        width: Math.min(window.width - 28, 400)
        title: qsTr("Importer un agenda")
        modal: true
        standardButtons: found.error ? Dialog.Close : Dialog.Ok | Dialog.Cancel

        // Le premier jour importé devient le jour choisi s'il est à venir
        onAccepted: {
            if (window.importer.apply() && found.first > window.key(window.today))
                window.chosen = window.fromKey(found.first)
        }

        Text {
            width: importDialog.availableWidth
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            color: importDialog.found.error ? Theme.dangerColor : Theme.textColor
            font.pixelSize: Theme.fontBody
            text: importDialog.found.error
                || qsTr("%n événement(s) à ajouter ou mettre à jour.", "", importDialog.found.count)
        }
    }

    component Word: Text {
        id: word

        signal clicked()
        property bool on: false
        property string name: text

        color: on || wordPress.lit ? Theme.textColor : Theme.subtleTextColor
        font.pixelSize: Theme.fontSmall

        NPress { id: wordPress; name: word.name; onClicked: word.clicked() }

        Rectangle {
            anchors { left: parent.left; right: parent.right; top: parent.bottom; topMargin: 3 }
            height: 1
            visible: word.on
            color: Theme.accentColor
        }
    }

    function capital(text) { return text.charAt(0).toUpperCase() + text.slice(1) }

    ColumnLayout {
        anchors {
            top: parent.top
            bottom: parent.bottom
            horizontalCenter: parent.horizontalCenter
            topMargin: 24
            bottomMargin: 18
        }
        width: window.view === "agenda" ? window.pageWidth : parent.width - 2 * window.pageMargin
        spacing: 0

        // La période, en grand, et des mots pour s'y déplacer
        RowLayout {
            Layout.fillWidth: true
            Layout.bottomMargin: 4
            spacing: 22

            Text {
                id: period

                Layout.fillWidth: true
                elide: Text.ElideRight
                color: Theme.textColor
                font.pixelSize: Theme.scaled(window.compactWindow ? 24 : 30)
                font.weight: Font.Light
                text: window.capital(window.view === "week"
                    ? window.format(window.gridStart, qsTr("d MMM")) + " – "
                        + window.format(window.addDays(window.gridStart, 6), qsTr("d MMM yyyy"))
                    : window.format(window.chosen, qsTr("MMMM yyyy")))
            }
            Word { text: "‹"; font.pixelSize: Theme.scaled(20); name: qsTr("Précédent"); onClicked: window.move(-1) }
            Word {
                text: qsTr("aujourd’hui")
                visible: window.key(window.chosen) !== window.key(window.today)
                onClicked: window.goToday()
            }
            Word { text: "›"; font.pixelSize: Theme.scaled(20); name: qsTr("Suivant"); onClicked: window.move(1) }
        }

        // Une phrase, puis les vues en mots
        RowLayout {
            Layout.fillWidth: true
            Layout.bottomMargin: 22
            spacing: 22

            Text {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: window.store.error !== "" ? Theme.dangerColor : Theme.mutedTextColor
                font.pixelSize: Theme.fontBody
                text: {
                    if (window.store.error !== "")
                        return window.store.error
                    const n = window.eventsOn(window.today, window.store.revision).length
                    return qsTr("Aujourd’hui, %1").arg(window.format(window.today, qsTr("dddd d MMMM")))
                        + " · " + (n ? qsTr("%n événement(s)", "", n) : qsTr("rien de prévu"))
                }
            }
            Repeater {
                model: [
                    { value: "month", text: qsTr("mois") },
                    { value: "week", text: qsTr("semaine") },
                    { value: "agenda", text: qsTr("agenda") }
                ]
                delegate: Word {
                    required property var modelData
                    text: modelData.text
                    on: window.view === modelData.value
                    onClicked: window.view = modelData.value
                }
            }
        }

        GridLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            columns: window.compactWindow ? 1 : 2
            columnSpacing: 40
            rowSpacing: 18

            // Grille du mois ou de la semaine : des nombres sur le papier
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                visible: window.view !== "agenda"
                spacing: 6

                GridLayout {
                    Layout.fillWidth: true
                    columns: 7
                    columnSpacing: 4
                    uniformCellWidths: true

                    Repeater {
                        model: [qsTr("dim"), qsTr("lun"), qsTr("mar"), qsTr("mer"), qsTr("jeu"), qsTr("ven"), qsTr("sam")]
                        delegate: Text {
                            required property string modelData
                            Layout.fillWidth: true
                            leftPadding: 8
                            text: modelData
                            color: Theme.subtleTextColor
                            font.pixelSize: Theme.fontSmall
                        }
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    columns: 7
                    columnSpacing: 4
                    rowSpacing: 4
                    uniformCellWidths: true
                    uniformCellHeights: true

                    Repeater {
                        model: window.cellCount

                        delegate: Item {
                            id: cell

                            required property int index
                            readonly property date day: window.addDays(window.gridStart, index)
                            readonly property var events: window.eventsOn(day, window.store.revision)
                            readonly property bool selected: window.key(day) === window.key(window.chosen)
                            readonly property bool isToday: window.key(day) === window.key(window.today)
                            readonly property bool outside: window.view === "month" && day.getMonth() !== window.chosen.getMonth()
                            // Autant de lignes que la hauteur le permet
                            readonly property int room: Math.max(0, Math.floor((height - 32) / Theme.scaled(17)))
                            readonly property int shown: events.length <= room ? events.length
                                : Math.max(0, room - 1)

                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.preferredWidth: 1
                            Layout.preferredHeight: 1
                            clip: true

                            activeFocusOnTab: true
                            Accessible.role: Accessible.Button
                            Accessible.name: window.format(day, qsTr("dddd d MMMM yyyy"))
                                + (events.length ? ", " + qsTr("%n événement(s)", "", events.length) : "")
                            Accessible.onPressAction: window.chosen = day
                            Keys.onSpacePressed: window.chosen = day
                            Keys.onReturnPressed: window.chosen = day
                            Keys.onEnterPressed: window.chosen = day

                            HoverHandler { id: dayHover }
                            TapHandler {
                                onTapped: {
                                    if (tapCount === 2)
                                        window.newEvent()
                                    else
                                        window.chosen = cell.day
                                }
                            }

                            // Le jour choisi : un voile ; le survol, un voile plus léger
                            Rectangle {
                                anchors.fill: parent
                                radius: Theme.radiusSmall
                                color: cell.selected ? Theme.veilColor
                                    : dayHover.hovered ? Theme.withAlpha(Theme.textColor, 0.025) : "transparent"
                                border.width: cell.activeFocus ? 1 : 0
                                border.color: Theme.lineColor
                            }

                            Text {
                                x: 8
                                y: 6
                                text: cell.day.getDate()
                                color: cell.isToday ? Theme.accentColor
                                    : cell.outside ? Theme.subtleTextColor : Theme.textColor
                                font.pixelSize: Theme.scaled(15)
                                font.weight: cell.isToday ? Font.Medium : Font.Light
                            }

                            // Cases trop basses : un simple point
                            Rectangle {
                                visible: cell.room === 0 && cell.events.length > 0
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: 10
                                width: 5
                                height: 5
                                radius: 2.5
                                color: cell.events.length ? cell.events[0].color : "transparent"
                            }

                            Column {
                                id: lines

                                x: 8
                                y: 30
                                width: parent.width - 12
                                spacing: 1
                                opacity: cell.outside ? 0.5 : 1

                                Repeater {
                                    model: cell.events.slice(0, cell.shown)

                                    delegate: Item {
                                        id: line

                                        required property var modelData

                                        width: lines.width
                                        height: Theme.scaled(16)

                                        Rectangle {
                                            anchors.verticalCenter: parent.verticalCenter
                                            width: 4
                                            height: 4
                                            radius: 2
                                            color: line.modelData.color
                                        }
                                        Text {
                                            anchors.fill: parent
                                            anchors.leftMargin: 9
                                            verticalAlignment: Text.AlignVCenter
                                            textFormat: Text.PlainText
                                            text: (line.modelData.time ? line.modelData.time + " " : "") + line.modelData.title
                                            color: lineHover.hovered ? Theme.textColor : Theme.mutedTextColor
                                            font.pixelSize: Theme.scaled(12)
                                            elide: Text.ElideRight
                                        }
                                        HoverHandler { id: lineHover; cursorShape: Qt.PointingHandCursor }
                                        TapHandler { onTapped: window.editEvent(line.modelData) }
                                    }
                                }

                                Text {
                                    visible: cell.room > 0 && cell.events.length > cell.shown
                                    width: lines.width
                                    elide: Text.ElideRight
                                    leftPadding: 9
                                    text: qsTr("et %1 de plus").arg(cell.events.length - cell.shown)
                                    color: Theme.subtleTextColor
                                    font.pixelSize: Theme.scaled(12)
                                }
                            }
                        }
                    }
                }
            }

            // L'agenda : les jours dans la marge, le plus proche en grand, et les
            // vides dits en mots. La liste occupe toute la largeur, pour que la
            // marge ne soit pas coupée
            Item {
                id: agendaPlace

                readonly property real side: (window.width - width) / 2

                Layout.fillWidth: true
                Layout.fillHeight: true
                visible: window.view === "agenda"

                NList {
                    id: agenda

                    x: -agendaPlace.side
                    width: window.width
                    height: parent.height
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    rows: window.agendaDays
                    ScrollBar.vertical: NScrollBar {}

                    header: Item {
                        width: agenda.width
                        height: past.visible ? past.height + 26 : 0

                        Word {
                            id: past

                            x: agendaPlace.side
                            visible: window.pastCount > 0
                            text: window.pastShown ? qsTr("cache les jours passés")
                                : qsTr("%n jour(s) passé(s)", "", window.pastCount)
                            onClicked: window.pastShown = !window.pastShown
                        }
                    }

                    delegate: Item {
                        id: group

                        required property var modelData
                        readonly property var events: window.eventsOn(window.fromKey(modelData.day), window.store.revision)

                        width: agenda.width
                        height: content.y + content.height + 34

                        Item {
                            x: agendaPlace.side

                            NMarginNote {
                                id: note

                                y: aside ? (group.modelData.age === 0 ? 14 : 8) : 0
                                text: window.dayWord(group.modelData.day)
                                color: group.modelData.age === 0 && window.thisMonth ? Theme.accentColor : Theme.subtleTextColor
                            }
                        }
                        Column {
                            id: content

                            x: agendaPlace.side
                            y: note.room
                            width: agendaPlace.width

                            Text {
                                visible: group.events.length === 0
                                height: visible ? implicitHeight + 8 : 0
                                text: qsTr("rien de prévu")
                                color: Theme.mutedTextColor
                                font.pixelSize: Theme.scaled(23)
                                font.weight: Font.Light
                            }
                            Repeater {
                                model: group.events

                                delegate: ComingEvent {
                                    required property var modelData

                                    event: modelData
                                    age: group.modelData.age
                                    width: content.width
                                    onActivated: window.editEvent(modelData)
                                }
                            }
                            // Le vide aussi se lit
                            Text {
                                visible: group.modelData.free > 1
                                topPadding: 26
                                leftPadding: group.events.length ? Theme.scaled(62) + 41 : 0
                                text: qsTr("%n jour(s) libre(s)", "", group.modelData.free)
                                color: Theme.subtleTextColor
                                font.pixelSize: Theme.fontSmall
                                font.italic: true
                            }
                        }
                    }

                    Text {
                        x: agendaPlace.side
                        visible: agenda.count === 0
                        text: qsTr("Rien ce mois-ci.")
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.fontBody
                    }
                }
            }

            // Le jour choisi, à côté : son nom, un mot pour ajouter, et son fil
            ColumnLayout {
                visible: window.view !== "agenda"
                Layout.fillWidth: window.compactWindow
                Layout.fillHeight: !window.compactWindow
                Layout.preferredWidth: Theme.scaled(280)
                Layout.maximumWidth: window.compactWindow ? Infinity : window.width * 0.32
                Layout.preferredHeight: window.compactWindow ? 210 : -1
                spacing: 6

                Text {
                    Layout.fillWidth: true
                    text: window.capital(window.format(window.chosen, qsTr("dddd d MMMM")))
                    color: Theme.textColor
                    font.pixelSize: Theme.scaled(window.compactWindow ? 16 : 20)
                    font.weight: Font.Light
                    wrapMode: Text.Wrap
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.bottomMargin: 8
                    spacing: 18

                    Text {
                        Layout.fillWidth: true
                        textFormat: Text.PlainText
                        text: window.chosenEvents.length
                            ? qsTr("%n événement(s)", "", window.chosenEvents.length)
                            : qsTr("rien de prévu")
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.fontSmall
                    }
                    Word { text: qsTr("ajoute"); onClicked: window.newEvent() }
                }

                DayThread {
                    id: daily

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    events: window.chosenEvents
                    now: window.key(window.chosen) === window.key(window.today) ? window.hourNow : -1
                    onActivated: event => window.editEvent(event)
                    Component.onCompleted: Qt.callLater(showStart)
                }
            }
        }
    }
}
