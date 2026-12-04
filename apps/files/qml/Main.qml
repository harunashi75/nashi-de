pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs as NativeDialogs
import NashiKit
import NashiFiles

NWindow {
    id: window

    required property url initialFolder
    property string initialError: ""
    readonly property int paneCount: paneRows.count
    readonly property bool compact: compactWindow
    readonly property int sidebarWidth: compact ? 95 : 160
    property int activeIndex: 0
    property string statusText: initialError
    property bool statusIsError: initialError !== ""
    property FolderPane current: null
    onActiveIndexChanged: syncCurrentPane()

    function syncCurrentPane() {
        current = panes.itemAt(activeIndex)
    }
    readonly property var directory: current ? current.directory : null
    readonly property bool localFolder: !!directory && !directory.inTrash
    readonly property var selection: current ? current.selectedUrls : []
    readonly property bool fileShortcutsEnabled: !address.activeFocus && !search.activeFocus
        && !nameDialog.visible && !propertiesDialog.visible && !openWithDialog.visible && !trashDialog.visible && !emptyTrashDialog.visible

    title: "Nashi Files"
    iconSource: "qrc:/nashi/icons/org.nashi.Files.svg"
    glyphSource: "qrc:/qt/qml/NashiKit/icons/app-files.svg"
    width: 1080
    height: 720
    minimumWidth: 485
    minimumHeight: 450
    visible: true

    palette.window: Theme.panelColor
    palette.windowText: Theme.textColor
    palette.button: Theme.surfaceColor
    palette.buttonText: Theme.textColor
    palette.light: Theme.surfaceHoverColor
    palette.midlight: Theme.accentSoftColor
    palette.dark: Theme.borderColor

    function placeGlyph(icon) {
        const glyphs = {
            "user-home-symbolic": "home", "folder-documents-symbolic": "documents",
            "folder-pictures-symbolic": "pictures", "folder-music-symbolic": "music",
            "folder-download-symbolic": "download", "user-desktop-symbolic": "desktop",
            "folder-videos-symbolic": "videos", "user-trash-symbolic": "trash"
        }
        return glyphs[icon] ?? "drive"
    }

    // Fil d'Ariane du dossier actif : « / » puis un bouton par dossier
    readonly property var crumbs: {
        if (!localFolder)
            return []
        const parts = directory.path.split("/").filter(part => part !== "")
        return [{ name: "/", path: "/" }].concat(parts.map((part, i) =>
            ({ name: part, path: "/" + parts.slice(0, i + 1).join("/") })))
    }

    function status(message, error) {
        statusText = message
        statusIsError = error
        dismissStatus.restart()
    }

    ListModel {
        id: paneRows
    }

    Component.onCompleted: {
        paneRows.append({ startFolder: initialFolder.toString() })
        syncCurrentPane()
    }

    function setPaneCount(count) {
        const folder = directory ? directory.folder : initialFolder
        while (paneCount < count)
            paneRows.append({ startFolder: folder.toString() })
        while (paneCount > count)
            closePane(activeIndex === paneCount - 1 ? paneCount - 2 : paneCount - 1)
        syncCurrentPane()
    }

    function closePane(index) {
        if (paneCount <= 1 || index < 0 || index >= paneCount)
            return
        paneRows.remove(index)
        if (index < activeIndex)
            --activeIndex
        else if (index === activeIndex)
            activeIndex = Math.min(index, paneCount - 1)
        syncCurrentPane()
    }

    function newEntry(folder, file) {
        nameDialog.target = folder
        nameDialog.operation = file ? "file" : "folder"
        nameField.text = ""
        nameDialog.open()
    }

    function rename(url, name) {
        if (url.toString() !== "") {
            nameDialog.target = url
            nameDialog.operation = "rename"
            nameField.text = name
            nameDialog.open()
        }
    }

    function trash(urls, name) {
        if (urls.length > 0) {
            trashDialog.targets = urls
            trashDialog.itemName = name
            trashDialog.open()
        }
    }

    Timer {
        id: dismissStatus
        interval: 5500
        onTriggered: window.statusText = ""
    }

    Connections {
        target: FileActions
        function onFailed(message) { window.status(message, true) }
        function onFinished(message) { window.status(message, false) }
    }

    Shortcut { sequence: "Ctrl+L"; onActivated: { address.forceActiveFocus(); address.selectAll() } }
    Shortcut { sequence: "Ctrl+F"; onActivated: { search.forceActiveFocus(); search.selectAll() } }
    Shortcut { sequence: "Alt+Left"; onActivated: window.directory?.goBack() }
    Shortcut { sequence: "Alt+Right"; onActivated: window.directory?.goForward() }
    Shortcut { sequence: "Alt+Up"; onActivated: window.directory?.goUp() }
    Shortcut {
        sequence: "Ctrl+H"
        enabled: window.localFolder
        onActivated: window.directory.showHidden = !window.directory.showHidden
    }
    Shortcut {
        sequence: "Ctrl+Shift+N"
        enabled: window.localFolder && !FileActions.busy && window.fileShortcutsEnabled
        onActivated: window.newEntry(window.directory.folder, false)
    }
    Shortcut {
        sequences: [StandardKey.SelectAll]
        enabled: !!window.current && window.fileShortcutsEnabled
        onActivated: window.current.selectAll()
    }
    Shortcut {
        sequence: "F2"
        enabled: window.localFolder && window.selection.length === 1 && !FileActions.busy && window.fileShortcutsEnabled
        onActivated: window.rename(window.selection[0], window.current.selectedName)
    }
    Shortcut {
        sequences: ["Alt+Return", "Alt+Enter"]
        enabled: window.localFolder && window.fileShortcutsEnabled
        onActivated: propertiesDialog.show(window.selection.length > 0
            ? window.selection : [window.directory.folder])
    }
    Shortcut {
        sequence: "Delete"
        enabled: window.localFolder && window.selection.length > 0 && !FileActions.busy && window.fileShortcutsEnabled
        onActivated: window.trash(window.selection, window.current.selectedName)
    }
    Shortcut {
        sequences: [StandardKey.Copy]
        enabled: window.localFolder && window.selection.length > 0 && window.fileShortcutsEnabled
        onActivated: FileActions.copyToClipboard(window.selection, false)
    }
    Shortcut {
        sequences: [StandardKey.Cut]
        enabled: window.localFolder && window.selection.length > 0 && window.fileShortcutsEnabled
        onActivated: FileActions.copyToClipboard(window.selection, true)
    }
    Shortcut {
        sequences: [StandardKey.Paste]
        enabled: window.localFolder && FileActions.canPaste && !FileActions.busy && window.fileShortcutsEnabled
        onActivated: FileActions.paste(window.directory.folder)
    }

    headerItems: NWindowButton {
        id: folderOptions

        iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
        flat: true
        Accessible.name: "Menu de Nashi Files"
        onClicked: folderMenu.visible ? folderMenu.close() : folderMenu.popup(folderOptions, width - folderMenu.width, height + 8)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: window.contentMargin
        anchors.topMargin: WindowMetrics.ContentTopMargin
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: window.compact ? 5 : 10

            NTextField {
                id: search

                Layout.preferredWidth: window.sidebarWidth
                Layout.maximumWidth: window.sidebarWidth
                implicitHeight: 38
                leftPadding: 12
                rightPadding: 8
                placeholderText: "Rechercher…"
                Accessible.name: "Rechercher dans le dossier actif"
                text: window.directory ? window.directory.search : ""
                onTextEdited: {
                    if (window.directory)
                        window.directory.search = text
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.minimumWidth: 100
                implicitHeight: Theme.controlHeight
                radius: Theme.radiusControl
                color: Theme.surfaceColor

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 3
                    spacing: 1

                    PathButton {
                        text: "‹"
                        ToolTip.text: "Précédent"
                        enabled: !!window.directory && window.directory.canGoBack
                        onClicked: window.directory.goBack()
                    }

                    PathButton {
                        text: "›"
                        ToolTip.text: "Suivant"
                        enabled: !!window.directory && window.directory.canGoForward
                        onClicked: window.directory.goForward()
                    }

                    PathButton {
                        text: "↑"
                        ToolTip.text: "Dossier parent"
                        enabled: !!window.directory && window.directory.canGoUp
                        onClicked: window.directory.goUp()
                    }

                    NTextField {
                        id: address

                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        implicitHeight: 32
                        leftPadding: 5
                        rightPadding: 5
                        Accessible.name: "Chemin du dossier actif"
                        selectByMouse: true
                        background: null
                        text: window.directory ? window.directory.path : ""
                        color: crumbBar.visible ? "transparent" : Theme.textColor

                        ListView {
                            id: crumbBar

                            anchors.fill: parent
                            visible: !address.activeFocus && count > 0
                            orientation: ListView.Horizontal
                            boundsBehavior: Flickable.StopAtBounds
                            clip: true
                            model: window.crumbs
                            onCountChanged: Qt.callLater(positionViewAtEnd)
                            onWidthChanged: Qt.callLater(positionViewAtEnd)

                            delegate: FilesButton {
                                required property var modelData
                                required property int index

                                quiet: true
                                height: crumbBar.height
                                radius: Theme.radiusMenuItem
                                text: index > 0 ? "› " + modelData.name : modelData.name
                                onClicked: window.directory.openPath(modelData.path)
                            }

                            // Clic dans le vide : saisir un chemin
                            TapHandler {
                                onTapped: eventPoint => {
                                    if (crumbBar.indexAt(eventPoint.position.x + crumbBar.contentX, 4) < 0) {
                                        address.forceActiveFocus()
                                        address.selectAll()
                                    }
                                }
                            }
                        }

                        function restorePath() {
                            text = Qt.binding(() => window.directory ? window.directory.path : "")
                            focus = false
                        }

                        onAccepted: {
                            if (window.directory)
                                window.directory.openPath(text)
                            restorePath()
                        }
                        Keys.onEscapePressed: restorePath()
                    }

                    PathButton {
                        text: "＋"
                        ToolTip.text: "Nouveau dossier"
                        enabled: window.localFolder && !FileActions.busy
                        onClicked: window.newEntry(window.directory.folder, false)
                    }
                }
            }

            Rectangle {
                implicitWidth: viewButtons.implicitWidth + 6
                implicitHeight: Theme.controlHeight
                radius: Theme.radiusControl
                color: Theme.surfaceColor

              Row {
                id: viewButtons

                anchors.centerIn: parent
                spacing: 2

                Repeater {
                    model: 4

                    delegate: FilesButton {
                        id: layoutButton

                        required property int index

                        text: index + 1
                        implicitWidth: window.compact ? 28 : 36
                        implicitHeight: 32
                        radius: Theme.radiusMenuItem
                        quiet: true
                        selected: window.paneCount === index + 1
                        Accessible.checkable: true
                        Accessible.checked: selected
                        Accessible.name: index === 0 ? "Une vue" : (index + 1) + " vues"
                        ToolTip.text: Accessible.name
                        onClicked: window.setPaneCount(index + 1)

                        contentItem: Item {
                            Row {
                                anchors.centerIn: parent
                                spacing: window.compact ? 3 : 5

                                Item {
                                    id: gridGlyph

                                    width: window.compact ? 13 : 17
                                    height: 14
                                    anchors.verticalCenter: parent.verticalCenter
                                    readonly property color stroke: layoutButton.selected ? Theme.inkColor : Theme.textColor

                                    Rectangle {
                                        anchors.fill: parent
                                        radius: 2
                                        color: "transparent"
                                        border.color: gridGlyph.stroke
                                    }
                                    Rectangle {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        anchors.top: parent.top
                                        anchors.bottom: parent.bottom
                                        width: 1
                                        visible: layoutButton.index > 0
                                        color: gridGlyph.stroke
                                    }
                                    Rectangle {
                                        anchors.verticalCenter: parent.verticalCenter
                                        anchors.right: parent.right
                                        width: layoutButton.index === 2 ? parent.width / 2 : parent.width
                                        height: 1
                                        visible: layoutButton.index >= 2
                                        color: gridGlyph.stroke
                                    }
                                }
                            }
                        }
                    }
                }
            }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 10

            ListView {
                id: placeList

                Layout.preferredWidth: window.sidebarWidth
                Layout.maximumWidth: window.sidebarWidth
                Layout.fillHeight: true
                spacing: 4
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                model: FileActions.places

                delegate: Column {
                    id: placeRow

                    required property var modelData
                    required property int index
                    // Premier emplacement qui n'est pas un dossier personnel
                    readonly property bool systemStart: modelData.icon === "drive-harddisk-symbolic"
                        && modelData.url.toString() === "file:///"

                    width: placeList.width
                    spacing: 4

                    Text {
                        visible: placeRow.index === 0 || placeRow.systemStart
                        text: placeRow.index === 0 ? "Dossiers" : "Système"
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.fontSmall
                        font.weight: Font.DemiBold
                        leftPadding: 12
                        topPadding: placeRow.index === 0 ? 2 : 12
                        bottomPadding: 4
                    }

                    FilesButton {
                        id: place

                        width: parent.width
                        quiet: true
                        implicitHeight: Theme.controlHeight
                        text: placeRow.modelData.name
                        ToolTip.text: placeRow.modelData.name
                        ToolTip.visible: hovered && label.truncated
                        selected: !!window.directory
                            && placeRow.modelData.url.toString() === window.directory.folder.toString()
                        onClicked: window.directory?.openFolder(placeRow.modelData.url)

                        contentItem: RowLayout {
                            spacing: 8

                            NIcon {
                                Layout.leftMargin: window.compact ? 6 : 12
                                source: "qrc:/qt/qml/NashiKit/icons/place-"
                                    + window.placeGlyph(placeRow.modelData.icon) + ".svg"
                                tint: place.selected ? Theme.inkColor : Theme.accentTextColor
                                size: 18
                                horizontalPadding: 0
                                visible: !window.compact
                            }

                            Text {
                                id: label

                                Layout.fillWidth: true
                                Layout.leftMargin: window.compact ? 7 : 0
                                Layout.rightMargin: 5
                                textFormat: Text.PlainText
                                text: place.text
                                elide: Text.ElideRight
                                color: place.selected ? Theme.inkColor : Theme.textColor
                                font.pixelSize: window.compact ? 12 : 13
                            }
                        }
                    }
                }
            }

            GridLayout {
                id: folders

                Layout.fillWidth: true
                Layout.fillHeight: true
                columns: window.paneCount === 1 ? 1 : 2
                rows: window.paneCount > 2 ? 2 : 1
                uniformCellWidths: true
                uniformCellHeights: true
                columnSpacing: 8
                rowSpacing: 8

                Repeater {
                    id: panes

                    model: paneRows
                    onItemAdded: Qt.callLater(window.syncCurrentPane)
                    onItemRemoved: Qt.callLater(window.syncCurrentPane)

                    delegate: FolderPane {
                        id: pane

                        required property int index
                        required property string startFolder
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.column: window.paneCount === 3 ? (index === 0 ? 0 : 1) : index % folders.columns
                        Layout.row: window.paneCount === 3 ? Math.max(0, index - 1) : Math.floor(index / folders.columns)
                        Layout.rowSpan: window.paneCount === 3 && index === 0 ? 2 : 1
                        initialFolder: startFolder
                        activePane: index === window.activeIndex
                        canClose: window.paneCount > 1
                        compact: window.compact

                        onActivated: window.activeIndex = index
                        onCloseRequested: window.closePane(index)
                        onError: message => window.status(message, true)
                        onBackgroundContextRequested: (x, y) => {
                            backgroundMenu.folder = directory.folder
                            backgroundMenu.inTrash = directory.inTrash
                            backgroundMenu.popup(pane, x, y)
                        }
                        onContextRequested: (file, name, isDirectory, urls, x, y) => {
                            itemMenu.target = file
                            itemMenu.itemName = name
                            itemMenu.isDirectory = isDirectory
                            itemMenu.targets = urls
                            itemMenu.source = directory
                            itemMenu.popup(pane, x, y)
                        }
                    }
                }
            }
        }

        // Ligne d'état sous les vues (maquette : <small> de .files-main)
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: window.sidebarWidth + 10

            Text {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                text: FileActions.transferLabel !== ""
                    ? FileActions.transferLabel + (FileActions.transferPercent < 0 ? "" : " " + FileActions.transferPercent + " %")
                    : FileActions.busy ? "Opération en cours…"
                    : window.statusText !== "" ? window.statusText
                    : "Explorateur local · " + (window.paneCount === 1 ? "1 vue" : window.paneCount + " vues")
                        + (window.localFolder && window.directory.showHidden ? " · fichiers cachés visibles" : "")
                color: !FileActions.busy && window.statusIsError && window.statusText !== ""
                    ? Theme.dangerColor : Theme.mutedTextColor
                font.pixelSize: 12
                elide: Text.ElideRight
            }

            ProgressBar {
                visible: FileActions.transferLabel !== ""
                Layout.preferredWidth: window.compact ? 70 : 130
                from: 0
                to: 100
                value: Math.max(0, FileActions.transferPercent)
                indeterminate: FileActions.transferPercent < 0
                Accessible.name: FileActions.transferLabel
            }

            FilesButton {
                visible: FileActions.transferLabel !== ""
                enabled: FileActions.transferCancellable
                implicitHeight: 28
                text: "Annuler"
                onClicked: FileActions.cancelTransfer()
            }
        }
    }

    component PathButton: FilesButton {
        quiet: true
        implicitWidth: window.compact ? 24 : 30
        implicitHeight: 31
        Accessible.name: ToolTip.text
    }

    // Menus de la maquette (.app-menu) : panneau arrondi, entrées
    // transparentes aux coins arrondis, surlignées par la surface
    component FileMenu: NMenu {}

    component FileMenuItem: NMenuItem {}

    component FileMenuSeparator: MenuSeparator {
        topPadding: 4
        bottomPadding: 4
        leftPadding: 10
        rightPadding: 10
        contentItem: Rectangle {
            implicitHeight: 1
            color: Theme.borderColor
        }
    }

    FileMenu {
        id: folderMenu

        // Un appui sur le bouton ne ferme pas : son clic s'en charge
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        FileMenuItem {
            text: "Ajouter une vue"
            enabled: window.paneCount < 4
            onTriggered: window.setPaneCount(window.paneCount + 1)
        }
        FileMenuItem {
            text: "Vue unique"
            enabled: window.paneCount > 1
            onTriggered: window.setPaneCount(1)
        }
        FileMenuSeparator {}
        FileMenuItem {
            text: "Nouveau dossier"
            enabled: window.localFolder && !FileActions.busy
            onTriggered: window.newEntry(window.directory.folder, false)
        }
        FileMenuItem {
            text: "Ouvrir un dossier…"
            enabled: !!window.directory
            onTriggered: {
                openFolderDialog.currentFolder = window.localFolder ? window.directory.folder : FileActions.home
                openFolderDialog.open()
            }
        }
        FileMenuItem {
            text: "Actualiser"
            onTriggered: {
                for (let i = 0; i < window.paneCount; ++i)
                    panes.itemAt(i)?.directory.reload()
            }
        }
        FileMenuSeparator {}
        FileMenuItem {
            text: "Coller"
            enabled: window.localFolder && FileActions.canPaste && !FileActions.busy
            onTriggered: FileActions.paste(window.directory.folder)
        }
        FileMenuItem {
            text: "Afficher les fichiers cachés"
            checkable: true
            enabled: window.localFolder
            checked: window.localFolder && window.directory.showHidden
            onTriggered: window.directory.showHidden = checked
        }
        FileMenuItem {
            text: "Afficher les miniatures"
            checkable: true
            enabled: !!window.current
            checked: !!window.current && window.current.showPreviews
            onTriggered: window.current.showPreviews = checked
        }
        FileMenuItem {
            text: "Ouvrir dans Nashi Terminal"
            enabled: window.localFolder
            onTriggered: FileActions.openTerminal(window.directory.folder)
        }
        FileMenuItem {
            text: "Vider la corbeille…"
            visible: !!window.directory && window.directory.inTrash
            enabled: !FileActions.busy
            onTriggered: emptyTrashDialog.open()
        }
    }

    FileMenu {
        id: backgroundMenu

        property url folder
        property bool inTrash

        FileMenuItem {
            text: "Nouveau fichier…"
            visible: !backgroundMenu.inTrash
            enabled: !FileActions.busy
            onTriggered: window.newEntry(backgroundMenu.folder, true)
        }
        FileMenuItem {
            text: "Nouveau dossier…"
            visible: !backgroundMenu.inTrash
            enabled: !FileActions.busy
            onTriggered: window.newEntry(backgroundMenu.folder, false)
        }
        FileMenuItem {
            text: "Coller"
            visible: !backgroundMenu.inTrash
            enabled: FileActions.canPaste && !FileActions.busy
            onTriggered: FileActions.paste(backgroundMenu.folder)
        }
        FileMenuItem {
            text: "Ouvrir dans Nashi Terminal"
            visible: !backgroundMenu.inTrash
            onTriggered: FileActions.openTerminal(backgroundMenu.folder)
        }
        FileMenuItem {
            text: "Propriétés…"
            visible: !backgroundMenu.inTrash
            onTriggered: propertiesDialog.show([backgroundMenu.folder])
        }
        FileMenuItem {
            text: "Vider la corbeille…"
            visible: backgroundMenu.inTrash
            enabled: !FileActions.busy
            onTriggered: emptyTrashDialog.open()
        }
    }

    FileMenu {
        id: itemMenu

        property url target
        property var targets: []
        property string itemName
        property bool isDirectory
        property DirectoryModel source
        readonly property bool inTrash: !!source && source.inTrash
        readonly property bool atTrashRoot: inTrash && source.folder.toString() === FileActions.trashUrl.toString()

        FileMenuItem {
            text: "Ouvrir"
            enabled: itemMenu.targets.length === 1
            onTriggered: {
                if (itemMenu.isDirectory)
                    itemMenu.source?.openFolder(itemMenu.target)
                else
                    FileActions.openFile(itemMenu.target)
            }
        }
        FileMenuItem {
            text: "Ouvrir avec…"
            visible: !itemMenu.isDirectory
            enabled: itemMenu.targets.length === 1
            onTriggered: openWithDialog.show(itemMenu.target, itemMenu.itemName)
        }
        FileMenuItem {
            text: "Ouvrir dans Nashi Terminal"
            visible: itemMenu.isDirectory && !itemMenu.inTrash
            enabled: itemMenu.targets.length === 1
            onTriggered: FileActions.openTerminal(itemMenu.target)
        }
        FileMenuItem {
            text: "Copier"
            visible: !itemMenu.inTrash
            onTriggered: FileActions.copyToClipboard(itemMenu.targets, false)
        }
        FileMenuItem {
            text: "Couper"
            visible: !itemMenu.inTrash
            onTriggered: FileActions.copyToClipboard(itemMenu.targets, true)
        }
        FileMenuItem {
            text: "Renommer…"
            visible: !itemMenu.inTrash
            enabled: !FileActions.busy && itemMenu.targets.length === 1
            onTriggered: window.rename(itemMenu.target, itemMenu.itemName)
        }
        FileMenuSeparator { visible: !itemMenu.inTrash }
        FileMenuItem {
            text: "Mettre à la corbeille…"
            visible: !itemMenu.inTrash
            enabled: !FileActions.busy
            onTriggered: window.trash(itemMenu.targets, itemMenu.itemName)
        }
        FileMenuItem {
            text: "Restaurer"
            visible: itemMenu.atTrashRoot
            enabled: !FileActions.busy
            onTriggered: FileActions.restore(itemMenu.targets)
        }
        FileMenuSeparator { visible: !itemMenu.inTrash }
        FileMenuItem {
            text: "Propriétés…"
            visible: !itemMenu.inTrash
            onTriggered: propertiesDialog.show(itemMenu.targets)
        }
    }

    NativeDialogs.FolderDialog {
        id: openFolderDialog

        title: "Ouvrir un dossier"
        onAccepted: window.directory?.openFolder(selectedFolder)
    }

    OpenWithDialog {
        id: openWithDialog
    }

    PropertiesDialog {
        id: propertiesDialog
    }

    NDialog {
        id: nameDialog

        property string operation: "folder"
        property url target

        anchors.centerIn: parent
        width: Math.min(parent.width - 28, 385)
        modal: true
        title: operation === "rename" ? "Renommer" : operation === "file" ? "Nouveau fichier" : "Nouveau dossier"
        standardButtons: Dialog.Ok | Dialog.Cancel
        onOpened: {
            nameField.forceActiveFocus()
            nameField.selectAll()
        }
        onAccepted: {
            if (operation === "rename")
                FileActions.rename(target, nameField.text)
            else if (operation === "file")
                FileActions.createFile(target, nameField.text)
            else
                FileActions.createFolder(target, nameField.text)
        }
        contentItem: NTextField {
            id: nameField

            placeholderText: "Nom"
            Accessible.name: placeholderText
            onAccepted: nameDialog.accept()
        }
    }

    NDialog {
        id: trashDialog

        property var targets: []
        property string itemName

        anchors.centerIn: parent
        width: Math.min(parent.width - 28, 385)
        modal: true
        title: "Mettre à la corbeille"
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: FileActions.trash(targets)
        contentItem: Text {
            textFormat: Text.PlainText
            text: trashDialog.targets.length === 1
                ? "Déplacer « " + trashDialog.itemName + " » vers la corbeille ?"
                : "Déplacer " + trashDialog.targets.length + " éléments vers la corbeille ?"
            color: Theme.textColor
            wrapMode: Text.WordWrap
        }
    }

    NDialog {
        id: emptyTrashDialog

        anchors.centerIn: parent
        width: Math.min(parent.width - 28, 385)
        modal: true
        title: "Vider la corbeille"
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: FileActions.emptyTrash()
        contentItem: Text {
            text: "Supprimer définitivement tous les éléments de la corbeille ?"
            color: Theme.textColor
            wrapMode: Text.WordWrap
        }
    }
}
