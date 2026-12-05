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
    readonly property bool shortcutsEnabled: !fileDialog.visible && !saveDialog.visible && !lineDialog.visible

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
        createView({ untitledName: untitledCount === 1 ? "sans-titre.txt" : "sans-titre-" + untitledCount + ".txt" })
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

    function toggleSearch(replace) {
        if (searchBar.visible && !replace) {
            searchBar.visible = false
            if (view)
                view.focusText()
            return
        }
        searchBar.visible = true
        if (view && view.editor.selectedText !== "" && !/[\n\u2029]/.test(view.editor.selectedText))
            findField.text = view.editor.selectedText
        if (replace) {
            replaceField.forceActiveFocus()
        } else {
            findField.forceActiveFocus()
            findField.selectAll()
        }
    }

    function findNext(backward) {
        if (!view || findField.text === "")
            return
        const edit = view.editor
        const from = backward ? edit.selectionStart : edit.selectionEnd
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
        show(count === 0 ? "Aucune occurrence." : count === 1 ? "1 occurrence remplacée." : count + " occurrences remplacées.")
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

        EditorView {}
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

    headerItems: NWindowButton {
        id: menuButton

        iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
        flat: true
        Accessible.name: "Menu de Nashi Editor"
        onClicked: appMenu.visible ? appMenu.close() : appMenu.popup(menuButton, width - appMenu.width, height + 8)
    }

    // Menu de l'app (maquette : .app-menu)
    NMenu {
        id: appMenu

        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        NMenuItem { text: "＋ Nouveau fichier"; onTriggered: window.newDocument() }
        NMenuItem { text: "Ouvrir un fichier…"; onTriggered: window.askOpen() }
        NMenuItem { text: "Ouvrir un dossier…"; onTriggered: fileDialog.openFor("folder", settings.projectFolder) }
        NMenuItem { text: "Enregistrer"; enabled: window.view !== null; onTriggered: window.save(window.view) }
        NMenuItem { text: "Enregistrer sous…"; enabled: window.view !== null; onTriggered: window.saveAs(window.view) }
        NMenuItem { text: "Rechercher / remplacer"; onTriggered: window.toggleSearch(false) }
        NMenuItem { text: "Aller à la ligne…"; onTriggered: lineDialog.open() }
        NMenuItem {
            text: "Explorateur de projet"
            checkable: true
            checked: settings.projectVisible
            onTriggered: settings.projectVisible = !settings.projectVisible
        }
        NMenuItem {
            text: "Fichiers cachés"
            checkable: true
            checked: settings.showHidden
            onTriggered: settings.showHidden = !settings.showHidden
        }
        NMenuItem { text: "Fermer l'onglet"; enabled: window.view !== null; onTriggered: window.closeTab(window.current) }

        // Raccourcis (maquette : .app-menu small)
        Text {
            leftPadding: 12
            topPadding: 6
            bottomPadding: 4
            text: "Ctrl+S · Enregistrer\nCtrl+F · Rechercher\nCtrl+N · Nouveau\nCtrl+G · Aller à la ligne\nCtrl+B · Explorateur"
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontCaption
            lineHeight: 1.3
        }
    }

    EditorFileDialog {
        id: fileDialog

        backend: backend
        anchors.centerIn: Overlay.overlay
        width: Math.min(720, window.width - 40)
        height: Math.min(540, window.height - 40)
        showHidden: settings.showHidden
        onShowHiddenChanged: settings.showHidden = showHidden

        onChosen: path => {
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
        title: "Enregistrer les modifications ?"

        contentItem: Text {
            textFormat: Text.PlainText
            text: window.afterDecision
                ? "« " + window.afterDecision.view.name + " » a des modifications qui ne sont pas enregistrées."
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
                    text: "Annuler"
                    onClicked: {
                        window.afterDecision = null
                        saveDialog.close()
                    }
                }
                NButton {
                    text: "Ne pas enregistrer"
                    onClicked: {
                        const pending = window.afterDecision
                        window.afterDecision = null
                        saveDialog.close()
                        pending.then()
                    }
                }
                NButton {
                    primary: true
                    text: "Enregistrer"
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
        title: "Aller à la ligne"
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
            placeholderText: window.view ? "1 à " + window.view.editor.lineCount : ""
            Accessible.name: "Numéro de ligne"
            onAccepted: lineDialog.accept()
        }
    }

    component Tool: NButton {
        implicitHeight: 34
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: window.contentMargin
        anchors.topMargin: WindowMetrics.ContentTopMargin
        spacing: 8

        // Barre d'outils (maquette : .ed-tools)
        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Tool {
                text: "▤ Projet"
                Accessible.name: "Explorateur de projet"
                onClicked: settings.projectVisible = !settings.projectVisible
            }
            Tool { text: "＋ Nouveau"; onClicked: window.newDocument() }
            Tool { text: "Ouvrir"; onClicked: window.askOpen() }
            Tool {
                text: "Enregistrer"
                primary: true
                enabled: window.view !== null
                onClicked: window.save(window.view)
            }
            Tool {
                text: "⌕"
                Accessible.name: "Rechercher"
                onClicked: window.toggleSearch(false)
            }
            Item { Layout.fillWidth: true }
            NComboBox {
                id: languageBox

                Layout.preferredWidth: 150
                implicitHeight: 34
                model: backend.languages
                currentIndex: window.view ? Math.max(0, backend.languages.indexOf(window.view.language)) : 0
                enabled: window.view !== null
                Accessible.name: "Langage"
                onActivated: index => {
                    if (window.view)
                        window.view.language = backend.languages[index]
                }
            }
        }

        // Onglets (maquette : .ed-tabs)
        ListView {
            id: tabs

            Layout.fillWidth: true
            implicitHeight: 34
            orientation: ListView.Horizontal
            spacing: 6
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: window.views
            currentIndex: window.current

            delegate: Rectangle {
                id: tab

                required property var modelData
                required property int index
                readonly property bool active: index === window.current

                width: tabRow.implicitWidth + 16
                height: 34
                radius: 15
                color: active ? Theme.accentColor
                    : tabMouse.containsMouse ? Theme.surfaceHoverColor : Theme.surfaceColor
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
                    x: 12
                    spacing: 4

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        textFormat: Text.PlainText
                        text: (tab.modelData.dirty ? "● " : "") + tab.modelData.name
                        color: tab.active ? Theme.inkColor : Theme.textColor
                        font.pixelSize: 12
                        font.weight: tab.active ? Font.DemiBold : Font.Normal
                    }
                    ToolButton {
                        anchors.verticalCenter: parent.verticalCenter
                        implicitWidth: 24
                        implicitHeight: 24
                        text: "×"
                        Accessible.name: "Fermer " + tab.modelData.name
                        onClicked: window.closeTab(tab.index)
                        contentItem: Text {
                            text: "×"
                            color: tab.active ? Theme.inkColor : Theme.mutedTextColor
                            font.pixelSize: 15
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        background: Rectangle {
                            radius: 12
                            color: parent.hovered ? Theme.withAlpha(tab.active ? Theme.inkColor : Theme.textColor, 0.12) : "transparent"
                        }
                    }
                }
            }
        }

        // Rechercher / remplacer (maquette : .ed-search)
        RowLayout {
            id: searchBar

            Layout.fillWidth: true
            visible: false
            spacing: 5

            NTextField {
                id: findField

                Layout.fillWidth: true
                Layout.minimumWidth: 90
                implicitHeight: 34
                placeholderText: "Rechercher…"
                Accessible.name: "Rechercher"
                onAccepted: window.findNext(false)
                Keys.onEscapePressed: window.toggleSearch(false)
            }
            NTextField {
                id: replaceField

                Layout.fillWidth: true
                Layout.minimumWidth: 90
                implicitHeight: 34
                placeholderText: "Remplacer par…"
                Accessible.name: "Remplacer par"
                onAccepted: window.replaceOne()
                Keys.onEscapePressed: window.toggleSearch(false)
            }
            Text {
                visible: findField.text !== ""
                text: window.matches === 0 ? "Aucun résultat" : window.matches + (window.matches === 1 ? " résultat" : " résultats")
                color: window.matches === 0 ? Theme.dangerColor : Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }
            Tool {
                id: caseButton

                property bool checked: false

                text: "Aa"
                primary: checked
                Accessible.name: "Respecter la casse"
                onClicked: checked = !checked
            }
            Tool { text: "↑"; Accessible.name: "Précédent"; onClicked: window.findNext(true) }
            Tool { text: "Suivant"; onClicked: window.findNext(false) }
            Tool { text: "Remplacer"; onClicked: window.replaceOne() }
            Tool { text: "Tout"; Accessible.name: "Tout remplacer"; onClicked: window.replaceAll() }
            Tool { text: "×"; Accessible.name: "Fermer la recherche"; onClicked: window.toggleSearch(false) }
        }

        // Message d'erreur ou d'information
        Rectangle {
            Layout.fillWidth: true
            visible: window.message !== ""
            implicitHeight: messageText.implicitHeight + 18
            radius: 15
            color: Theme.surfaceColor

            Text {
                id: messageText

                anchors.left: parent.left
                anchors.right: closeMessage.left
                anchors.verticalCenter: parent.verticalCenter
                anchors.leftMargin: 14
                textFormat: Text.PlainText
                text: window.message
                color: Theme.textColor
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.Wrap
            }
            ToolButton {
                id: closeMessage

                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.rightMargin: 6
                text: "×"
                Accessible.name: "Fermer le message"
                onClicked: window.message = ""
                contentItem: Text { text: "×"; color: Theme.mutedTextColor; font.pixelSize: 15; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                background: Item {}
            }
        }

        // Explorateur et éditeur (maquette : .ed-work)
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8

            ProjectPanel {
                id: project

                Layout.preferredWidth: 210
                Layout.fillHeight: true
                visible: settings.projectVisible && window.width > 640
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

            // Maquette : .ed-core
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 7

                // Chemin du fichier (maquette : .ed-path)
                Text {
                    Layout.fillWidth: true
                    Layout.leftMargin: 8
                    textFormat: Text.PlainText
                    elide: Text.ElideLeft
                    text: !window.view ? ""
                        : window.view.path !== "" ? backend.displayPath(window.view.path)
                        : "Nouveau document, pas encore enregistré"
                    color: Theme.mutedTextColor
                    font.pixelSize: Theme.fontSmall
                }

                // Le fichier a changé sur le disque
                Rectangle {
                    Layout.fillWidth: true
                    visible: window.view !== null && window.view.conflict !== ""
                    implicitHeight: 50
                    radius: 15
                    color: Theme.accentSoftColor

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 14
                        anchors.rightMargin: 8
                        spacing: 6

                        Text {
                            Layout.fillWidth: true
                            text: window.view && window.view.conflict === "deleted"
                                ? "Ce fichier a été supprimé ou déplacé. Enregistrer le recréera."
                                : "Ce fichier a été modifié par une autre application."
                            color: Theme.textColor
                            font.pixelSize: Theme.fontSmall
                            wrapMode: Text.Wrap
                        }
                        Tool {
                            visible: window.view !== null && window.view.conflict === "changed"
                            text: "Recharger"
                            onClicked: {
                                const error = window.view.reload()
                                if (error !== "")
                                    window.show(error)
                            }
                        }
                        Tool {
                            text: window.view && window.view.conflict === "changed" ? "Garder ma version" : "OK"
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

                // Barre d'état (maquette : .ed-status)
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 7
                    Layout.rightMargin: 7
                    spacing: 12

                    Text {
                        text: window.view ? "Ln " + window.view.position.line + ", Col " + window.view.position.column : ""
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.fontCaption
                    }
                    Item { Layout.fillWidth: true }
                    Text {
                        text: !window.view ? ""
                            : window.view.language + " · " + window.view.editor.length.toLocaleString(Qt.locale(), "f", 0)
                                + " caractères" + (window.view.large ? " · sans coloration" : "")
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.fontCaption
                    }
                    Item { Layout.fillWidth: true }
                    Text {
                        text: !window.view ? ""
                            : (window.view.dirty ? "Modifié" : window.view.path !== "" ? "Enregistré" : "Brouillon")
                                + " · " + window.view.encoding + (window.view.crlf ? " · CRLF" : " · LF")
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.fontCaption
                    }
                }
            }
        }
    }
}
