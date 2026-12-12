pragma ComponentBehavior: Bound

import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiEditor

// Nashi Editor (maquette : suiteDocs.editor, main.ed)
NWindow {
    id: window

    // Fichiers ou dossier passés en ligne de commande
    required property var initialPaths

    property var views: []
    property int current: -1
    readonly property EditorView view: current >= 0 && current < views.length ? views[current] : null
    // Rang du prochain « sans-titre »
    property int untitledCount: 0
    property string message: ""
    // La scène Orbite, ou la vue d'origine
    property bool classic: false
    // Fermeture de la fenêtre confirmée pour tous les documents
    property bool quitting: false
    // Enregistrements et fermetures demandés (voir askSave, saveAs)
    property var afterSave: null
    property var afterDecision: null
    // Résultats de la recherche dans le document courant (recomptés
    // à chaque modification, d'où la longueur dans l'expression)
    readonly property int matches: searchBar.visible && view && findField.text !== ""
        ? backend.count(view.editor.textDocument, findField.text, caseButton.checked) + 0 * view.editor.length
        : 0
    readonly property bool shortcutsEnabled: !fileDialog.visible && !saveDialog.visible && !lineDialog.visible && !palette.visible

    function askOpen() {
        fileDialog.openFor("open", view && view.path !== "" ? backend.parentFolder(view.path) : settings.projectFolder)
    }

    function select(index) {
        if (index < 0 || index >= views.length)
            return
        current = index
        Qt.callLater(() => { if (window.view) window.view.focusText() })
    }

    function createView(properties) {
        const v = viewComponent.createObject(stack, Object.assign({ backend: backend, fontSize: settings.fontSize }, properties))
        views = views.concat([v])
        return v
    }

    function newDocument() {
        ++untitledCount
        createView({ untitledName: qsTr("sans-titre") + (untitledCount === 1 ? "" : "-" + untitledCount) + ".txt" })
        select(views.length - 1)
        saveSession()
    }

    function show(text) {
        message = text
        messageTimer.restart()
    }

    // Fichier : nouvel onglet ; dossier : devient le projet
    function openPath(path, quiet) {
        if (backend.isDir(path)) {
            setProject(path)
            return true
        }
        const existing = views.findIndex(v => v.path === path)
        if (existing >= 0) {
            select(existing)
            return true
        }
        // Un « sans-titre » vide et intact laisse sa place
        const reuse = view && view.path === "" && view.empty && !view.dirty ? view : null
        const v = reuse ?? createView({})
        const error = v.load(path)
        if (error !== "") {
            if (!reuse)
                removeView(views.indexOf(v))
            if (!quiet)
                show(backend.fileName(path) + " : " + error)
            return false
        }
        select(views.indexOf(v))
        saveSession()
        return true
    }

    function setProject(path) {
        settings.projectFolder = path
        settings.projectVisible = true
    }

    function removeView(index) {
        const v = views[index]
        const next = views.slice()
        next.splice(index, 1)
        views = next
        v.destroy()
        if (views.length === 0) {
            current = -1
            if (!quitting)
                newDocument()
        } else {
            select(Math.min(index < current ? current - 1 : current, views.length - 1))
        }
        saveSession()
    }

    // then() est appelé seulement si l'enregistrement a réussi
    function save(v, then) {
        if (!v)
            return
        if (v.path === "") {
            saveAs(v, then)
            return
        }
        const error = v.saveTo(v.path)
        if (error !== "") {
            show(error)
            return
        }
        if (then)
            then()
    }

    function saveAs(v, then) {
        if (!v)
            return
        afterSave = { view: v, then: then }
        const folder = v.path !== "" ? backend.parentFolder(v.path)
            : settings.projectFolder !== "" ? settings.projectFolder : backend.homePath
        fileDialog.openFor("save", folder, v.name)
    }

    // Modifications non enregistrées : demande avant de continuer
    function confirmLeave(v, then) {
        if (!v.dirty) {
            then()
            return
        }
        select(views.indexOf(v))
        afterDecision = { view: v, then: then }
        saveDialog.open()
    }

    function closeTab(index) {
        const v = views[index]
        if (v)
            confirmLeave(v, () => window.removeView(window.views.indexOf(v)))
    }

    // Demande pour chaque document modifié, puis ferme
    function closeNextDirty() {
        const v = views.find(item => item.dirty)
        if (!v) {
            quitting = true
            saveSession()
            window.close()
            return
        }
        confirmLeave(v, () => {
            v.editor.textDocument.modified = false
            window.closeNextDirty()
        })
    }

    function saveSession() {
        if (!sessionReady)
            return
        settings.openFiles = JSON.stringify(views.filter(v => v.path !== "").map(v => v.path))
        settings.currentFile = view ? view.path : ""
    }
    property bool sessionReady: false

    property bool replaceMode: false

    function toggleSearch(replace) {
        if (searchBar.visible && !replace) {
            searchBar.visible = false
            if (view)
                view.focusText()
            return
        }
        searchBar.visible = true
        replaceMode = replace || replaceMode
        if (view && view.editor.selectedText !== "" && !/[\n\u2029]/.test(view.editor.selectedText))
            findField.text = view.editor.selectedText
        if (replace) {
            replaceField.forceActiveFocus()
        } else {
            findField.forceActiveFocus()
            findField.selectAll()
        }
    }

    // stay : en tapant, on reste sur l'occurrence déjà trouvée
    function findNext(backward, stay) {
        if (!view || findField.text === "")
            return
        const edit = view.editor
        const from = backward || stay ? edit.selectionStart : edit.selectionEnd
        const found = backend.find(edit.textDocument, findField.text, from, backward, caseButton.checked)
        if (found.start < 0)
            return
        edit.select(found.start, found.end)
    }

    function selectionMatches() {
        const edit = view.editor
        const selected = edit.selectedText
        return caseButton.checked ? selected === findField.text
            : selected.toLowerCase() === findField.text.toLowerCase()
    }

    function replaceOne() {
        if (!view || findField.text === "")
            return
        if (selectionMatches()) {
            const edit = view.editor
            const start = edit.selectionStart
            edit.remove(start, edit.selectionEnd)
            edit.insert(start, replaceField.text)
            edit.select(start + replaceField.text.length, start + replaceField.text.length)
        }
        findNext(false)
    }

    function replaceAll() {
        if (!view || findField.text === "")
            return
        const count = backend.replaceAll(view.editor.textDocument, findField.text, replaceField.text, caseButton.checked)
        show(count === 0 ? qsTr("Aucune occurrence.") : qsTr("%n occurrence(s) remplacée(s).", "", count))
    }

    // « Texte » est aussi l'identifiant interne du langage sans coloration
    function languageLabel(name) {
        return name === "Texte" ? qsTr("Texte") : name
    }

    function openPalette(mode) {
        if (mode === "search") {
            if (settings.projectFolder === "") {
                show(qsTr("Ouvre d'abord un dossier pour chercher dans le projet."))
                return
            }
            const selected = view ? view.editor.selectedText : ""
            palette.openIn("search", selected !== "" && !/[\n\u2029]/.test(selected) ? selected : "")
            return
        }
        if (mode === "files") {
            const seen = new Set()
            const items = []
            for (const v of views) {
                if (v.path === "")
                    continue
                seen.add(v.path)
                items.push({ label: v.name, detail: backend.displayPath(backend.parentFolder(v.path)),
                    hint: qsTr("ouvert"), run: () => window.openPath(v.path, false) })
            }
            for (const f of backend.projectFiles(settings.projectFolder, settings.showHidden, 4000)) {
                if (seen.has(f.path))
                    continue
                items.push({ label: f.name, detail: f.rel, hint: "", run: () => window.openPath(f.path, false) })
            }
            palette.fileItems = items
        } else if (mode === "languages") {
            palette.languageItems = backend.languages.map(name => ({
                label: window.languageLabel(name), detail: "", hint: view && view.language === name ? qsTr("actuel") : "",
                run: () => { if (window.view) window.view.language = name }
            }))
        } else {
            const has = view !== null
            const cmd = (label, hint, run, needsView) => ({ label: label, detail: "", hint: hint, run: run, skip: needsView && !has })
            palette.commandItems = [
                cmd(qsTr("Nouveau fichier"), "Ctrl+N", () => window.newDocument()),
                cmd(qsTr("Ouvrir un fichier…"), "Ctrl+O", () => window.askOpen()),
                cmd(qsTr("Ouvrir un dossier…"), "", () => fileDialog.openFor("folder", settings.projectFolder)),
                cmd(qsTr("Enregistrer"), "Ctrl+S", () => window.save(window.view), true),
                cmd(qsTr("Enregistrer sous…"), qsTr("Ctrl+Maj+S"), () => window.saveAs(window.view), true),
                cmd(qsTr("Fermer l'onglet"), "Ctrl+W", () => window.closeTab(window.current), true),
                cmd(qsTr("Rechercher"), "Ctrl+F", () => window.toggleSearch(false), true),
                cmd(qsTr("Rechercher dans le projet"), qsTr("Ctrl+Maj+F"), () => Qt.callLater(() => window.openPalette("search"))),
                cmd(qsTr("Remplacer"), "Ctrl+H", () => window.toggleSearch(true), true),
                cmd(qsTr("Aller à la ligne…"), "Ctrl+G", () => lineDialog.open(), true),
                cmd(qsTr("Commenter / décommenter"), "Ctrl+/", () => window.view.toggleComment(), true),
                cmd(qsTr("Changer le langage…"), "", () => Qt.callLater(() => window.openPalette("languages")), true),
                cmd(qsTr("Afficher / masquer l'explorateur"), "Ctrl+B", () => settings.projectVisible = !settings.projectVisible),
                cmd(qsTr("Retour à la ligne automatique"), "Alt+Z", () => settings.wordWrap = !settings.wordWrap),
                cmd(qsTr("Minicarte"), "", () => settings.minimap = !settings.minimap),
                cmd(qsTr("Afficher / masquer les fichiers cachés"), "", () => settings.showHidden = !settings.showHidden),
                cmd(qsTr("Fermer le dossier"), "", () => settings.projectFolder = ""),
                cmd(qsTr("Zoom avant"), "Ctrl++", () => window.zoom(1)),
                cmd(qsTr("Zoom arrière"), "Ctrl+-", () => window.zoom(-1)),
                cmd(qsTr("Zoom par défaut"), "Ctrl+0", () => window.zoom(0)),
            ].filter(item => !item.skip)
        }
        palette.openIn(mode)
    }

    // La ligne « demande » de la vue Orbite
    function ask(phrase) {
        if (phrase === qsTr("fichiers…")) {
            openPalette("files")
        } else if (phrase === qsTr("ouvrir…")) {
            askOpen()
        } else if (phrase === qsTr("commandes…")) {
            openPalette("commands")
        } else if (/^(enregistre|enregistrer|save)$/i.test(phrase)) {
            save(view)
        } else if (/^(nouveau|new)$/i.test(phrase)) {
            newDocument()
        } else if (view) {
            const line = phrase.match(/^(?:(?:va (?:à|a) la )?ligne|line|:)?\s*(\d+)$/i)
            if (line) {
                view.goToLine(Number(line[1]))
                return
            }
            const query = phrase.replace(/^(?:va (?:à|a)|cherche|go to|find)\s+/i, "")
            const edit = view.editor
            const found = backend.find(edit.textDocument, query, edit.selectionEnd, false, false)
            if (found.start < 0) {
                orbit.say(qsTr("Je ne trouve pas « %1 » dans ce texte.").arg(query))
            } else {
                edit.select(found.start, found.end)
                view.focusText()
            }
        }
    }

    function zoom(step) {
        settings.fontSize = step === 0 ? 13 : Math.max(9, Math.min(28, settings.fontSize + step))
        for (const v of views)
            v.fontSize = settings.fontSize
    }

    title: view ? (view.dirty ? "• " : "") + view.name + " — Nashi Editor" : "Nashi Editor"
    iconSource: "qrc:/nashi/icons/org.nashi.Editor.svg"
    glyphSource: "qrc:/qt/qml/NashiKit/icons/app-editor.svg"
    width: 1060
    height: 700
    minimumWidth: 520
    minimumHeight: 420
    visible: true

    onClosing: close => {
        if (quitting)
            return
        if (views.some(v => v.dirty)) {
            close.accepted = false
            closeNextDirty()
            return
        }
        saveSession()
    }

    // Revenir dans la fenêtre : relire ce qui a changé sur le disque
    onActiveChanged: {
        if (!active)
            return
        for (const v of views)
            v.checkDisk()
        project.refresh()
    }

    onCurrentChanged: saveSession()

    Component.onCompleted: {
        if (settings.projectFolder !== "" && !backend.isDir(settings.projectFolder))
            settings.projectFolder = ""
        if (initialPaths.length > 0) {
            for (const path of initialPaths)
                openPath(path, false)
        } else {
            let paths = []
            try { paths = JSON.parse(settings.openFiles) } catch (e) {}
            for (const path of paths)
                openPath(path, true)
            const last = views.findIndex(v => v.path === settings.currentFile)
            if (last >= 0)
                select(last)
        }
        if (views.length === 0)
            newDocument()
        sessionReady = true
        saveSession()
    }

    EditorBackend { id: backend }

    Settings {
        id: settings

        property string projectFolder: ""
        property bool projectVisible: true
        property bool showHidden: false
        property bool wordWrap: false
        property bool minimap: false
        property int fontSize: 13
        // Onglets à rouvrir : chemins en JSON
        property string openFiles: "[]"
        property string currentFile: ""
    }

    Timer {
        id: messageTimer
        interval: 6000
        onTriggered: window.message = ""
    }

    Component {
        id: viewComponent

        EditorView {
            wrap: settings.wordWrap
            showMinimap: settings.minimap
        }
    }

    Shortcut { sequence: "Ctrl+L"; enabled: window.shortcutsEnabled && !window.classic; onActivated: orbit.focusAsk() }
    Shortcut { sequences: [StandardKey.New]; enabled: window.shortcutsEnabled; onActivated: window.newDocument() }
    Shortcut { sequences: [StandardKey.Open]; enabled: window.shortcutsEnabled; onActivated: window.askOpen() }
    Shortcut { sequences: [StandardKey.Save]; enabled: window.shortcutsEnabled; onActivated: window.save(window.view) }
    Shortcut { sequence: "Ctrl+Shift+S"; enabled: window.shortcutsEnabled; onActivated: window.saveAs(window.view) }
    Shortcut { sequences: [StandardKey.Close]; enabled: window.shortcutsEnabled; onActivated: window.closeTab(window.current) }
    Shortcut { sequences: [StandardKey.Find]; enabled: window.shortcutsEnabled; onActivated: window.toggleSearch(false) }
    Shortcut { sequence: "Ctrl+H"; enabled: window.shortcutsEnabled; onActivated: window.toggleSearch(true) }
    Shortcut { sequences: [StandardKey.FindNext]; enabled: window.shortcutsEnabled; onActivated: window.findNext(false) }
    Shortcut { sequences: [StandardKey.FindPrevious]; enabled: window.shortcutsEnabled; onActivated: window.findNext(true) }
    Shortcut { sequence: "Ctrl+G"; enabled: window.shortcutsEnabled; onActivated: lineDialog.open() }
    Shortcut { sequence: "Ctrl+P"; enabled: window.shortcutsEnabled; onActivated: window.openPalette("files") }
    Shortcut { sequences: ["Ctrl+Shift+P", "F1"]; enabled: window.shortcutsEnabled; onActivated: window.openPalette("commands") }
    Shortcut { sequence: "Ctrl+Shift+F"; enabled: window.shortcutsEnabled; onActivated: window.openPalette("search") }
    Shortcut { sequence: "Alt+Z"; enabled: window.shortcutsEnabled; onActivated: settings.wordWrap = !settings.wordWrap }
    Shortcut { sequence: "Ctrl+B"; enabled: window.shortcutsEnabled; onActivated: settings.projectVisible = !settings.projectVisible }
    Shortcut { sequences: ["Ctrl+Tab", "Ctrl+PgDown"]; enabled: window.shortcutsEnabled; onActivated: window.select((window.current + 1) % window.views.length) }
    Shortcut { sequences: ["Ctrl+Shift+Tab", "Ctrl+PgUp"]; enabled: window.shortcutsEnabled; onActivated: window.select((window.current + window.views.length - 1) % window.views.length) }
    Shortcut { sequences: [StandardKey.ZoomIn, "Ctrl+="]; enabled: window.shortcutsEnabled; onActivated: window.zoom(1) }
    Shortcut { sequences: [StandardKey.ZoomOut]; enabled: window.shortcutsEnabled; onActivated: window.zoom(-1) }
    Shortcut { sequence: "Ctrl+0"; enabled: window.shortcutsEnabled; onActivated: window.zoom(0) }
    Shortcut {
        sequence: "Escape"
        enabled: window.shortcutsEnabled && searchBar.visible
        onActivated: window.toggleSearch(false)
    }

    headerItems: [
        NViewButton {
            classic: window.classic
            onClicked: window.classic = !window.classic
        },
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu de Nashi Editor")
            onClicked: appMenu.visible ? appMenu.close() : appMenu.popup(menuButton, width - appMenu.width, height + 8)
        }
    ]

    // Sous le texte : le fil des versions, les lunes et la ligne « demande »
    OrbitView {
        id: orbit

        anchors.fill: parent
        visible: !window.classic
        view: window.view
        documents: window.views
        current: window.current
        onSelectRequested: index => window.select(index)
        onCommand: phrase => window.ask(phrase)
    }

    // Menu de l'app (maquette : .app-menu)
    NMenu {
        id: appMenu

        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        NMenuItem { text: qsTr("Nouveau fichier"); onTriggered: window.newDocument() }
        NMenuItem { text: qsTr("Ouvrir un fichier…"); onTriggered: window.askOpen() }
        NMenuItem { text: qsTr("Ouvrir un dossier…"); onTriggered: fileDialog.openFor("folder", settings.projectFolder) }
        NMenuItem { text: qsTr("Enregistrer"); enabled: window.view !== null; onTriggered: window.save(window.view) }
        NMenuItem { text: qsTr("Palette de commandes…"); onTriggered: window.openPalette("commands") }
        NMenuItem {
            text: qsTr("Retour à la ligne")
            checkable: true
            checked: settings.wordWrap
            onTriggered: settings.wordWrap = !settings.wordWrap
        }
        NMenuItem {
            text: qsTr("Minicarte")
            checkable: true
            checked: settings.minimap
            onTriggered: settings.minimap = !settings.minimap
        }
        NMenuItem {
            text: qsTr("Fichiers cachés")
            checkable: true
            checked: settings.showHidden
            onTriggered: settings.showHidden = !settings.showHidden
        }
    }

    Palette {
        id: palette

        onLineRequested: line => { if (window.view) window.view.goToLine(line) }
        onSearchRequested: query => {
            const found = backend.searchProject(settings.projectFolder, query, false, settings.showHidden, 200)
            palette.searchItems = found.map(hit => ({
                label: hit.text, detail: hit.rel + ":" + hit.line, hint: "",
                run: () => { if (window.openPath(hit.path, false)) window.view.goToLine(hit.line) }
            }))
        }
    }

    NFileDialog {
        id: fileDialog

        showHidden: settings.showHidden
        onShowHiddenChanged: settings.showHidden = showHidden

        onChosen: paths => {
            const path = paths[0]
            if (mode === "open") {
                window.openPath(path, false)
            } else if (mode === "folder") {
                window.setProject(path)
            } else if (window.afterSave) {
                const pending = window.afterSave
                window.afterSave = null
                const error = pending.view.saveTo(path)
                if (error !== "") {
                    window.show(error)
                    return
                }
                window.saveSession()
                project.refresh()
                if (pending.then)
                    pending.then()
            }
        }
        onClosed: if (mode === "save") Qt.callLater(() => { window.afterSave = null })
    }

    // Enregistrer avant de fermer ?
    NDialog {
        id: saveDialog

        anchors.centerIn: Overlay.overlay
        width: Math.min(460, window.width - 40)
        modal: true
        title: qsTr("Enregistrer les modifications ?")

        contentItem: Text {
            textFormat: Text.PlainText
            text: window.afterDecision
                ? qsTr("« %1 » a des modifications qui ne sont pas enregistrées.").arg(window.afterDecision.view.name)
                : ""
            color: Theme.mutedTextColor
            font.pixelSize: 13
            wrapMode: Text.Wrap
        }

        footer: Item {
            implicitHeight: 54

            Row {
                anchors.right: parent.right
                anchors.rightMargin: 20
                anchors.top: parent.top
                spacing: 8

                NButton {
                    text: qsTr("Annuler")
                    onClicked: {
                        window.afterDecision = null
                        saveDialog.close()
                    }
                }
                NButton {
                    text: qsTr("Ne pas enregistrer")
                    onClicked: {
                        const pending = window.afterDecision
                        window.afterDecision = null
                        saveDialog.close()
                        pending.then()
                    }
                }
                NButton {
                    primary: true
                    text: qsTr("Enregistrer")
                    onClicked: {
                        const pending = window.afterDecision
                        window.afterDecision = null
                        saveDialog.close()
                        window.save(pending.view, pending.then)
                    }
                }
            }
        }
    }

    NDialog {
        id: lineDialog

        anchors.centerIn: Overlay.overlay
        width: Math.min(360, window.width - 40)
        modal: true
        title: qsTr("Aller à la ligne")
        standardButtons: Dialog.Ok | Dialog.Cancel
        onOpened: {
            lineField.text = window.view ? String(window.view.position.line) : ""
            lineField.forceActiveFocus()
            lineField.selectAll()
        }
        onAccepted: {
            const line = parseInt(lineField.text)
            if (window.view && line > 0)
                window.view.goToLine(line)
        }

        contentItem: NTextField {
            id: lineField

            inCard: true
            inputMethodHints: Qt.ImhDigitsOnly
            validator: IntValidator { bottom: 1 }
            placeholderText: window.view ? "1 à " + backend.blockCount(window.view.editor.textDocument) : ""
            Accessible.name: qsTr("Numéro de ligne")
            onAccepted: lineDialog.accept()
        }
    }


    component Tool: NButton {
        implicitHeight: 28
    }

    // Petit bouton plat (ou à bascule) des barres discrètes
    component Mini: ToolButton {
        id: mini

        property bool on: false

        implicitWidth: 26
        implicitHeight: 26
        hoverEnabled: true
        contentItem: Text {
            text: mini.text
            color: mini.on ? Theme.accentTextColor : Theme.mutedTextColor
            font.pixelSize: 13
            font.weight: mini.on ? Font.DemiBold : Font.Normal
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: 8
            color: mini.on ? Theme.accentSoftColor
                : mini.hovered ? Theme.withAlpha(Theme.textColor, 0.08) : "transparent"
        }
    }

    component Status: Text {
        id: status

        signal clicked()

        color: statusMouse.containsMouse && statusMouse.enabled ? Theme.textColor : Theme.mutedTextColor
        font.pixelSize: Theme.fontCaption

        MouseArea {
            id: statusMouse

            anchors.fill: parent
            anchors.margins: -4
            hoverEnabled: true
            enabled: status.clickable
            cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
            onClicked: status.clicked()
        }
        property bool clickable: false
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: window.contentMargin
        anchors.topMargin: WindowMetrics.ContentTopMargin + (window.classic ? 0 : 76)
        anchors.leftMargin: window.classic ? window.contentMargin : window.width >= 700 ? 92 : 12
        anchors.rightMargin: window.classic ? window.contentMargin : window.views.length > 1 ? 150 : 24
        anchors.bottomMargin: window.classic ? window.contentMargin : 112
        spacing: 6

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8

            // Explorateur : sans cadre, posé sur le fond de la fenêtre
            ProjectPanel {
                id: project

                Layout.preferredWidth: 220
                Layout.fillHeight: true
                visible: window.classic && settings.projectVisible && window.width > 640
                backend: backend
                root: settings.projectFolder
                showHidden: settings.showHidden
                openDocuments: window.views
                currentDocument: window.current
                currentPath: window.view ? window.view.path : ""
                onFileActivated: path => window.openPath(path, false)
                onDocumentActivated: index => window.select(index)
                onChooseFolder: fileDialog.openFor("folder", backend.homePath)
                onCloseFolder: settings.projectFolder = ""
            }

            // Une seule surface : onglets, texte, recherche
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: Theme.radiusMedium
                color: window.classic ? Theme.veilColor : "transparent"

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0

                    // Onglets : plats, le × n'apparaît qu'au survol
                    ListView {
                        id: tabs

                        Layout.fillWidth: true
                        Layout.topMargin: 6
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        implicitHeight: 32
                        visible: window.classic
                        orientation: ListView.Horizontal
                        spacing: 2
                        clip: true
                        boundsBehavior: Flickable.StopAtBounds
                        model: window.views
                        currentIndex: window.current
                        onCurrentIndexChanged: if (currentIndex >= 0) positionViewAtIndex(currentIndex, ListView.Contain)

                        // Double-clic dans le vide : nouveau fichier
                        MouseArea {
                            anchors.fill: parent
                            z: -1
                            onDoubleClicked: window.newDocument()
                        }

                        delegate: Rectangle {
                            id: tab

                            required property var modelData
                            required property int index
                            readonly property bool active: index === window.current
                            readonly property bool hot: tabMouse.containsMouse || closeMouse.containsMouse

                            width: Math.min(tabRow.implicitWidth + 22, 220)
                            height: 32
                            radius: 10
                            color: active ? Theme.withAlpha(Theme.textColor, 0.09)
                                : hot ? Theme.withAlpha(Theme.textColor, 0.05) : "transparent"
                            ToolTip.visible: tabMouse.containsMouse && modelData.path !== ""
                            ToolTip.text: backend.displayPath(modelData.path)
                            ToolTip.delay: 600

                            MouseArea {
                                id: tabMouse

                                anchors.fill: parent
                                hoverEnabled: true
                                acceptedButtons: Qt.LeftButton | Qt.MiddleButton
                                onClicked: mouse => mouse.button === Qt.MiddleButton
                                    ? window.closeTab(tab.index) : window.select(tab.index)
                            }

                            Row {
                                id: tabRow

                                anchors.verticalCenter: parent.verticalCenter
                                x: 11
                                spacing: 6

                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: Math.min(implicitWidth, 160)
                                    elide: Text.ElideRight
                                    textFormat: Text.PlainText
                                    text: tab.modelData.name
                                    color: tab.active ? Theme.textColor : Theme.mutedTextColor
                                    font.pixelSize: 13
                                    font.weight: tab.active ? Font.DemiBold : Font.Normal
                                }

                                // Point si modifié, × au survol ou sur l'onglet actif
                                Item {
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: 18
                                    height: 18
                                    visible: tab.modelData.dirty || tab.active || tab.hot

                                    Rectangle {
                                        anchors.fill: parent
                                        radius: 9
                                        visible: closeMouse.containsMouse
                                        color: Theme.withAlpha(Theme.textColor, 0.14)
                                    }
                                    Text {
                                        anchors.centerIn: parent
                                        text: tab.modelData.dirty && !tab.hot ? "●" : "×"
                                        color: tab.modelData.dirty && !tab.hot ? Theme.accentTextColor : Theme.mutedTextColor
                                        font.pixelSize: tab.modelData.dirty && !tab.hot ? 9 : 15
                                    }
                                    MouseArea {
                                        id: closeMouse

                                        anchors.fill: parent
                                        hoverEnabled: true
                                        onClicked: window.closeTab(tab.index)
                                    }
                                    Accessible.name: qsTr("Fermer %1").arg(tab.modelData.name)
                                    Accessible.role: Accessible.Button
                                }
                            }
                        }
                    }

                    // Le fichier a changé sur le disque
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.margins: 8
                        visible: window.view !== null && window.view.conflict !== ""
                        implicitHeight: 40
                        radius: 12
                        color: Theme.accentSoftColor

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 6
                            spacing: 6

                            Text {
                                Layout.fillWidth: true
                                text: window.view && window.view.conflict === "deleted"
                                    ? qsTr("Ce fichier a été supprimé ou déplacé. Enregistrer le recréera.")
                                    : qsTr("Ce fichier a été modifié par une autre application.")
                                color: Theme.textColor
                                font.pixelSize: Theme.fontSmall
                                elide: Text.ElideRight
                            }
                            Tool {
                                visible: window.view !== null && window.view.conflict === "changed"
                                text: qsTr("Recharger")
                                onClicked: {
                                    const error = window.view.reload()
                                    if (error !== "")
                                        window.show(error)
                                }
                            }
                            Tool {
                                text: window.view && window.view.conflict === "changed" ? qsTr("Garder ma version") : qsTr("OK")
                                onClicked: window.view.keepMine()
                            }
                        }
                    }

                    StackLayout {
                        id: stack

                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        currentIndex: window.current
                    }
                }

                // Rechercher / remplacer : volet flottant en haut à droite
                Rectangle {
                    id: searchBar

                    anchors.top: parent.top
                    anchors.right: parent.right
                    anchors.topMargin: 44
                    anchors.rightMargin: 18
                    z: 5
                    visible: false
                    width: Math.min(440, parent.width - 36)
                    height: searchColumn.implicitHeight + 14
                    radius: 14
                    color: Theme.panelColor
                    border.color: Theme.withAlpha(Theme.textColor, 0.12)

                    ColumnLayout {
                        id: searchColumn

                        anchors.fill: parent
                        anchors.margins: 7
                        spacing: 5

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 2

                            Mini {
                                text: window.replaceMode ? "⌄" : "›"
                                Accessible.name: qsTr("Afficher le remplacement")
                                onClicked: window.replaceMode = !window.replaceMode
                            }
                            NTextField {
                                id: findField

                                Layout.fillWidth: true
                                Layout.minimumWidth: 90
                                implicitHeight: 30
                                inCard: true
                                placeholderText: qsTr("Rechercher")
                                Accessible.name: qsTr("Rechercher")
                                onAccepted: window.findNext(false)
                                onTextChanged: if (text !== "" && searchBar.visible) window.findNext(false, true)
                                Keys.onEscapePressed: window.toggleSearch(false)
                            }
                            Text {
                                Layout.leftMargin: 4
                                Layout.rightMargin: 2
                                visible: findField.text !== ""
                                text: window.matches === 0 ? "0" : String(window.matches)
                                color: window.matches === 0 ? Theme.dangerColor : Theme.mutedTextColor
                                font.pixelSize: Theme.fontSmall
                            }
                            Mini {
                                id: caseButton

                                text: qsTr("Aa")
                                checkable: true
                                on: checked
                                Accessible.name: qsTr("Respecter la casse")
                            }
                            Mini { text: "↑"; Accessible.name: qsTr("Précédent"); onClicked: window.findNext(true) }
                            Mini { text: "↓"; Accessible.name: qsTr("Suivant"); onClicked: window.findNext(false) }
                            Mini { text: qsTr("×"); Accessible.name: qsTr("Fermer la recherche"); onClicked: window.toggleSearch(false) }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            visible: window.replaceMode
                            spacing: 2

                            Item { implicitWidth: 26 }
                            NTextField {
                                id: replaceField

                                Layout.fillWidth: true
                                Layout.minimumWidth: 90
                                implicitHeight: 30
                                inCard: true
                                placeholderText: qsTr("Remplacer par")
                                Accessible.name: qsTr("Remplacer par")
                                onAccepted: window.replaceOne()
                                Keys.onEscapePressed: window.toggleSearch(false)
                            }
                            Mini { implicitWidth: 64; text: qsTr("Remplacer"); onClicked: window.replaceOne() }
                            Mini { implicitWidth: 40; text: qsTr("Tout"); Accessible.name: qsTr("Tout remplacer"); onClicked: window.replaceAll() }
                        }
                    }
                }

                // Message d'erreur ou d'information
                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 16
                    z: 6
                    visible: window.message !== ""
                    width: Math.min(messageText.implicitWidth + 44, parent.width - 32)
                    height: messageText.implicitHeight + 18
                    radius: 14
                    color: Theme.panelColor
                    border.color: Theme.withAlpha(Theme.textColor, 0.12)

                    Text {
                        id: messageText

                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.margins: 14
                        textFormat: Text.PlainText
                        text: window.message
                        color: Theme.textColor
                        font.pixelSize: Theme.fontSmall
                        wrapMode: Text.Wrap
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: window.message = ""
                    }
                }
            }
        }

        // Barre d'état : tout ce qu'on peut cliquer est du texte
        RowLayout {
            visible: window.classic
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            spacing: 14

            Status {
                clickable: window.view !== null
                text: window.view ? qsTr("Ln %1, Col %2").arg(window.view.position.line).arg(window.view.position.column) : ""
                onClicked: lineDialog.open()
            }
            Item { Layout.fillWidth: true }
            Status {
                text: !window.view ? "" : (window.view.large ? qsTr("sans coloration") + " · " : "")
                    + window.view.encoding + " · " + (window.view.crlf ? "CRLF" : "LF")
            }
            Status {
                clickable: window.view !== null
                text: window.view ? window.languageLabel(window.view.language) : ""
                onClicked: window.openPalette("languages")
            }
        }
    }
}
