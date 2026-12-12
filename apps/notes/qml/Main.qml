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
    // La liste en cartes plutôt que les pensées qui flottent
    property bool classic: false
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

    title: "Nashi Notes"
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
            if (window.classic)
                search.forceActiveFocus()
        }
    }
    Shortcut {
        sequence: "Escape"
        enabled: window.shortcutsEnabled && window.editing
        onActivated: window.confirming ? window.confirming = false : window.home()
    }

    headerItems: [
        NViewButton {
            classic: window.classic
            onClicked: {
                if (window.flush()) {
                    window.editing = false
                    window.classic = !window.classic
                }
            }
        },
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu de Nashi Notes")
            onClicked: appMenu.visible ? appMenu.close() : appMenu.popup(menuButton, width - appMenu.width, height + 8)
        }
    ]

    OrbitView {
        id: orbit

        anchors.fill: parent
        visible: !window.classic && !window.editing
        store: window.store
        onOpened: note => window.openNote(note)
    }

    NMenu {
        id: appMenu

        // Un appui sur le bouton ne ferme pas : son clic s'en charge
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        NMenuItem { text: "+ " + qsTr("Nouvelle note"); onTriggered: window.create() }
        NMenuItem { text: qsTr("Toutes les notes"); onTriggered: window.home() }
        NMenuItem { text: qsTr("Exporter la note (.txt)"); enabled: window.editing; onTriggered: window.askExport() }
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

    component Muted: Text {
        textFormat: Text.PlainText
        color: Theme.mutedTextColor
        font.pixelSize: Theme.fontCaption
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: window.contentMargin
        anchors.topMargin: WindowMetrics.ContentTopMargin
        spacing: 12
        visible: !orbit.visible

        Text {
            Layout.fillWidth: true
            visible: text !== ""
            textFormat: Text.PlainText
            text: window.store.error
            color: Theme.dangerColor
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.Wrap
        }

        // Accueil (maquette : #homeView)
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !window.editing
            spacing: 12

            RowLayout {
                spacing: 8

                NTextField {
                    id: search
                    Layout.fillWidth: true
                    placeholderText: qsTr("Rechercher une note…")
                    Accessible.name: qsTr("Rechercher une note")
                }
                NButton { text: "+ " + qsTr("Nouvelle note"); primary: true; onClicked: window.create() }
            }

            RowLayout {
                Layout.leftMargin: 5
                Layout.rightMargin: 5

                Column {
                    Layout.fillWidth: true
                    spacing: 4

                    Text {
                        text: qsTr("Mes notes")
                        color: Theme.textColor
                        font.pixelSize: 27
                        font.bold: true
                    }
                    Muted { text: qsTr("Vos idées, à votre rythme."); font.pixelSize: 13 }
                }
                Muted {
                    Layout.alignment: Qt.AlignBottom
                    text: qsTr("%n note(s)", "", window.results.length)
                }
            }

            GridView {
                id: grid

                readonly property int columns: Math.max(1, Math.floor(width / 205))

                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                cellWidth: Math.floor(width / columns)
                cellHeight: 155
                boundsBehavior: Flickable.StopAtBounds
                model: window.results
                ScrollBar.vertical: NScrollBar {}

                delegate: Item {
                    id: cell

                    required property var modelData

                    width: grid.cellWidth
                    height: grid.cellHeight

                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: 5
                        radius: 23
                        color: cardMouse.containsMouse ? Theme.veilHoverColor : Theme.veilColor
                        border.width: activeFocus ? 2 : 0
                        border.color: Theme.accentColor

                        activeFocusOnTab: true
                        Accessible.role: Accessible.Button
                        Accessible.name: cell.modelData.title || qsTr("Sans titre")
                        Accessible.onPressAction: window.openNote(cell.modelData)
                        Keys.onSpacePressed: window.openNote(cell.modelData)
                        Keys.onReturnPressed: window.openNote(cell.modelData)
                        Keys.onEnterPressed: window.openNote(cell.modelData)

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 17
                            spacing: 9

                            Text {
                                Layout.fillWidth: true
                                textFormat: Text.PlainText
                                text: cell.modelData.title || qsTr("Sans titre")
                                color: Theme.textColor
                                font.pixelSize: 16
                                font.bold: true
                                elide: Text.ElideRight
                            }
                            Muted {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                // Un extrait suffit : la carte n'a que trois lignes
                                text: cell.modelData.text.slice(0, 300) || qsTr("Note vide")
                                font.pixelSize: 13
                                wrapMode: Text.Wrap
                                maximumLineCount: 3
                                elide: Text.ElideRight
                                clip: true
                            }
                            Muted { text: Qt.formatDate(new Date(cell.modelData.updated), "yyyy-MM-dd") }
                        }

                        MouseArea {
                            id: cardMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: window.openNote(cell.modelData)
                        }
                    }
                }

                Muted {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 35
                    visible: grid.count === 0
                    text: search.text.trim() ? qsTr("Aucune note trouvée.") : qsTr("Créez votre première note.")
                    font.pixelSize: 13
                }
            }
        }

        // Éditeur (maquette : .notes-editor)
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: window.editing
            spacing: 10

            RowLayout {
                spacing: 8

                NButton { text: "← " + qsTr("Notes"); onClicked: window.home() }
                Item { Layout.fillWidth: true }
                NButton { text: "↓"; Accessible.name: qsTr("Exporter"); onClicked: window.askExport() }
                NButton { text: qsTr("Supprimer"); onClicked: window.confirming = true }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 62
                visible: window.confirming
                radius: 18
                color: Theme.veilColor

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Supprimer cette note ?")
                        color: Theme.textColor
                        font.pixelSize: 13
                        elide: Text.ElideRight
                    }
                    NButton { text: qsTr("Annuler"); onClicked: window.confirming = false }
                    NButton { text: qsTr("Supprimer"); primary: true; onClicked: window.removeNote() }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 24
                color: Theme.veilColor

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 8

                    TextField {
                        id: titleField

                        Layout.fillWidth: true
                        padding: 0
                        background: null
                        placeholderText: qsTr("Titre de la note")
                        placeholderTextColor: Theme.mutedTextColor
                        color: Theme.textColor
                        selectionColor: Theme.accentColor
                        selectedTextColor: Theme.inkColor
                        font.pixelSize: 24
                        font.weight: Font.DemiBold
                        Accessible.name: qsTr("Titre")
                        onTextChanged: window.edited()
                        onAccepted: body.forceActiveFocus()
                        KeyNavigation.tab: body
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 1
                        color: Theme.borderColor
                    }

                    Flickable {
                        id: paper

                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: NScrollBar {}

                        TextArea.flickable: TextArea {
                            id: body

                            padding: 0
                            topPadding: 4
                            rightPadding: 10
                            background: null
                            textFormat: TextEdit.PlainText
                            wrapMode: TextEdit.Wrap
                            placeholderText: qsTr("Écrivez ici…")
                            placeholderTextColor: Theme.mutedTextColor
                            color: Theme.textColor
                            selectionColor: Theme.accentColor
                            selectedTextColor: Theme.inkColor
                            selectByMouse: true
                            font.pixelSize: 15
                            Accessible.name: qsTr("Contenu de la note")
                            onTextChanged: window.edited()
                        }
                    }
                }
            }

            RowLayout {
                Layout.leftMargin: 5
                Layout.rightMargin: 5

                Muted {
                    Layout.fillWidth: true
                    text: window.dirty ? qsTr("Modifications en cours…")
                        : window.noteId !== "" ? qsTr("Enregistré localement") : qsTr("Sauvegarde locale")
                }
                Muted {
                    text: qsTr("%n mot(s)", "", window.words) + " · "
                        + qsTr("%n caractère(s)", "", body.length)
                }
            }
        }
    }
}
