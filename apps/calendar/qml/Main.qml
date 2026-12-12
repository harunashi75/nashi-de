pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiCalendar

NWindow {
    id: window

    required property var store

    // Dates dans la langue du système ; leurs motifs sont traduits
    readonly property var uiLocale: Qt.locale()
    property date today: noon(new Date())
    // Jour sélectionné : il détermine aussi le mois ou la semaine affichés
    property date chosen: today
    property string view: "month"
    // La grille du calendrier plutôt que le fleuve du temps
    property bool classic: false

    readonly property date monthStart: new Date(chosen.getFullYear(), chosen.getMonth(), 1, 12)
    readonly property date gridStart: sunday(view === "week" ? chosen : monthStart)
    readonly property int cellCount: view === "week" ? 7
        : Math.ceil((monthStart.getDay()
            + new Date(chosen.getFullYear(), chosen.getMonth() + 1, 0).getDate()) / 7) * 7
    readonly property var chosenEvents: eventsOn(chosen, store.revision)
    readonly property var agendaDates: store.revision >= 0
        ? store.datesInMonth(key(chosen).slice(0, 7)) : []
    readonly property bool shortcutsEnabled: !eventDialog.visible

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

    function newEvent() { eventDialog.openFor(null, key(chosen)) }
    function editEvent(event) { eventDialog.openFor(event, event.date) }

    title: "Nashi Calendar"
    iconSource: "qrc:/nashi/icons/org.nashi.Calendar.svg"
    glyphSource: "qrc:/qt/qml/NashiKit/icons/app-calendar.svg"
    width: 1000
    height: 700
    minimumWidth: 485
    minimumHeight: 480
    visible: true

    onActiveChanged: {
        if (active) {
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
            if (window.key(new Date()) !== window.key(window.today))
                window.today = window.noon(new Date())
        }
    }

    Shortcut { sequences: [StandardKey.New]; enabled: window.shortcutsEnabled; onActivated: window.newEvent() }
    Shortcut { sequence: "Ctrl+T"; enabled: window.shortcutsEnabled; onActivated: window.goToday() }
    Shortcut { sequence: "PgUp"; enabled: window.shortcutsEnabled; onActivated: window.move(-1) }
    Shortcut { sequence: "PgDown"; enabled: window.shortcutsEnabled; onActivated: window.move(1) }

    headerItems: [
        NViewButton {
            classic: window.classic
            onClicked: window.classic = !window.classic
        },
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu de Nashi Calendar")
            onClicked: appMenu.visible ? appMenu.close() : appMenu.popup(menuButton, width - appMenu.width, height + 8)
        }
    ]

    OrbitView {
        anchors.fill: parent
        visible: !window.classic
        store: window.store
        onEdited: event => window.editEvent(event)
        onSaved: date => window.chosen = window.fromKey(date)
    }

    NMenu {
        id: appMenu

        // Un appui sur le bouton ne ferme pas : son clic s'en charge
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        NMenuItem { text: qsTr("+ Nouvel événement"); onTriggered: window.newEvent() }
        NMenuItem { text: qsTr("Aujourd’hui"); onTriggered: window.goToday() }
        NMenuItem { text: qsTr("Vue mensuelle"); checkable: true; checked: window.view === "month"; onTriggered: window.view = "month" }
        NMenuItem { text: qsTr("Vue hebdomadaire"); checkable: true; checked: window.view === "week"; onTriggered: window.view = "week" }
        NMenuItem { text: qsTr("Agenda"); checkable: true; checked: window.view === "agenda"; onTriggered: window.view = "agenda" }
    }

    EventDialog {
        id: eventDialog

        store: window.store
        onSaved: date => window.chosen = window.fromKey(date)
    }

    component SideText: Text {
        Layout.fillWidth: true
        textFormat: Text.PlainText
        color: Theme.mutedTextColor
        font.pixelSize: Theme.fontSmall
        wrapMode: Text.Wrap
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: window.contentMargin
        anchors.topMargin: WindowMetrics.ContentTopMargin
        spacing: 10
        visible: window.classic

        // Titre de la période et navigation (maquette : .cal-top)
        Flow {
            id: toolbar

            Layout.fillWidth: true
            spacing: 7

            readonly property real controlsWidth: previous.width + todayButton.width + next.width
                + switcher.width + addButton.width + 5 * spacing

            Text {
                width: Math.max(implicitWidth, toolbar.width - toolbar.controlsWidth - toolbar.spacing - 1)
                height: 38
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
                color: Theme.textColor
                font.pixelSize: window.compactWindow ? 20 : 24
                font.bold: true
                text: {
                    const raw = window.view === "week"
                        ? window.format(window.gridStart, qsTr("d MMM")) + " – "
                            + window.format(window.addDays(window.gridStart, 6), qsTr("d MMM yyyy"))
                        : window.format(window.chosen, qsTr("MMMM yyyy"))
                    return raw.charAt(0).toUpperCase() + raw.slice(1)
                }
            }

            NButton { id: previous; text: "‹"; Accessible.name: qsTr("Précédent"); onClicked: window.move(-1) }
            NButton { id: todayButton; text: qsTr("Aujourd’hui"); onClicked: window.goToday() }
            NButton { id: next; text: "›"; Accessible.name: qsTr("Suivant"); onClicked: window.move(1) }
            NSegmented {
                id: switcher
                width: 240
                height: 38
                options: [
                    { value: "month", text: qsTr("Mois") },
                    { value: "week", text: qsTr("Semaine") },
                    { value: "agenda", text: qsTr("Agenda") }
                ]
                current: window.view
                onActivated: value => window.view = value
            }
            NButton { id: addButton; text: qsTr("+ Événement"); primary: true; onClicked: window.newEvent() }
        }

        Text {
            Layout.fillWidth: true
            visible: text !== ""
            textFormat: Text.PlainText
            text: window.store.error
            color: Theme.dangerColor
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.Wrap
        }

        GridLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            columns: window.compactWindow ? 1 : 2
            columnSpacing: 10
            rowSpacing: 10

            // Grille du mois ou de la semaine
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                visible: window.view !== "agenda"
                spacing: 5

                GridLayout {
                    Layout.fillWidth: true
                    columns: 7
                    columnSpacing: 5
                    uniformCellWidths: true

                    Repeater {
                        model: [qsTr("Dim"), qsTr("Lun"), qsTr("Mar"), qsTr("Mer"), qsTr("Jeu"), qsTr("Ven"), qsTr("Sam")]
                        delegate: Text {
                            required property string modelData
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            text: modelData
                            color: Theme.mutedTextColor
                            font.pixelSize: Theme.fontSmall
                        }
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    columns: 7
                    columnSpacing: 5
                    rowSpacing: 5
                    uniformCellWidths: true
                    uniformCellHeights: true

                    Repeater {
                        model: window.cellCount

                        delegate: Rectangle {
                            id: cell

                            required property int index
                            readonly property date day: window.addDays(window.gridStart, index)
                            readonly property var events: window.eventsOn(day, window.store.revision)
                            readonly property bool selected: window.key(day) === window.key(window.chosen)
                            readonly property bool isToday: window.key(day) === window.key(window.today)
                            // Autant de pastilles que la hauteur le permet
                            readonly property int room: Math.max(0, Math.floor((height - 38) / 21))
                            readonly property int shown: events.length <= room ? events.length
                                : Math.max(0, room - 1)

                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.preferredWidth: 1
                            Layout.preferredHeight: 1
                            radius: window.compactWindow ? 11 : 16
                            color: Theme.veilColor
                            opacity: window.view === "month" && day.getMonth() !== window.chosen.getMonth() ? 0.55 : 1
                            border.width: activeFocus ? 2 : selected || dayMouse.containsMouse ? 1 : 0
                            border.color: Theme.accentColor
                            clip: true

                            activeFocusOnTab: true
                            Accessible.role: Accessible.Button
                            Accessible.name: window.format(day, qsTr("dddd d MMMM yyyy"))
                                + (events.length ? ", " + qsTr("%n événement(s)", "", events.length) : "")
                            Accessible.onPressAction: window.chosen = day
                            Keys.onSpacePressed: window.chosen = day
                            Keys.onReturnPressed: window.chosen = day
                            Keys.onEnterPressed: window.chosen = day

                            MouseArea {
                                id: dayMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                onClicked: window.chosen = cell.day
                                onDoubleClicked: window.newEvent()
                            }

                            Rectangle {
                                x: 6
                                y: 6
                                width: 24
                                height: 24
                                radius: 12
                                color: cell.isToday ? Theme.accentColor : "transparent"

                                Text {
                                    anchors.centerIn: parent
                                    text: cell.day.getDate()
                                    color: cell.isToday ? Theme.inkColor : Theme.textColor
                                    font.pixelSize: Theme.fontSmall
                                    font.bold: true
                                }
                            }

                            // Cases trop basses : un simple point
                            Rectangle {
                                visible: cell.room === 0 && cell.events.length > 0
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: 7
                                width: 6
                                height: 6
                                radius: 3
                                color: Theme.accentColor
                            }

                            Column {
                                id: chips

                                x: 5
                                y: 34
                                width: parent.width - 10
                                spacing: 3

                                Repeater {
                                    model: cell.events.slice(0, cell.shown)

                                    delegate: Rectangle {
                                        id: chip

                                        required property var modelData

                                        width: chips.width
                                        height: 18
                                        radius: 7
                                        color: Qt.tint(Theme.surfaceColor, Theme.withAlpha(Qt.color(modelData.color), 0.22))

                                        Rectangle {
                                            width: 3
                                            height: parent.height
                                            radius: 2
                                            color: chip.modelData.color
                                        }

                                        Text {
                                            anchors.fill: parent
                                            anchors.leftMargin: 7
                                            anchors.rightMargin: 3
                                            verticalAlignment: Text.AlignVCenter
                                            textFormat: Text.PlainText
                                            text: (chip.modelData.time ? chip.modelData.time + " " : "") + chip.modelData.title
                                            color: Theme.textColor
                                            font.pixelSize: 10
                                            elide: Text.ElideRight
                                        }

                                        MouseArea {
                                            anchors.fill: parent
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: window.editEvent(chip.modelData)
                                        }
                                    }
                                }

                                Text {
                                    visible: cell.room > 0 && cell.events.length > cell.shown
                                    text: "+" + (cell.events.length - cell.shown)
                                    color: Theme.mutedTextColor
                                    font.pixelSize: Theme.fontCaption
                                }
                            }
                        }
                    }
                }
            }

            // Agenda du mois
            ListView {
                id: agenda

                Layout.fillWidth: true
                Layout.fillHeight: true
                visible: window.view === "agenda"
                clip: true
                spacing: 6
                boundsBehavior: Flickable.StopAtBounds
                model: window.agendaDates
                ScrollBar.vertical: NScrollBar {}

                delegate: Column {
                    id: group

                    required property string modelData

                    width: agenda.width - 10
                    spacing: 6

                    Text {
                        topPadding: 8
                        leftPadding: 5
                        text: window.format(window.fromKey(group.modelData), qsTr("dddd d MMMM"))
                        color: Theme.mutedTextColor
                        font.pixelSize: 13
                        font.bold: true
                    }

                    Repeater {
                        model: window.eventsOn(window.fromKey(group.modelData), window.store.revision)

                        delegate: EventRow {
                            required property var modelData

                            event: modelData
                            width: group.width
                            color: Theme.veilColor
                            onActivated: window.editEvent(modelData)
                        }
                    }
                }

                Text {
                    visible: agenda.count === 0
                    text: qsTr("Aucun événement ce mois-ci.")
                    color: Theme.mutedTextColor
                    font.pixelSize: 13
                }
            }

            // Jour sélectionné (maquette : .cal-side)
            Rectangle {
                Layout.fillWidth: window.compactWindow
                Layout.fillHeight: !window.compactWindow
                Layout.preferredWidth: 215
                Layout.preferredHeight: window.compactWindow ? 145 : -1
                radius: 22
                color: Theme.veilColor

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: window.compactWindow ? 10 : 15
                    spacing: 8

                    Text {
                        Layout.fillWidth: true
                        text: {
                            const raw = window.format(window.chosen, qsTr("dddd d MMMM"))
                            return raw.charAt(0).toUpperCase() + raw.slice(1)
                        }
                        color: Theme.textColor
                        font.pixelSize: window.compactWindow ? 14 : 18
                        font.bold: true
                        wrapMode: Text.Wrap
                    }

                    SideText {
                        text: window.chosenEvents.length
                            ? qsTr("%n événement(s)", "", window.chosenEvents.length)
                            : qsTr("Aucun événement prévu")
                    }

                    NButton {
                        visible: !window.compactWindow
                        text: qsTr("+ Ajouter")
                        primary: true
                        onClicked: window.newEvent()
                    }

                    ListView {
                        id: daily

                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 7
                        boundsBehavior: Flickable.StopAtBounds
                        model: window.chosenEvents
                        ScrollBar.vertical: NScrollBar {}

                        delegate: EventRow {
                            required property var modelData

                            event: modelData
                            width: daily.width
                            onActivated: window.editEvent(modelData)
                        }
                    }
                }
            }
        }
    }
}
