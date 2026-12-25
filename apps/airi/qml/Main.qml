pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiAiri

NWindow {
    id: window

    required property var assistant

    // Vide : conversation pas encore commencée
    property string sessionId: ""
    // Fichier ou dossier en cours d'import
    property string importPath: ""
    property var preview: ({})
    property string notice: ""
    property bool exporting: false
    // La conversation qu'on renomme, et celle qu'on va supprimer
    property string renamingId: ""
    property string deletingId: ""
    // Les conversations passées, au lieu de celle en cours. Ce qu'on écrit
    // alors les cherche, et Entrée en commence une nouvelle
    property bool past: false

    readonly property var sessions: assistant.revision >= 0 ? assistant.sessions(past ? input.text : "") : []
    readonly property var messages: assistant.revision >= 0 ? assistant.messages(sessionId) : []
    readonly property var facts: assistant.revision >= 0 ? assistant.facts() : []
    readonly property var current: sessions.find(session => session.id === sessionId) ?? ({})
    readonly property string currentTitle: current.title ?? ""

    function open(id) {
        sessionId = id
        notice = ""
        deletingId = ""
        past = false
        input.text = ""
        input.forceActiveFocus()
    }

    function send() {
        if (!input.text.trim())
            return
        notice = ""
        const id = assistant.send(past ? "" : sessionId, input.text)
        if (id === "")
            return
        sessionId = id
        past = false
        input.text = ""
    }

    function showPast() {
        notice = ""
        deletingId = ""
        input.text = ""
        past = true
        pages.toTop()
        input.forceActiveFocus()
    }

    function askRename(id, title) {
        renamingId = id
        titleField.text = title
        renameDialog.open()
    }

    // Combien de jours depuis une date enregistrée ; -1 si on ne sait pas
    function daysSince(stamp) {
        const date = new Date(stamp ?? "")
        if (isNaN(date.getTime()))
            return -1
        const midnight = d => new Date(d.getFullYear(), d.getMonth(), d.getDate()).getTime()
        return Math.max(0, Math.round((midnight(new Date()) - midnight(date)) / 86400000))
    }

    function dayOf(stamp) {
        const days = daysSince(stamp)
        if (days < 0)
            return ""
        if (days === 0)
            return qsTr("aujourd’hui")
        if (days === 1)
            return qsTr("hier")
        const date = new Date(stamp)
        return date.toLocaleDateString(Qt.locale(), days < 7 ? "dddd"
            : date.getFullYear() === new Date().getFullYear() ? qsTr("d MMMM") : qsTr("d MMMM yyyy"))
    }

    // Les feuilles, par ancienneté puis par lignes ; le temps est écrit une fois
    function linesOf(sessions, columns) {
        const ages = [[], [], []]
        for (const session of sessions) {
            const days = daysSince(session.updated_at)
            ages[days === 0 ? 0 : days > 0 && days < 7 ? 1 : 2].push(session)
        }
        const titles = [qsTr("aujourd’hui"), qsTr("cette semaine"), qsTr("plus tôt")]
        const lines = []
        ages.forEach((list, age) => {
            for (let i = 0; i < list.length; i += columns)
                lines.push({ title: i === 0 ? titles[age] : "", sheets: list.slice(i, i + columns),
                    last: i + columns >= list.length })
        })
        return lines
    }

    function askImport(path) {
        const result = assistant.previewImport(path)
        if (result.error !== undefined) {
            notice = result.error
            return
        }
        importPath = path
        preview = result
        importDialog.open()
    }

    function runImport(includeProfile) {
        const result = assistant.importFrom(importPath, includeProfile)
        importDialog.close()
        notice = result.error ?? qsTr("Importé : %1 conversation(s), %2 souvenir(s).")
            .arg(result.sessions_added).arg(result.facts_added)
    }

    title: "Airi"
    headerTitle: false
    iconSource: "qrc:/nashi/icons/org.nashi.Airi.svg"
    width: 900
    height: 620
    minimumWidth: 560
    minimumHeight: 420
    visible: true

    Component.onCompleted: input.forceActiveFocus()

    Shortcut { sequences: [StandardKey.New]; onActivated: window.open("") }
    Shortcut { sequences: [StandardKey.Find]; onActivated: window.showPast() }
    Shortcut { sequence: "Escape"; enabled: window.past; onActivated: input.text !== "" ? input.text = "" : window.open(window.sessionId) }

    headerItems: [
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu d’Airi")
            onClicked: appMenu.visible ? appMenu.close() : appMenu.popup(menuButton, width - appMenu.width, height + 8)
        }
    ]


    NMenu {
        id: appMenu

        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        NMenuItem { text: "+ " + qsTr("Nouvelle conversation"); onTriggered: window.open("") }
        NMenuItem { text: qsTr("Souvenirs"); onTriggered: memoryDialog.open() }
        NMenuItem {
            text: qsTr("Renommer la conversation")
            enabled: window.sessionId !== "" && !window.past
            onTriggered: window.askRename(window.sessionId, window.currentTitle)
        }
        NMenuItem {
            text: qsTr("Supprimer la conversation")
            enabled: window.sessionId !== "" && !window.past
            onTriggered: window.deletingId = window.sessionId
        }
        NMenuItem {
            text: qsTr("Importer un export…")
            onTriggered: {
                window.exporting = false
                files.openFor("open")
            }
        }
        NMenuItem {
            text: qsTr("Reprendre un dossier Airi Mini…")
            onTriggered: {
                window.exporting = false
                files.openFor("folder")
            }
        }
        NMenuItem {
            text: qsTr("Exporter toutes mes données…")
            onTriggered: {
                window.exporting = true
                files.openFor("save", "", "airi-export.json")
            }
        }
    }

    NFileDialog {
        id: files

        title: window.exporting ? qsTr("Exporter mes données") : qsTr("Importer des données")
        patterns: ["*.json"]
        onChosen: paths => {
            if (!window.exporting)
                window.askImport(paths[0])
            else if (window.assistant.exportTo(paths[0]))
                window.notice = qsTr("Données exportées dans %1").arg(paths[0])
        }
    }

    NDialog {
        id: importDialog

        anchors.centerIn: Overlay.overlay
        width: Math.min(520, window.width - 40)
        modal: true
        title: qsTr("Importer des données")

        contentItem: ColumnLayout {
            spacing: 12

            Text {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                color: Theme.textColor
                font.pixelSize: Theme.fontBody
                text: qsTr("Conversations nouvelles : %1 (déjà présentes : %2)\nSouvenirs nouveaux : %3\nFichiers de profil : %4")
                    .arg(window.preview.sessions_new ?? 0).arg(window.preview.sessions_existing ?? 0)
                    .arg(window.preview.facts_new ?? 0).arg(window.preview.profile_files ?? 0)
            }

            NButton {
                Layout.fillWidth: true
                text: qsTr("Ajouter conversations et souvenirs")
                primary: true
                onClicked: window.runImport(false)
            }
            NButton {
                Layout.fillWidth: true
                visible: (window.preview.profile_files ?? 0) > 0
                text: qsTr("Tout importer et remplacer le profil")
                onClicked: window.runImport(true)
            }
            NButton {
                Layout.fillWidth: true
                text: qsTr("Annuler")
                onClicked: importDialog.close()
            }
        }
    }

    NDialog {
        id: renameDialog

        anchors.centerIn: Overlay.overlay
        width: Math.min(440, window.width - 40)
        modal: true
        title: qsTr("Renommer la conversation")
        standardButtons: Dialog.Save | Dialog.Cancel
        onOpened: titleField.forceActiveFocus()
        onAccepted: window.assistant.rename(window.renamingId, titleField.text)

        contentItem: NTextField {
            id: titleField
            inCard: true
            Accessible.name: qsTr("Titre")
            onAccepted: renameDialog.accept()
        }
    }

    NDialog {
        id: memoryDialog

        anchors.centerIn: Overlay.overlay
        width: Math.min(560, window.width - 40)
        height: Math.min(480, window.height - 60)
        modal: true
        title: qsTr("Souvenirs")
        standardButtons: Dialog.Close

        contentItem: ColumnLayout {
            spacing: 10

            RowLayout {
                spacing: 8

                NTextField {
                    id: factField
                    Layout.fillWidth: true
                    inCard: true
                    placeholderText: qsTr("Ce qu’Airi doit retenir…")
                    Accessible.name: qsTr("Nouveau souvenir")
                    onAccepted: {
                        if (window.assistant.addFact(text))
                            text = ""
                    }
                }
                NButton {
                    text: qsTr("Retenir")
                    primary: true
                    onClicked: factField.accepted()
                }
            }

            Text {
                Layout.fillWidth: true
                visible: text !== ""
                textFormat: Text.PlainText
                text: window.assistant.error
                color: Theme.dangerColor
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.Wrap
            }

            ListView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 6
                boundsBehavior: Flickable.StopAtBounds
                model: window.facts
                ScrollBar.vertical: NScrollBar {}

                delegate: RowLayout {
                    id: factRow

                    required property string modelData
                    required property int index

                    width: ListView.view.width - 10

                    Text {
                        Layout.fillWidth: true
                        textFormat: Text.PlainText
                        text: factRow.modelData
                        color: Theme.textColor
                        font.pixelSize: Theme.fontBody
                        wrapMode: Text.Wrap
                    }
                    NButton {
                        text: qsTr("Oublier")
                        onClicked: window.assistant.removeFact(factRow.index)
                    }
                }
            }
        }
    }

    component Word: Text {
        id: word

        signal clicked()

        color: wordPress.lit ? Theme.textColor : Theme.mutedTextColor
        font.pixelSize: Theme.fontBody

        NPress { id: wordPress; onClicked: word.clicked() }
    }

    ColumnLayout {
        id: page

        anchors {
            top: parent.top
            bottom: parent.bottom
            horizontalCenter: parent.horizontalCenter
            topMargin: 24
            bottomMargin: 22
        }
        width: window.pageWidth
        spacing: 0

        // « Airi › Curry du dimanche »
        RowLayout {
            Layout.fillWidth: true
            Layout.bottomMargin: 4
            spacing: 0

            Text {
                id: airiName

                readonly property bool away: !window.past && window.currentTitle !== ""

                textFormat: Text.PlainText
                text: window.assistant.name
                color: !away ? Theme.textColor : namePress.lit ? Theme.mutedTextColor : Theme.subtleTextColor
                font.pixelSize: Theme.scaled(30)
                font.weight: Font.Light
                NPress { id: namePress; enabled: airiName.away; onClicked: window.showPast() }
            }
            Text {
                visible: airiName.away
                text: "  ›  "
                color: Theme.subtleTextColor
                font.pixelSize: Theme.scaled(18)
            }
            Text {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                elide: Text.ElideRight
                text: airiName.away ? window.currentTitle : ""
                color: Theme.textColor
                font.pixelSize: Theme.scaled(30)
                font.weight: Font.Light
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.bottomMargin: 26
            spacing: 22

            Text {
                visible: text !== ""
                Layout.fillWidth: window.past
                textFormat: Text.PlainText
                elide: Text.ElideRight
                text: window.past ? qsTr("Écris pour chercher dans tout ce qui s’est dit.")
                    : window.dayOf(window.current.updated_at)
                color: Theme.subtleTextColor
                font.pixelSize: Theme.fontBody
            }
            Word {
                visible: !window.past
                text: qsTr("conversations")
                onClicked: window.showPast()
            }
            Word {
                text: window.facts.length > 0 ? qsTr("souvenirs · %1").arg(window.facts.length) : qsTr("souvenirs")
                onClicked: memoryDialog.open()
            }
            Item { Layout.fillWidth: true; visible: !window.past }
        }

        // Toute la largeur de la fenêtre : la marge ne doit pas être coupée
        Item {
            id: place

            readonly property real side: (window.width - width) / 2

            Layout.fillWidth: true
            Layout.fillHeight: true

            // La conversation, comme une page : tes phrases en grand, celles
            // d'Airi dessous
            ListView {
                id: thread

                x: -place.side
                width: window.width
                height: parent.height
                visible: !window.past
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                model: window.messages
                ScrollBar.vertical: NScrollBar {}
                onCountChanged: Qt.callLater(positionViewAtEnd)
                onVisibleChanged: if (visible) Qt.callLater(positionViewAtEnd)

                delegate: Item {
                    id: line

                    required property var modelData
                    required property int index
                    readonly property bool mine: modelData.role === "user"

                    width: ListView.view.width
                    height: content.y + content.height

                    // Sélectionnable, pour copier une réponse
                    TextEdit {
                        id: content

                        x: place.side
                        y: line.index === 0 ? 0 : line.mine ? 32 : 10
                        width: line.mine ? place.width : Math.min(place.width, Theme.scaled(660))
                        readOnly: true
                        selectByMouse: true
                        textFormat: TextEdit.PlainText
                        wrapMode: TextEdit.Wrap
                        text: line.modelData.content
                        color: line.mine ? Theme.textColor : Theme.mutedTextColor
                        selectionColor: Theme.accentColor
                        selectedTextColor: Theme.inkColor
                        font.pixelSize: Theme.scaled(line.mine ? 21 : 15)
                        font.weight: line.mine ? Font.Light : Font.Normal
                        Accessible.name: (line.mine ? qsTr("Toi") : window.assistant.name) + ": " + text
                    }
                }
                footer: Item { width: 1; height: 24 }
            }
            Text {
                width: parent.width
                visible: !window.past && thread.count === 0
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
                text: qsTr("%1 est là. Demande-lui quelque chose, ou tape /aide.").arg(window.assistant.name)
                color: Theme.mutedTextColor
                font.pixelSize: Theme.scaled(21)
                font.weight: Font.Light
            }

            // Celles d'avant, en feuilles
            NList {
                id: pages

                readonly property int gap: 32
                readonly property int columns: Math.max(1, Math.min(3,
                    Math.floor((place.width + gap) / (Theme.scaled(210) + gap))))

                x: -place.side
                width: window.width
                height: parent.height
                visible: window.past
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                rows: window.past ? window.linesOf(window.sessions, columns) : []
                topMargin: 10
                ScrollBar.vertical: NScrollBar {}

                delegate: Item {
                    id: shelf

                    required property var modelData

                    width: pages.width
                    height: sheets.y + sheets.height + (modelData.last ? 44 : 28)

                    Item {
                        x: place.side

                        NMarginNote {
                            id: note
                            y: aside ? 5 : 0
                            text: shelf.modelData.title
                        }
                    }
                    Row {
                        id: sheets

                        x: place.side
                        y: note.room
                        spacing: pages.gap

                        Repeater {
                            model: shelf.modelData.sheets

                            delegate: PastSheet {
                                required property var modelData

                                width: (place.width - (pages.columns - 1) * pages.gap) / pages.columns
                                title: modelData.title
                                excerpt: modelData.excerpt ?? ""
                                when: window.dayOf(modelData.updated_at)
                                onOpened: window.open(modelData.id)
                                onRenameRequested: window.askRename(modelData.id, modelData.title)
                                onDeleteRequested: window.deletingId = modelData.id
                            }
                        }
                    }
                }
            }
            Text {
                visible: window.past && pages.count === 0
                textFormat: Text.PlainText
                width: parent.width
                wrapMode: Text.Wrap
                text: input.text !== "" ? qsTr("Personne n’a parlé de « %1 » ici.").arg(input.text)
                    : qsTr("Rien encore. Écris à %1 pour commencer.").arg(window.assistant.name)
                color: Theme.subtleTextColor
                font.pixelSize: Theme.fontBody
            }
        }

        Text {
            Layout.fillWidth: true
            Layout.topMargin: 10
            visible: text !== ""
            textFormat: Text.PlainText
            text: window.assistant.error || window.notice
            color: window.assistant.error ? Theme.dangerColor : Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.Wrap
        }

        Flow {
            Layout.fillWidth: true
            Layout.topMargin: 10
            visible: window.deletingId !== ""
            spacing: 22

            Text {
                width: Math.min(implicitWidth, page.width)
                textFormat: Text.PlainText
                text: qsTr("Supprimer définitivement « %1 » ?")
                    .arg(window.sessions.find(session => session.id === window.deletingId)?.title ?? "")
                color: Theme.textColor
                font.pixelSize: Theme.fontBody
                wrapMode: Text.Wrap
            }
            Word {
                text: qsTr("supprime")
                color: Theme.dangerColor
                onClicked: {
                    const id = window.deletingId
                    window.deletingId = ""
                    if (window.assistant.remove(id) && id === window.sessionId) {
                        window.sessionId = ""
                        input.forceActiveFocus()
                    }
                }
            }
            Word { text: qsTr("garde"); onClicked: window.deletingId = "" }
        }

        // La ligne : écrire à Airi, ou chercher
        Item {
            Layout.fillWidth: true
            Layout.topMargin: 14
            implicitHeight: input.implicitHeight + 9

            TextInput {
                id: input

                width: parent.width - hint.width - 20
                clip: true
                maximumLength: 8000
                color: Theme.textColor
                selectionColor: Theme.withAlpha(Theme.accentColor, 0.35)
                selectedTextColor: Theme.textColor
                font.pixelSize: Theme.scaled(16)
                selectByMouse: true
                Accessible.name: window.past ? qsTr("Rechercher une conversation") : qsTr("Message")
                onAccepted: window.send()

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: input.text === "" && input.preeditText === ""
                    text: window.past ? qsTr("cherche, ou écris à %1 puis Entrée").arg(window.assistant.name)
                        : qsTr("écris à %1, puis Entrée").arg(window.assistant.name)
                    color: Theme.subtleTextColor
                    font: input.font
                }
            }
            Text {
                id: hint

                anchors.right: parent.right
                anchors.baseline: input.baseline
                text: window.past ? (input.text !== "" ? qsTr("Entrée : une nouvelle conversation") : "") : qsTr("/aide")
                color: Theme.subtleTextColor
                font.pixelSize: Theme.fontSmall
            }
            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: 1
                color: input.activeFocus ? Theme.withAlpha(Theme.textColor, 0.6) : Theme.trackColor
            }
        }
    }
}
