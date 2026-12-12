pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiFiles

NWindow {
    id: window

    required property url initialFolder
    property string initialError: ""
    readonly property int paneCount: paneRows.count
    readonly property bool compact: compactWindow
    readonly property int sidebarWidth: compact ? 44 : 56
    property int activeIndex: 0
    // Les volets et la barre d'outils plutôt que les constellations
    property bool classic: false
    property string statusText: initialError
    property bool statusIsError: initialError !== ""
    property FolderPane current: null
    property FolderPane mountPane: null
    property url mountFrom
    onActiveIndexChanged: syncCurrentPane()

    function syncCurrentPane() {
        current = panes.itemAt(activeIndex)
    }
    readonly property var directory: current ? current.directory : null
    readonly property bool localFolder: !!directory && directory.local
    readonly property bool fileFolder: !!directory && !directory.inTrash
    readonly property var selection: current ? current.selectedUrls : []
    readonly property bool fileShortcutsEnabled: !toolbar.editing
        && !nameDialog.visible && !propertiesDialog.visible && !openWithDialog.visible && !trashDialog.visible
        && !emptyTrashDialog.visible && !deleteDialog.visible && !networkDialog.visible && !transfersDialog.visible
        && !conflictDialog.visible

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
        if (!classic && message !== "")
            orbit.say(message)
        statusText = message
        statusIsError = error
        dismissStatus.restart()
    }

    function showPlaceMenu(place, x, y) {
        volumeMenu.url = place.url
        volumeMenu.isTrash = place.url.toString() === FileActions.trashUrl.toString()
        volumeMenu.udi = place.udi || ""
        volumeMenu.mounted = !place.udi || place.mounted
        volumeMenu.canEject = !!place.udi && place.ejectMethod !== ""
        volumeMenu.popup(window.contentItem, x, y)
    }

    function mountDevice(udi) {
        mountPane = current
        mountFrom = current ? current.directory.folder : initialFolder
        FileActions.manageDevice(udi, FileActions.MountDevice)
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

    function openInNewPane(folder) {
        paneRows.append({ startFolder: folder.toString() })
        activeIndex = paneCount - 1
        Qt.callLater(syncCurrentPane)
    }

    function reloadPanes() {
        for (let i = 0; i < paneCount; ++i)
            panes.itemAt(i)?.directory.reload()
    }

    function chooseFolder() {
        openFolderDialog.openFor("folder", localFolder
            ? decodeURIComponent(directory.folder.toString().replace("file://", "")) : FileActions.home)
    }

    function askServer() {
        networkDialog.open()
    }

    function askEmptyTrash() {
        emptyTrashDialog.open()
    }

    function showProperties(urls) {
        propertiesDialog.show(urls)
    }

    function openWith(url, name) {
        openWithDialog.show(url, name)
    }

    function showTransfers() {
        transfersDialog.open()
    }

    function confirmDelete(urls, name) {
        if (urls.length > 0) {
            deleteDialog.targets = urls
            deleteDialog.itemName = name
            deleteDialog.open()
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
        function onDeviceMounted(folder) {
            if (window.mountPane && window.mountPane.directory.folder === window.mountFrom)
                window.mountPane.directory.openFolder(folder)
            window.mountPane = null
        }
    }

    Shortcut { sequence: "Ctrl+L"; onActivated: window.classic ? toolbar.focusAddress() : orbit.focusAsk() }
    Shortcut { sequence: "Ctrl+F"; onActivated: window.classic ? toolbar.focusSearch() : orbit.focusAsk() }
    function chooseSort(column, descending) {
        folderMenu.close()
        current?.setSort(column, descending)
    }

    function setViewMode(mode) {
        folderMenu.close()
        current?.setViewMode(mode)
    }

    // delta 0 : zoom par défaut
    function zoomBy(delta) {
        if (current)
            current.zoom = delta === 0 ? 1 : Math.max(0.75, Math.min(2, current.zoom + delta))
    }

    Shortcut { sequences: [StandardKey.ZoomIn]; enabled: window.fileShortcutsEnabled; onActivated: window.zoomBy(0.25) }
    Shortcut { sequences: [StandardKey.ZoomOut]; enabled: window.fileShortcutsEnabled; onActivated: window.zoomBy(-0.25) }
    Shortcut { sequence: "Ctrl+0"; enabled: window.fileShortcutsEnabled; onActivated: window.zoomBy(0) }
    Shortcut { sequence: "Alt+Left"; onActivated: window.directory?.goBack() }
    Shortcut { sequence: "Alt+Right"; onActivated: window.directory?.goForward() }
    Shortcut { sequence: "Alt+Up"; onActivated: window.directory?.goUp() }
    Shortcut {
        sequence: "Ctrl+H"
        enabled: window.fileFolder
        onActivated: window.directory.showHidden = !window.directory.showHidden
    }
    Shortcut {
        sequence: "Ctrl+Shift+N"
        enabled: window.fileFolder && !FileActions.busy && window.fileShortcutsEnabled
        onActivated: window.newEntry(window.directory.folder, false)
    }
    Shortcut {
        sequences: [StandardKey.SelectAll]
        enabled: !!window.current && window.fileShortcutsEnabled
        onActivated: window.current.selectAll()
    }
    Shortcut {
        sequence: "F2"
        enabled: window.fileFolder && window.selection.length === 1 && !FileActions.busy && window.fileShortcutsEnabled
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
        sequence: "Shift+Delete"
        enabled: window.selection.length > 0 && !FileActions.busy && window.fileShortcutsEnabled
        onActivated: window.confirmDelete(window.selection, window.current.selectedName)
    }
    Shortcut {
        sequences: [StandardKey.Undo]
        enabled: FileActions.canUndo && window.fileShortcutsEnabled
        onActivated: FileActions.undo()
    }
    Shortcut {
        sequences: [StandardKey.Copy]
        enabled: window.fileFolder && window.selection.length > 0 && window.fileShortcutsEnabled
        onActivated: FileActions.copyToClipboard(window.selection, false)
    }
    Shortcut {
        sequence: "Ctrl+X"
        enabled: window.fileFolder && window.selection.length > 0 && window.fileShortcutsEnabled
        onActivated: FileActions.copyToClipboard(window.selection, true)
    }
    Shortcut {
        sequences: [StandardKey.Paste]
        enabled: window.fileFolder && FileActions.canPaste && FileActions.canStartTransfer && window.fileShortcutsEnabled
        onActivated: FileActions.paste(window.directory.folder)
    }

    headerItems: [
        NViewButton {
            classic: window.classic
            onClicked: {
                if (window.directory)
                    window.directory.search = ""
                window.classic = !window.classic
            }
        },
        NWindowButton {
            id: folderOptions

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu de Nashi Files")
            onClicked: folderMenu.visible ? folderMenu.close() : folderMenu.popup(folderOptions, width - folderMenu.width, height + 8)
        }
    ]

    OrbitView {
        id: orbit

        anchors.fill: parent
        visible: !window.classic
        host: window
        onItemMenu: (file, name, isDirectory, x, y) => {
            itemMenu.target = file
            itemMenu.itemName = name
            itemMenu.isDirectory = isDirectory
            itemMenu.targets = [file]
            itemMenu.source = window.directory
            itemMenu.popup(orbit, x, y)
        }
        onBackgroundMenu: (x, y) => {
            backgroundMenu.folder = window.directory.folder
            backgroundMenu.inTrash = window.directory.inTrash
            backgroundMenu.local = window.directory.local
            backgroundMenu.popup(orbit, x, y)
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: window.contentMargin
        anchors.topMargin: WindowMetrics.ContentTopMargin
        spacing: 10
        visible: window.classic

        Toolbar {
            id: toolbar

            Layout.fillWidth: true
            host: window
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 10

            PlaceList {
                Layout.preferredWidth: window.sidebarWidth
                Layout.maximumWidth: window.sidebarWidth
                Layout.fillHeight: true
                host: window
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
                            backgroundMenu.local = directory.local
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
        StatusBar {
            Layout.fillWidth: true
            Layout.leftMargin: window.sidebarWidth + 10
            host: window
        }
    }




    VolumeMenu {
        id: volumeMenu

        host: window
    }

    FolderMenu {
        id: folderMenu

        host: window
    }


    BackgroundMenu {
        id: backgroundMenu

        host: window
    }

    ItemMenu {
        id: itemMenu

        host: window
    }

    NFileDialog {
        id: openFolderDialog

        title: qsTr("Ouvrir un dossier")
        onChosenUrls: urls => window.directory?.openFolder(urls[0])
    }

    NDialog {
        id: networkDialog

        anchors.centerIn: parent
        width: Math.min(parent.width - 28, 450)
        modal: true
        title: qsTr("Se connecter à un serveur")
        standardButtons: Dialog.Open | Dialog.Cancel
        onOpened: serverField.forceActiveFocus()
        onAccepted: {
            const location = serverField.text.trim()
            serverField.clear()
            if (/^(smb|sftp):\/\//i.test(location))
                window.directory?.openPath(location)
            else
                window.status(qsTr("Saisissez une adresse qui commence par smb:// ou sftp://."), true)
        }
        contentItem: NTextField {
            id: serverField

            placeholderText: "smb://serveur/partage"
            Accessible.name: qsTr("Adresse SMB ou SFTP")
            onAccepted: networkDialog.accept()
        }
    }

    NDialog {
        id: transfersDialog

        anchors.centerIn: parent
        width: Math.min(parent.width - 28, 540)
        modal: true
        title: qsTr("Transferts en cours")
        standardButtons: Dialog.Close
        Connections {
            target: FileActions
            function onTransfersChanged() {
                if (FileActions.transfers.length === 0)
                    transfersDialog.close()
            }
        }
        contentItem: ListView {
            id: transferList

            implicitHeight: Math.min(contentHeight, 220)
            clip: true
            spacing: 8
            model: FileActions.transfers.length
            ScrollBar.vertical: ScrollBar {}
            delegate: RowLayout {
                id: transferRow

                required property int index
                readonly property var transfer: FileActions.transfers[index]
                width: transferList.width
                spacing: 8

                ColumnLayout {
                    Layout.fillWidth: true
                    Text {
                        Layout.fillWidth: true
                        text: transferRow.transfer?.label ?? ""
                        textFormat: Text.PlainText
                        color: Theme.textColor
                        elide: Text.ElideMiddle
                    }
                    ProgressBar {
                        Layout.fillWidth: true
                        to: 100
                        value: Math.max(0, transferRow.transfer?.percent ?? 0)
                        indeterminate: (transferRow.transfer?.percent ?? -1) < 0
                        Accessible.name: transferRow.transfer?.label ?? ""
                    }
                }
                FilesButton {
                    text: qsTr("Annuler")
                    enabled: transferRow.transfer?.cancellable ?? false
                    Accessible.name: qsTr("Annuler %1").arg(transferRow.transfer?.label ?? "")
                    onClicked: FileActions.cancelTransfer(transferRow.transfer.id)
                }
            }
        }
    }

    OpenWithDialog {
        id: openWithDialog
    }

    PropertiesDialog {
        id: propertiesDialog
    }

    ConflictDialog {
        id: conflictDialog
    }

    NDialog {
        id: nameDialog

        property string operation: "folder"
        property url target

        anchors.centerIn: parent
        width: Math.min(parent.width - 28, 385)
        modal: true
        title: operation === "rename" ? qsTr("Renommer") : operation === "file" ? qsTr("Nouveau fichier") : qsTr("Nouveau dossier")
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

            placeholderText: qsTr("Nom")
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
        title: qsTr("Mettre à la corbeille")
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: FileActions.trash(targets)
        contentItem: Text {
            textFormat: Text.PlainText
            text: trashDialog.targets.length === 1
                ? qsTr("Déplacer « %1 » vers la corbeille ?").arg(trashDialog.itemName)
                : qsTr("Déplacer %n élément(s) vers la corbeille ?", "", trashDialog.targets.length)
            color: Theme.textColor
            wrapMode: Text.WordWrap
        }
    }

    NDialog {
        id: deleteDialog

        property var targets: []
        property string itemName

        anchors.centerIn: parent
        width: Math.min(parent.width - 28, 420)
        modal: true
        title: qsTr("Supprimer définitivement")
        standardButtons: Dialog.Ok | Dialog.Cancel
        onOpened: {
            standardButton(Dialog.Ok).text = qsTr("Supprimer")
            standardButton(Dialog.Cancel).forceActiveFocus()
        }
        onAccepted: {
            const urls = targets
            targets = []
            FileActions.deletePermanently(urls)
        }
        onRejected: targets = []
        contentItem: Text {
            textFormat: Text.PlainText
            text: deleteDialog.targets.length === 1
                ? qsTr("Supprimer définitivement « %1 » ? Cette action est irréversible.").arg(deleteDialog.itemName)
                : qsTr("Supprimer définitivement %n élément(s) ? Cette action est irréversible.", "", deleteDialog.targets.length)
            color: Theme.textColor
            wrapMode: Text.WordWrap
        }
    }

    NDialog {
        id: emptyTrashDialog

        anchors.centerIn: parent
        width: Math.min(parent.width - 28, 385)
        modal: true
        title: qsTr("Vider la corbeille")
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: FileActions.emptyTrash()
        contentItem: Text {
            text: qsTr("Supprimer définitivement tous les éléments de la corbeille ?")
            color: Theme.textColor
            wrapMode: Text.WordWrap
        }
    }
}
