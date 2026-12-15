pragma ComponentBehavior: Bound

import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiEditor

// Nashi Editor, en Calme (maquette : design/calme, l'éditeur repeint). Ni
// onglets ni barre d'état : en haut, au centre, « nom · dossier · état » ;
// le texte seul sur le papier. Les autres fichiers ouverts passent par
// Ctrl+P (ou en touchant la ligne du haut), le reste sous « menu ».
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
        settings.projectShown = true
    }

    function removeView(index) {
        const v = views[index]
        v.rememberPlace()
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
        // Pour « reprendre » l'activité : l'onglet actif en dernier, il
        // sera de nouveau devant
        const current = view ? view.path : ""
        const paths = views.map(v => v.path).filter(path => path !== "" && path !== current)
        OpenFiles.set(current !== "" ? paths.concat([current]) : paths)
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
                cmd(qsTr("Fermer ce fichier"), "Ctrl+W", () => window.closeTab(window.current), true),
                cmd(qsTr("Rechercher"), "Ctrl+F", () => window.toggleSearch(false), true),
                cmd(qsTr("Rechercher dans le projet"), qsTr("Ctrl+Maj+F"), () => Qt.callLater(() => window.openPalette("search"))),
                cmd(qsTr("Remplacer"), "Ctrl+H", () => window.toggleSearch(true), true),
                cmd(qsTr("Aller à la ligne…"), "Ctrl+G", () => lineDialog.open(), true),
                cmd(qsTr("Commenter / décommenter"), "Ctrl+/", () => window.view.toggleComment(), true),
                cmd(qsTr("Changer le langage…"), "", () => Qt.callLater(() => window.openPalette("languages")), true),
                cmd(qsTr("Le dossier à côté"), "Ctrl+B", () => settings.projectShown = !settings.projectShown),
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

    function zoom(step) {
        settings.fontSize = step === 0 ? 14 : Math.max(9, Math.min(28, settings.fontSize + step))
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
        for (const v of views)
            v.rememberPlace()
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
        // Calme : le texte seul, le dossier à côté seulement si on le demande
        property bool projectShown: false
        property bool showHidden: false
        property bool wordWrap: false
        property bool minimap: false
        property int fontSize: 14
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
            id: editorView

            wrap: settings.wordWrap
            showMinimap: settings.minimap
            onLineMenuRequested: (line, x, y) => lineMenu.show(line, x, y, editorView)
        }
    }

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
    Shortcut { sequence: "Ctrl+B"; enabled: window.shortcutsEnabled; onActivated: settings.projectShown = !settings.projectShown }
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

    // La ligne du haut : le fichier, son dossier, son état. La toucher montre
    // les fichiers ouverts et ceux du dossier (Ctrl+P).
    titleComponent: Component {
        Item {
            Text {
                anchors.centerIn: parent
                width: Math.min(implicitWidth, parent.width)
                elide: Text.ElideRight
                textFormat: Text.StyledText
                color: window.active ? Theme.subtleTextColor : Theme.withAlpha(Theme.subtleTextColor, 0.7)
                font.pixelSize: 13
                text: {
                    const v = window.view
                    if (!v)
                        return ""
                    const esc = t => t.replace(/&/g, "&amp;").replace(/</g, "&lt;")
                    const parts = ["<span style='color:" + Theme.mutedTextColor + "'>" + esc(v.name) + "</span>"]
                    if (v.path !== "")
                        parts.push(esc(backend.fileName(backend.parentFolder(v.path))))
                    parts.push(v.dirty ? qsTr("modifié") : v.path === "" ? qsTr("jamais enregistré") : qsTr("enregistré"))
                    if (window.views.length > 1)
                        parts.push(qsTr("%n ouvert(s)", "", window.views.length))
                    return parts.join(" · ")
                }
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Fichiers ouverts")

                TapHandler {
                    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad | PointerDevice.TouchScreen
                    onTapped: window.openPalette("files")
                }
                HoverHandler { cursorShape: Qt.PointingHandCursor }
            }
        }
    }

    headerItems: [
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu de Nashi Editor")
            onClicked: appMenu.visible ? appMenu.close() : appMenu.popup(menuButton, width - appMenu.width, height + 8)
        }
    ]


    // Menu de l'app (maquette : .app-menu)
    NMenu {
        id: appMenu

        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        NMenuItem { text: qsTr("Nouveau fichier"); onTriggered: window.newDocument() }
        NMenuItem { text: qsTr("Ouvrir un fichier…"); onTriggered: window.askOpen() }
        NMenuItem { text: qsTr("Ouvrir un dossier…"); onTriggered: fileDialog.openFor("folder", settings.projectFolder) }
        NMenuItem { text: qsTr("Enregistrer"); enabled: window.view !== null; onTriggered: window.save(window.view) }
        NMenuItem { text: qsTr("Enregistrer sous…"); enabled: window.view !== null; onTriggered: window.saveAs(window.view) }
        NMenuItem { text: qsTr("Fermer ce fichier"); enabled: window.view !== null; onTriggered: window.closeTab(window.current) }
        NMenuItem { text: qsTr("Fichiers ouverts…"); onTriggered: window.openPalette("files") }
        NMenuItem { text: qsTr("Chercher"); enabled: window.view !== null; onTriggered: window.toggleSearch(false) }
        NMenuItem { text: qsTr("Aller à la ligne…"); enabled: window.view !== null; onTriggered: lineDialog.open() }
        NMenuItem { text: qsTr("Palette de commandes…"); onTriggered: window.openPalette("commands") }
        NMenuItem {
            text: qsTr("Le dossier à côté")
            checkable: true
            checked: settings.projectShown
            onTriggered: settings.projectShown = !settings.projectShown
        }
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

        backend: backend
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


    // Un mot qu'on touche : pâle, l'encre au survol
    component Word: Text {
        id: word

        signal clicked()
        property bool on: false

        color: wordMouse.containsMouse || on ? Theme.textColor : Theme.mutedTextColor
        font.pixelSize: Theme.fontSmall
        Accessible.role: Accessible.Button
        Accessible.name: text
        Accessible.onPressAction: word.clicked()

        MouseArea {
            id: wordMouse

            anchors.fill: parent
            anchors.margins: -5
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: word.clicked()
        }
    }

    component Field: TextInput {
        property string hint: ""

        clip: true
        color: Theme.textColor
        selectionColor: Theme.withAlpha(Theme.accentColor, 0.35)
        selectedTextColor: Theme.textColor
        font.pixelSize: 13
        selectByMouse: true
        Accessible.name: hint

        Text {
            anchors.verticalCenter: parent.verticalCenter
            visible: parent.text === ""
            text: parent.hint
            color: Theme.subtleTextColor
            font: parent.font
        }
    }

    // Clic droit sur une ligne : « ligne N », puis ses verbes
    Popup {
        id: lineMenu

        property int line: 0
        property var words: []

        function show(line, x, y, source) {
            this.line = line
            const w = []
            const selected = window.view && window.view.editor.selectedText !== ""
            if (selected)
                w.push(qsTr("copie"), qsTr("coupe"))
            w.push(qsTr("copie la ligne"))
            if (window.view && window.view.canComment)
                w.push(qsTr("commente"))
            w.push(qsTr("colle"))
            words = w
            const at = source.mapToItem(window.contentItem, x, y)
            this.x = Math.min(at.x, window.contentItem.width - width - 8)
            this.y = Math.min(at.y, window.contentItem.height - implicitHeight - 8)
            open()
        }

        function act(word) {
            close()
            const v = window.view
            if (!v)
                return
            switch (word) {
            case qsTr("copie"): v.editor.copy(); break
            case qsTr("coupe"): v.editor.cut(); break
            case qsTr("copie la ligne"): v.copyLine(line); break
            case qsTr("commente"): v.commentLine(line); break
            case qsTr("colle"): v.editor.paste(); break
            }
            v.focusText()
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
                text: qsTr("ligne %1").arg(lineMenu.line)
                color: Theme.subtleTextColor
                font.pixelSize: Theme.fontSmall
            }

            Repeater {
                model: lineMenu.words

                delegate: NMenuItem {
                    required property string modelData

                    width: parent.width
                    text: modelData
                    onClicked: lineMenu.act(modelData)
                }
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // Le dossier du projet : caché d'habitude (Ctrl+B ou « menu »)
        ProjectPanel {
            id: project

            Layout.preferredWidth: 220
            Layout.fillHeight: true
            Layout.leftMargin: window.contentMargin
            Layout.bottomMargin: window.contentMargin
            visible: settings.projectShown && window.width > 640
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

        // Le texte, seul sur le papier
        Item {
            id: surface

            Layout.fillWidth: true
            Layout.fillHeight: true

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                // Le fichier a changé sur le disque : une phrase et deux mots
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 70
                    Layout.rightMargin: 24
                    Layout.topMargin: 10
                    visible: window.view !== null && window.view.conflict !== ""
                    spacing: 18

                    Text {
                        Layout.fillWidth: true
                        text: window.view && window.view.conflict === "deleted"
                            ? qsTr("Ce fichier a été supprimé ou déplacé. Enregistrer le recréera.")
                            : qsTr("Ce fichier a été modifié par une autre application.")
                        color: Theme.textColor
                        font.pixelSize: Theme.fontSmall
                        elide: Text.ElideRight
                    }
                    Word {
                        visible: window.view !== null && window.view.conflict === "changed"
                        text: qsTr("recharge")
                        onClicked: {
                            const error = window.view.reload()
                            if (error !== "")
                                window.show(error)
                        }
                    }
                    Word {
                        text: window.view && window.view.conflict === "changed" ? qsTr("garde ma version") : qsTr("compris")
                        onClicked: window.view.keepMine()
                    }
                }

                StackLayout {
                    id: stack

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: window.current
                }
            }

            // Où l'on est : dans le coin, sous le pointeur seulement
            Row {
                id: corner

                readonly property bool shown: (window.view !== null && window.view.hovered) || cornerHover.hovered

                anchors { right: parent.right; bottom: parent.bottom; rightMargin: 24; bottomMargin: 14 }
                spacing: 6
                z: 4
                opacity: shown && !searchBar.visible ? 1 : 0
                visible: opacity > 0
                Behavior on opacity { NumberAnimation { duration: Theme.motionNormal } }

                HoverHandler { id: cornerHover }

                Word {
                    text: window.view ? qsTr("ligne %1, col %2").arg(window.view.position.line).arg(window.view.position.column) : ""
                    onClicked: lineDialog.open()
                }
                Text { text: "·"; color: Theme.subtleTextColor; font.pixelSize: Theme.fontSmall }
                Word {
                    text: window.view ? window.languageLabel(window.view.language) : ""
                    onClicked: window.openPalette("languages")
                }
                Text {
                    text: !window.view ? "" : "· " + (window.view.large ? qsTr("sans coloration") + " · " : "")
                        + window.view.encoding + " · " + (window.view.crlf ? "CRLF" : "LF")
                    color: Theme.subtleTextColor
                    font.pixelSize: Theme.fontSmall
                }
            }

            // Chercher, remplacer : une ligne en bas, au centre
            Rectangle {
                id: searchBar

                anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 18 }
                z: 5
                visible: false
                width: Math.min(480, parent.width - 40)
                height: searchColumn.implicitHeight + 20
                radius: Theme.radiusMenu
                color: Theme.panelColor
                border.color: Theme.lineColor

                ColumnLayout {
                    id: searchColumn

                    anchors { fill: parent; leftMargin: 14; rightMargin: 14; topMargin: 10; bottomMargin: 10 }
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 14

                        Field {
                            id: findField

                            Layout.fillWidth: true
                            hint: qsTr("cherche")
                            onAccepted: window.findNext(false)
                            onTextChanged: if (text !== "" && searchBar.visible) window.findNext(false, true)
                            Keys.onEscapePressed: window.toggleSearch(false)
                            Keys.onTabPressed: if (window.replaceMode) replaceField.forceActiveFocus()
                        }
                        Text {
                            visible: findField.text !== ""
                            text: window.matches === 0 ? qsTr("rien") : String(window.matches)
                            color: window.matches === 0 ? Theme.dangerColor : Theme.subtleTextColor
                            font.pixelSize: Theme.fontSmall
                        }
                        Word {
                            id: caseButton

                            property bool checked: false
                            text: qsTr("Aa")
                            on: checked
                            Accessible.name: qsTr("Respecter la casse")
                            onClicked: checked = !checked
                        }
                        Word { text: "↑"; Accessible.name: qsTr("Précédent"); onClicked: window.findNext(true) }
                        Word { text: "↓"; Accessible.name: qsTr("Suivant"); onClicked: window.findNext(false) }
                        Word {
                            text: qsTr("remplace")
                            on: window.replaceMode
                            onClicked: window.replaceMode = !window.replaceMode
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        visible: window.replaceMode
                        spacing: 14

                        Field {
                            id: replaceField

                            Layout.fillWidth: true
                            hint: qsTr("remplace par")
                            onAccepted: window.replaceOne()
                            Keys.onEscapePressed: window.toggleSearch(false)
                        }
                        Word { text: qsTr("celle-ci"); Accessible.name: qsTr("Remplacer"); onClicked: window.replaceOne() }
                        Word { text: qsTr("toutes"); Accessible.name: qsTr("Tout remplacer"); onClicked: window.replaceAll() }
                    }
                }
            }

            // Message d'erreur ou d'information
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                anchors.bottomMargin: searchBar.visible ? searchBar.height + 28 : 18
                z: 6
                visible: window.message !== ""
                width: Math.min(messageText.implicitWidth + 44, parent.width - 32)
                height: messageText.implicitHeight + 18
                radius: Theme.radiusMenu
                color: Theme.panelColor
                border.color: Theme.lineColor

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
}
