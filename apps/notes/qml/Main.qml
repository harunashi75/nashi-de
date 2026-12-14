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
        const day = x => new Date(x.getFullYear(), x.getMonth(), x.getDate()).getTime()
        const days = Math.round((day(now) - day(d)) / 86400000)
        if (days === 0)
            return qsTr("aujourd’hui, %1").arg(Qt.formatTime(d, "HH:mm"))
        if (days === 1)
            return qsTr("hier")
        if (days < 7)
            return qsTr("il y a %n jour(s)", "", days)
        return d.getFullYear() === now.getFullYear() ? Qt.formatDate(d, "d MMMM") : Qt.formatDate(d, "d MMMM yyyy")
    }

    function wordCount(text) {
        const t = text.trim()
        return t ? t.split(/\s+/).length : 0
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
        anchors.fill: parent
        anchors.leftMargin: window.width < 700 ? 28 : 56
        anchors.rightMargin: window.width < 700 ? 28 : 56
        anchors.topMargin: 24
        anchors.bottomMargin: 18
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
                    : rootHover.hovered ? Theme.mutedTextColor : Theme.subtleTextColor
                font.pixelSize: 30
                font.weight: Font.Light
                Behavior on color { ColorAnimation { duration: Theme.motionNormal } }

                HoverHandler { id: rootHover; enabled: window.editing; cursorShape: Qt.PointingHandCursor }
                TapHandler { enabled: window.editing; onTapped: window.home() }
            }
            Text {
                visible: window.editing
                anchors.baseline: rootCrumb.baseline
                text: "  ›  "
                color: Theme.subtleTextColor
                font.pixelSize: 18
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
                font.pixelSize: 30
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
            font.pixelSize: Theme.fontSmall + 1
            Accessible.name: qsTr("Rechercher une note")
            Keys.onEscapePressed: text = ""
            Keys.onReturnPressed: if (window.results.length > 0) window.openNote(window.results[0])
            Keys.onDownPressed: list.forceActiveFocus()
        }

        // Accueil : les notes, en rangées
        ListView {
            id: list

            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.maximumWidth: 840
            visible: !window.editing
            clip: true
            leftMargin: 8
            boundsBehavior: Flickable.StopAtBounds
            model: window.results
            keyNavigationEnabled: true
            ScrollBar.vertical: NScrollBar {}

            delegate: Item {
                id: row

                required property var modelData
                required property int index
                readonly property bool hovered: rowHover.hovered

                width: ListView.view.width - 24
                height: 48

                activeFocusOnTab: true
                Accessible.role: Accessible.Button
                Accessible.name: modelData.title || qsTr("Sans titre")
                Accessible.onPressAction: window.openNote(modelData)
                Keys.onReturnPressed: window.openNote(modelData)
                Keys.onEnterPressed: window.openNote(modelData)
                Keys.onDeletePressed: window.forget(modelData)

                HoverHandler { id: rowHover }
                TapHandler { onTapped: window.openNote(row.modelData) }
                TapHandler {
                    acceptedButtons: Qt.RightButton
                    onTapped: eventPoint => noteMenu.show(row.modelData, eventPoint.position.x, eventPoint.position.y, row)
                }

                Rectangle {
                    anchors.fill: parent
                    anchors.leftMargin: -8
                    anchors.rightMargin: -8
                    radius: Theme.radiusSmall
                    color: row.ListView.isCurrentItem && list.activeFocus ? Theme.veilColor : "transparent"
                }

                Text {
                    id: label

                    anchors.verticalCenter: parent.verticalCenter
                    width: Math.min(implicitWidth, parent.width - info.width - 40)
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    text: row.modelData.title || qsTr("Sans titre")
                    color: row.modelData.title ? Theme.textColor : Theme.mutedTextColor
                    font.pixelSize: 17
                }

                // Le début du texte, très pâle, tant qu'il reste de la place
                Text {
                    anchors.left: label.right
                    anchors.leftMargin: 14
                    anchors.right: info.left
                    anchors.rightMargin: 24
                    anchors.baseline: label.baseline
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    maximumLineCount: 1
                    text: row.modelData.text.slice(0, 200).replace(/\s+/g, " ")
                    color: Theme.subtleTextColor
                    font.pixelSize: Theme.fontSmall
                    visible: !row.hovered
                }

                Text {
                    id: info

                    anchors.right: parent.right
                    anchors.baseline: label.baseline
                    visible: !row.hovered
                    textFormat: Text.PlainText
                    text: window.when(row.modelData.updated) + " · " + qsTr("%n mot(s)", "", window.wordCount(row.modelData.text))
                    color: Theme.subtleTextColor
                    font.pixelSize: Theme.fontSmall
                }

                // Au survol : les verbes de la note
                Row {
                    anchors.right: parent.right
                    anchors.baseline: label.baseline
                    visible: row.hovered
                    spacing: 18

                    Repeater {
                        model: [qsTr("ouvre"), qsTr("efface")]

                        delegate: Text {
                            required property string modelData

                            text: modelData
                            color: verbHover.hovered ? Theme.textColor : Theme.mutedTextColor
                            font.pixelSize: Theme.fontSmall
                            HoverHandler { id: verbHover; cursorShape: Qt.PointingHandCursor }
                            TapHandler {
                                onTapped: modelData === qsTr("efface")
                                    ? window.forget(row.modelData) : window.openNote(row.modelData)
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
                font.pixelSize: 13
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
                font.pixelSize: 16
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
                    color: confirmHover.hovered ? Theme.textColor : Theme.mutedTextColor
                    font.pixelSize: Theme.fontSmall
                    HoverHandler { id: confirmHover; cursorShape: Qt.PointingHandCursor }
                    TapHandler {
                        onTapped: modelData === qsTr("garde") ? window.confirming = false : window.removeNote()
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
                color: undoHover.hovered ? Theme.textColor : Theme.accentColor
                font.pixelSize: Theme.fontSmall
                HoverHandler { id: undoHover; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: window.unforget() }
            }
        }
    }
}
