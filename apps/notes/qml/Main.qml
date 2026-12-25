pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiNotes

NWindow {
    id: window

    required property var store

    property bool editing: false
    // Vide tant qu'une nouvelle note n'a rien à enregistrer
    property string noteId: ""
    // Modifications pas encore écrites
    property bool dirty: false
    property bool loading: false
    property bool confirming: false
    property bool closeAnyway: false

    readonly property var results: store.revision >= 0 ? store.notes(search.text) : []

    // ------------------------------------------------------------
    // Les feuilles : grandes aujourd'hui, plus petites cette semaine,
    // tassées ensuite ; une ligne de la vue en porte quelques-unes
    // ------------------------------------------------------------

    readonly property int sheetGap: 36
    // La feuille du clavier, dans « results » (-1 : aucune)
    property int cursor: -1

    readonly property var lines: {
        // Un texte agrandi veut des feuilles plus larges
        const room = pageWidth / Theme.scaled(100) * 100
        const columns = room >= 680 ? [2, 3, 4] : room >= 480 ? [2, 2, 3] : [1, 1, 2]
        const titles = [qsTr("aujourd’hui"), qsTr("cette semaine"), qsTr("plus tôt")]
        const lines = []
        let from = 0
        while (from < results.length) {
            const age = ageOf(results[from].updated)
            let end = from
            while (end < results.length && end - from < columns[age] && ageOf(results[end].updated) === age)
                ++end
            const first = lines.length === 0 || lines[lines.length - 1].age !== age
            if (first && lines.length > 0)
                lines[lines.length - 1].last = true
            lines.push({ age: age, title: first ? titles[age] : "", last: false, columns: columns[age],
                         from: from, notes: results.slice(from, end) })
            from = end
        }
        return lines
    }

    function daysSince(ms) {
        const day = x => new Date(x.getFullYear(), x.getMonth(), x.getDate()).getTime()
        return Math.round((day(new Date()) - day(new Date(ms))) / 86400000)
    }

    function ageOf(ms) {
        const days = daysSince(ms)
        return days <= 0 ? 0 : days < 7 ? 1 : 2
    }

    function moveTo(index) {
        cursor = Math.max(-1, Math.min(results.length - 1, index))
        if (cursor < 0) {
            search.forceActiveFocus()
            return
        }
        list.positionViewAtIndex(lines.findIndex(line => cursor < line.from + line.notes.length), ListView.Contain)
    }

    // La feuille au-dessous ou au-dessus, à la même hauteur dans la ligne
    function moveLine(step) {
        const at = lines.findIndex(line => cursor < line.from + line.notes.length)
        const next = lines[at + step]
        if (cursor < 0 || at < 0)
            moveTo(0)
        else if (next)
            moveTo(next.from + Math.min(next.notes.length - 1,
                Math.floor((cursor - lines[at].from + 0.5) / lines[at].columns * next.columns)))
        else if (step < 0)
            moveTo(-1)
    }

    readonly property int words: body.text.trim() ? body.text.trim().split(/\s+/).length : 0
    readonly property bool shortcutsEnabled: !exportDialog.visible

    function show(note) {
        loading = true
        noteId = note.id ?? ""
        titleField.text = note.title ?? ""
        body.text = note.text ?? ""
        loading = false
        dirty = false
        confirming = false
    }

    function flush() {
        saveTimer.stop()
        if (!dirty)
            return true
        const id = store.save(noteId, titleField.text, body.text)
        if (id === "")
            return false
        noteId = id
        dirty = false
        return true
    }

    function edited() {
        if (loading)
            return
        dirty = true
        saveTimer.restart()
    }

    // Les trois quittent la note courante : rien n'est abandonné si
    // son enregistrement échoue
    function openNote(note) {
        if (!flush())
            return
        show(note)
        editing = true
        body.forceActiveFocus()
    }

    function create() {
        if (!flush())
            return
        show({})
        editing = true
        titleField.forceActiveFocus()
    }

    function home() {
        if (!flush())
            return
        editing = false
        confirming = false
        search.forceActiveFocus()
    }

    function removeNote() {
        saveTimer.stop()
        if (noteId !== "" && !store.remove(noteId))
            return
        dirty = false
        editing = false
        confirming = false
    }

    function askExport() {
        if (!editing)
            return
        exportError.text = ""
        pathField.text = store.exportPath(titleField.text)
        exportDialog.open()
    }

    title: editing ? (titleField.text !== "" ? qsTr("%1 — Notes").arg(titleField.text) : qsTr("Notes")) : qsTr("Notes")
    headerTitle: false
    iconSource: "qrc:/nashi/icons/org.nashi.Notes.svg"
    glyphSource: "qrc:/qt/qml/NashiKit/icons/app-notes.svg"
    width: 850
    height: 600
    minimumWidth: 420
    minimumHeight: 420
    visible: true

    // Relire ce qu'une autre fenêtre a pu changer
    onActiveChanged: {
        if (!active || dirty)
            return
        store.reload()
        if (editing && noteId !== "") {
            const note = store.note(noteId)
            if (note.id === undefined)
                editing = false
            else if (note.title !== titleField.text || note.text !== body.text)
                show(note)
        }
    }

    // Si l'écriture échoue, la première fermeture est refusée
    onClosing: close => {
        if (!flush() && !closeAnyway) {
            closeAnyway = true
            close.accepted = false
        }
    }

    Timer {
        id: saveTimer
        interval: 500
        onTriggered: window.flush()
    }

    Shortcut { sequences: [StandardKey.New]; enabled: window.shortcutsEnabled; onActivated: window.create() }
    Shortcut { sequences: [StandardKey.Save]; enabled: window.shortcutsEnabled; onActivated: window.flush() }
    Shortcut {
        sequences: [StandardKey.Find]
        enabled: window.shortcutsEnabled
        onActivated: {
            window.home()
            search.forceActiveFocus()
        }
    }
    Shortcut {
        sequence: "Escape"
        enabled: window.shortcutsEnabled && window.editing
        onActivated: window.confirming ? window.confirming = false : window.home()
    }

    headerItems: [
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu de Nashi Notes")
            onClicked: appMenu.visible ? appMenu.close() : appMenu.popup(menuButton, width - appMenu.width, height + 8)
        }
    ]


    NMenu {
        id: appMenu

        // Un appui sur le bouton ne ferme pas : son clic s'en charge
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        NMenuItem { text: qsTr("Nouvelle note"); onTriggered: window.create() }
        NMenuItem { text: qsTr("Toutes les notes"); enabled: window.editing; onTriggered: window.home() }
        NMenuItem { text: qsTr("Exporter la note (.txt)"); enabled: window.editing; onTriggered: window.askExport() }
        NMenuItem { text: qsTr("Effacer la note"); enabled: window.editing; onTriggered: window.confirming = true }
    }

    NDialog {
        id: exportDialog

        anchors.centerIn: Overlay.overlay
        width: Math.min(480, window.width - 40)
        modal: true
        title: qsTr("Exporter la note")
        standardButtons: Dialog.Save | Dialog.Cancel
        onOpened: pathField.forceActiveFocus()
        // Le dialogue reste ouvert si l'export échoue
        onAccepted: {
            exportError.text = window.store.exportText(pathField.text, titleField.text, body.text)
            if (exportError.text !== "")
                open()
        }

        contentItem: ColumnLayout {
            spacing: 8

            NTextField {
                id: pathField
                Layout.fillWidth: true
                inCard: true
                Accessible.name: qsTr("Chemin du fichier")
                onAccepted: exportDialog.accept()
            }

            Text {
                id: exportError
                Layout.fillWidth: true
                visible: text !== ""
                textFormat: Text.PlainText
                color: Theme.dangerColor
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.Wrap
            }
        }
    }

    // « aujourd'hui, 14:05 », « hier », « 3 mars »
    function when(ms) {
        const d = new Date(ms)
        const now = new Date()
        const days = daysSince(ms)
        if (days === 0)
            return qsTr("aujourd’hui, %1").arg(Qt.formatTime(d, "HH:mm"))
        if (days === 1)
            return qsTr("hier")
        if (days < 7)
            return qsTr("il y a %n jour(s)", "", days)
        return d.getFullYear() === now.getFullYear() ? Qt.formatDate(d, "d MMMM") : Qt.formatDate(d, "d MMMM yyyy")
    }

    // Le clic droit sur une note : son nom, puis ses verbes
    Popup {
        id: noteMenu

        property var note: null

        function show(note, x, y, source) {
            this.note = note
            const at = source.mapToItem(window.contentItem, x, y)
            this.x = Math.min(at.x, window.contentItem.width - width - 8)
            this.y = Math.min(at.y, window.contentItem.height - implicitHeight - 8)
            open()
        }

        parent: window.contentItem
        width: 200
        padding: 8
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        background: Rectangle {
            radius: Theme.radiusMenu
            color: Theme.panelColor
            border.color: Theme.lineColor
        }

        contentItem: Column {
            spacing: 0

            Text {
                width: parent.width
                leftPadding: 8
                rightPadding: 8
                bottomPadding: 6
                textFormat: Text.PlainText
                elide: Text.ElideRight
                text: noteMenu.note ? (noteMenu.note.title || qsTr("Sans titre")) : ""
                color: Theme.subtleTextColor
                font.pixelSize: Theme.fontSmall
            }
            NMenuItem {
                width: parent.width
                text: qsTr("ouvre")
                onClicked: { noteMenu.close(); window.openNote(noteMenu.note) }
            }
            NMenuItem {
                width: parent.width
                text: qsTr("efface")
                onClicked: {
                    noteMenu.close()
                    window.forget(noteMenu.note)
                }
            }
        }
    }

    // Effacer depuis la liste : sans question, mais rattrapable un instant
    property var forgotten: null

    function forget(note) {
        if (!note || !store.remove(note.id))
            return
        forgotten = note
        forgetTimer.restart()
    }

    function unforget() {
        if (!forgotten)
            return
        store.save("", forgotten.title, forgotten.text)
        forgotten = null
    }

    Timer {
        id: forgetTimer
        interval: 8000
        onTriggered: window.forgotten = null
    }

    Shortcut {
        sequences: [StandardKey.Undo]
        enabled: window.shortcutsEnabled && !window.editing && window.forgotten !== null
        onActivated: window.unforget()
    }

    ColumnLayout {
        anchors {
            top: parent.top
            bottom: parent.bottom
            horizontalCenter: parent.horizontalCenter
            topMargin: 24
            bottomMargin: 18
        }
        width: window.pageWidth
        spacing: 0

        // Le fil, en grand : « Notes », puis le titre de la note ouverte
        Row {
            Layout.fillWidth: true
            Layout.bottomMargin: 4

            Text {
                id: rootCrumb

                textFormat: Text.PlainText
                text: qsTr("Notes")
                color: !window.editing ? Theme.textColor
                    : rootPress.lit ? Theme.mutedTextColor : Theme.subtleTextColor
                font.pixelSize: Theme.scaled(30)
                font.weight: Font.Light
                Behavior on color { ColorAnimation { duration: Theme.motionNormal } }

                NPress { id: rootPress; enabled: window.editing; onClicked: window.home() }
            }
            Text {
                visible: window.editing
                anchors.baseline: rootCrumb.baseline
                text: "  ›  "
                color: Theme.subtleTextColor
                font.pixelSize: Theme.scaled(18)
            }
            // Le titre de la note : on l'écrit directement dans le fil
            TextInput {
                id: titleField

                visible: window.editing
                anchors.baseline: rootCrumb.baseline
                width: Math.max(160, Math.min(contentWidth + 8, parent.parent.width - rootCrumb.width - 60))
                clip: true
                color: Theme.textColor
                selectionColor: Theme.withAlpha(Theme.accentColor, 0.35)
                selectedTextColor: Theme.textColor
                font.pixelSize: Theme.scaled(30)
                font.weight: Font.Light
                selectByMouse: true
                Accessible.name: qsTr("Titre")
                onTextChanged: window.edited()
                onAccepted: body.forceActiveFocus()
                KeyNavigation.tab: body

                Text {
                    visible: titleField.text === ""
                    text: qsTr("sans titre")
                    color: Theme.subtleTextColor
                    font: titleField.font
                }
            }
        }

        // Une phrase : combien de notes, ou l'état de celle qu'on écrit
        Text {
            Layout.fillWidth: true
            Layout.bottomMargin: search.text !== "" && !window.editing ? 6 : 26
            textFormat: Text.PlainText
            elide: Text.ElideRight
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontBody
            text: {
                if (window.store.error !== "")
                    return window.store.error
                if (window.editing) {
                    const state = window.dirty ? qsTr("en cours d’écriture")
                        : window.noteId !== "" ? qsTr("enregistrée") : qsTr("pas encore écrite")
                    return state + " · " + qsTr("%n mot(s)", "", window.words)
                }
                if (window.results.length === 0 && search.text.trim() === "")
                    return qsTr("Aucune note. Ctrl+N en commence une.")
                return qsTr("%n note(s)", "", window.results.length)
            }
        }

        // Taper filtre les notes ; Échap remet tout
        TextInput {
            id: search

            Layout.fillWidth: true
            Layout.bottomMargin: text !== "" ? 12 : 0
            // Toujours là pour recevoir la frappe, invisible tant qu'elle est vide
            Layout.preferredHeight: text !== "" ? implicitHeight : 0
            opacity: text !== "" ? 1 : 0
            visible: !window.editing
            focus: !window.editing
            color: Theme.accentColor
            font.pixelSize: Theme.fontSmall
            Accessible.name: qsTr("Rechercher une note")
            onTextChanged: { window.cursor = -1; list.toTop() }
            Keys.onEscapePressed: text = ""
            Keys.onReturnPressed: if (window.results.length > 0) window.openNote(window.results[0])
            Keys.onDownPressed: list.forceActiveFocus()
        }

        // Accueil : les notes, en feuilles posées. La vue prend toute la
        // fenêtre, pour écrire le temps dans la marge
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !window.editing

            NList {
                id: list

                readonly property real side: (window.width - window.pageWidth) / 2

                x: -side
                width: window.width
                height: parent.height
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                rows: window.lines
                // Le curseur va de feuille en feuille, pas de ligne en ligne
                currentIndex: -1
                keyNavigationEnabled: false
                activeFocusOnTab: true
                ScrollBar.vertical: NScrollBar {}

                onActiveFocusChanged: if (activeFocus && window.cursor < 0) window.moveTo(0)
                Keys.onRightPressed: window.moveTo(window.cursor + 1)
                Keys.onLeftPressed: window.moveTo(window.cursor - 1)
                Keys.onDownPressed: window.moveLine(1)
                Keys.onUpPressed: window.moveLine(-1)
                Keys.onReturnPressed: window.openNote(window.results[window.cursor])
                Keys.onEnterPressed: window.openNote(window.results[window.cursor])
                Keys.onDeletePressed: {
                    window.forget(window.results[window.cursor])
                    window.moveTo(window.cursor)
                }
                Keys.onEscapePressed: search.forceActiveFocus()
                // Continuer de taper continue de filtrer
                Keys.onPressed: event => {
                    if (event.text.length === 1 && event.text > " "
                            && !(event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))) {
                        search.forceActiveFocus()
                        search.insert(search.length, event.text)
                        event.accepted = true
                    }
                }

                delegate: Item {
                    id: line

                    required property var modelData

                    width: ListView.view.width
                    height: note.room + sheets.height + (modelData.last ? 40 : 26)

                    Item {
                        x: list.side
                        width: window.pageWidth

                        NMarginNote {
                            id: note
                            y: aside ? 4 : 0
                            text: line.modelData.title
                        }

                        Row {
                            id: sheets

                            y: note.room
                            spacing: window.sheetGap

                            Repeater {
                                model: line.modelData.notes

                                delegate: NoteSheet {
                                    required property var modelData
                                    required property int index

                                    width: (window.pageWidth - (line.modelData.columns - 1) * window.sheetGap)
                                        / line.modelData.columns
                                    age: line.modelData.age
                                    title: modelData.title || qsTr("Sans titre")
                                    untitled: !modelData.title
                                    body: modelData.text
                                    when: window.when(modelData.updated)
                                    current: list.activeFocus && window.cursor === line.modelData.from + index
                                    onOpened: window.openNote(modelData)
                                    onForgotten: window.forget(modelData)
                                    onMenuRequested: (x, y) => noteMenu.show(modelData, x, y, this)
                                }
                            }
                        }
                    }
                }
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 20
                visible: list.count === 0 && search.text.trim() !== ""
                text: qsTr("Rien ne correspond.")
                color: Theme.mutedTextColor
                font.pixelSize: Theme.scaled(13)
            }
        }

        // Une note : le texte seul, en colonne de lecture
        Flickable {
            id: paper

            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: window.editing
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: NScrollBar {}

            TextArea.flickable: TextArea {
                id: body

                leftPadding: 0
                rightPadding: Math.max(10, paper.width - 680)
                topPadding: 0
                bottomPadding: 40
                background: null
                textFormat: TextEdit.PlainText
                wrapMode: TextEdit.Wrap
                placeholderText: qsTr("Écris ici…")
                placeholderTextColor: Theme.subtleTextColor
                color: Theme.textColor
                selectionColor: Theme.withAlpha(Theme.accentColor, 0.35)
                selectedTextColor: Theme.textColor
                selectByMouse: true
                font.pixelSize: Theme.scaled(16)
                Accessible.name: qsTr("Contenu de la note")
                onTextChanged: window.edited()
            }
        }

        // Effacer la note ouverte : une phrase, deux mots
        Row {
            Layout.topMargin: 10
            visible: window.editing && window.confirming
            spacing: 18

            Text {
                text: qsTr("Effacer cette note ?")
                color: Theme.textColor
                font.pixelSize: Theme.fontSmall
            }
            Repeater {
                model: [qsTr("efface"), qsTr("garde")]

                delegate: Text {
                    required property string modelData

                    text: modelData
                    color: confirmPress.lit ? Theme.textColor : Theme.mutedTextColor
                    font.pixelSize: Theme.fontSmall
                    NPress {
                        id: confirmPress
                        onClicked: parent.modelData === qsTr("garde") ? window.confirming = false : window.removeNote()
                    }
                }
            }
        }

        // Une note effacée depuis la liste : on peut la rattraper
        Row {
            Layout.topMargin: 10
            visible: !window.editing && window.forgotten !== null
            spacing: 18

            Text {
                text: qsTr("« %1 » est effacée.").arg(window.forgotten ? (window.forgotten.title || qsTr("Sans titre")) : "")
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }
            Text {
                text: qsTr("rattrape")
                color: undoPress.lit ? Theme.textColor : Theme.accentColor
                font.pixelSize: Theme.fontSmall
                NPress { id: undoPress; onClicked: window.unforget() }
            }
        }
    }
}
