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
    readonly property int sidebarWidth: compact ? 95 : 160
    property int activeIndex: 0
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
    readonly property bool fileShortcutsEnabled: !address.activeFocus && !search.activeFocus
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

    Shortcut { sequence: "Ctrl+L"; onActivated: { address.forceActiveFocus(); address.selectAll() } }
    Shortcut { sequence: "Ctrl+F"; onActivated: { search.forceActiveFocus(); search.selectAll() } }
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

    headerItems: NWindowButton {
        id: folderOptions

        iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
        flat: true
        Accessible.name: qsTr("Menu de Nashi Files")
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
                placeholderText: qsTr("Rechercher…")
                Accessible.name: qsTr("Rechercher dans le dossier actif")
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
                        fontSize: 22
                        textLift: 4
                        ToolTip.text: qsTr("Précédent")
                        enabled: !!window.directory && window.directory.canGoBack
                        onClicked: window.directory.goBack()
                    }

                    PathButton {
                        text: "›"
                        fontSize: 22
                        textLift: 4
                        ToolTip.text: qsTr("Suivant")
                        enabled: !!window.directory && window.directory.canGoForward
                        onClicked: window.directory.goForward()
                    }

                    NTextField {
                        id: address

                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        implicitHeight: 32
                        leftPadding: 5
                        rightPadding: 5
                        Accessible.name: qsTr("Chemin du dossier actif")
                        selectByMouse: true
                        background: null
                        text: window.directory ? window.directory.path : ""
                        color: crumbBar.visible ? "transparent" : Theme.textColor

                        // Dossier courant seul ; le › ouvre la liste des dossiers du chemin
                        Item {
                            id: crumbBar

                            anchors.fill: parent
                            visible: !address.activeFocus && window.crumbs.length > 0

                            // Clic sur le nom ou dans le vide : saisir un chemin
                            TapHandler {
                                onTapped: {
                                    address.forceActiveFocus()
                                    address.selectAll()
                                }
                            }

                            FilesButton {
                                id: crumbArrow

                                anchors.left: parent.left
                                height: parent.height
                                quiet: true
                                implicitWidth: 24
                                radius: Theme.radiusMenuItem
                                text: "›"
                                fontSize: 18
                                textLift: 3
                                Accessible.name: qsTr("Dossiers du chemin")
                                ToolTip.text: qsTr("Dossiers parents")
                                onClicked: crumbMenu.popup(crumbArrow, 0, crumbArrow.height + 4)
                            }

                            Text {
                                anchors.left: crumbArrow.right
                                anchors.right: parent.right
                                anchors.verticalCenter: parent.verticalCenter
                                textFormat: Text.PlainText
                                text: window.crumbs.length > 0 ? window.crumbs[window.crumbs.length - 1].name : ""
                                color: Theme.textColor
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                                elide: Text.ElideMiddle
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
                        text: "+"
                        ToolTip.text: qsTr("Nouveau dossier")
                        enabled: window.fileFolder && !FileActions.busy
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
                        Accessible.name: index === 0 ? qsTr("Une vue") : qsTr("%n vue(s)", "", index + 1)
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
                    readonly property bool device: !!modelData.udi
                    // Premier emplacement qui n'est pas un dossier personnel
                    readonly property bool systemStart: modelData.icon === "drive-harddisk-symbolic"
                        && modelData.url.toString() === "file:///"

                    width: placeList.width
                    spacing: 4

                    Text {
                        visible: placeRow.index === 0 || placeRow.systemStart
                        text: placeRow.index === 0 ? qsTr("Dossiers") : qsTr("Système")
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.fontSmall
                        font.weight: Font.DemiBold
                        leftPadding: 12
                        topPadding: placeRow.index === 0 ? 2 : 12
                        bottomPadding: 4
                    }

                    RowLayout {
                        width: parent.width
                        spacing: 0

                        FilesButton {
                            id: place

                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            quiet: true
                            implicitHeight: Theme.controlHeight
                            text: placeRow.modelData.name
                            enabled: !placeRow.device || placeRow.modelData.mounted || !FileActions.storageBusy
                            ToolTip.text: placeRow.device && !placeRow.modelData.mounted
                                ? qsTr("Monter %1").arg(text) : text
                            ToolTip.visible: hovered && (label.truncated || (placeRow.device && !placeRow.modelData.mounted))
                            selected: !!window.directory
                                && placeRow.modelData.url.toString() === window.directory.folder.toString()
                            onClicked: {
                                if (placeRow.device && !placeRow.modelData.mounted)
                                    window.mountDevice(placeRow.modelData.udi)
                                else
                                    window.directory?.openFolder(placeRow.modelData.url)
                            }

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

                            // Clic droit : menu de l'emplacement (corbeille,
                            // disque…), comme Nautilus et Dolphin
                            MouseArea {
                                anchors.fill: parent
                                acceptedButtons: Qt.RightButton

                                onClicked: mouse => {
                                    const point = mapToItem(window.contentItem, mouse.x, mouse.y)
                                    window.showPlaceMenu(placeRow.modelData, point.x, point.y)
                                }
                            }
                        }

                        FilesButton {
                            visible: placeRow.device
                            enabled: !FileActions.storageBusy
                            Layout.preferredWidth: 26
                            implicitHeight: Theme.controlHeight
                            quiet: true
                            text: "⋯"
                            ToolTip.text: qsTr("Actions pour %1").arg(placeRow.modelData.name)
                            Accessible.name: ToolTip.text
                            onClicked: {
                                const point = mapToItem(window.contentItem, 0, height)
                                window.showPlaceMenu(placeRow.modelData, point.x, point.y)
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
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: window.sidebarWidth + 10
            visible: statusLine.text !== "" || FileActions.transfers.length > 0

            Text {
                id: statusLine

                Layout.fillWidth: true
                textFormat: Text.PlainText
                text: window.statusText !== "" ? window.statusText
                    : FileActions.transfers.length === 1 ? FileActions.transfers[0].label
                    : FileActions.transfers.length > 1 ? qsTr("%n transfert(s) en cours", "", FileActions.transfers.length)
                    : FileActions.busy ? qsTr("Opération en cours…")
                    : (window.fileFolder && window.directory.showHidden ? qsTr("Fichiers cachés visibles") : "")
                color: window.statusIsError && window.statusText !== ""
                    ? Theme.dangerColor : Theme.mutedTextColor
                font.pixelSize: 12
                elide: Text.ElideRight
            }

            ProgressBar {
                readonly property var transfer: FileActions.transfers[0]
                visible: FileActions.transfers.length === 1
                Layout.preferredWidth: window.compact ? 70 : 130
                from: 0
                to: 100
                value: Math.max(0, transfer?.percent ?? 0)
                indeterminate: !!transfer && transfer.percent < 0
                Accessible.name: transfer?.label ?? ""
            }

            FilesButton {
                readonly property var transfer: FileActions.transfers[0]
                visible: FileActions.transfers.length === 1
                enabled: transfer?.cancellable ?? false
                implicitHeight: 28
                text: qsTr("Annuler")
                onClicked: FileActions.cancelTransfer(transfer.id)
            }

            FilesButton {
                visible: FileActions.transfers.length > 1
                implicitHeight: 28
                text: qsTr("Transferts")
                onClicked: transfersDialog.open()
            }
        }
    }

    component PathButton: FilesButton {
        quiet: true
        implicitWidth: window.compact ? 28 : 34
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
        id: crumbMenu

        height: Math.min(implicitHeight, 360)

        Repeater {
            model: window.crumbs

            delegate: FileMenuItem {
                required property var modelData
                required property int index

                text: modelData.name
                checkable: true
                checked: index === window.crumbs.length - 1
                onTriggered: window.directory.openPath(modelData.path)
            }
        }
    }

    FileMenu {
        id: volumeMenu

        property url url
        property bool isTrash
        property string udi
        property bool mounted
        property bool canEject
        readonly property bool device: udi !== ""

        FileMenuItem {
            text: qsTr("Ouvrir")
            visible: volumeMenu.mounted
            onTriggered: window.directory?.openFolder(volumeMenu.url)
        }
        FileMenuItem {
            text: qsTr("Ouvrir dans une nouvelle vue")
            visible: volumeMenu.mounted
            enabled: window.paneCount < 4
            onTriggered: {
                paneRows.append({ startFolder: volumeMenu.url.toString() })
                window.activeIndex = window.paneCount - 1
                Qt.callLater(window.syncCurrentPane)
            }
        }
        FileMenuItem {
            text: qsTr("Vider la corbeille…")
            visible: volumeMenu.isTrash
            enabled: !FileActions.busy
            onTriggered: emptyTrashDialog.open()
        }
        FileMenuSeparator { visible: volumeMenu.device }
        FileMenuItem {
            text: qsTr("Monter")
            visible: volumeMenu.device && !volumeMenu.mounted
            onTriggered: window.mountDevice(volumeMenu.udi)
        }
        FileMenuItem {
            text: qsTr("Démonter")
            visible: volumeMenu.device && volumeMenu.mounted
            enabled: !FileActions.busy
            onTriggered: FileActions.manageDevice(volumeMenu.udi, FileActions.UnmountDevice)
        }
        FileMenuItem {
            text: qsTr("Retirer en toute sécurité")
            visible: volumeMenu.canEject
            enabled: !FileActions.busy
            onTriggered: FileActions.manageDevice(volumeMenu.udi, FileActions.EjectDevice)
        }
    }

    FileMenu {
        id: folderMenu

        // Fenêtre à part (comme son sous-menu) : peut sortir de la fenêtre de l'app
        popupType: Popup.Window
        // Un appui sur le bouton ne ferme pas : son clic s'en charge
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent
        onClosed: viewMenu.close()

        FileMenuItem {
            text: qsTr("Ajouter une vue")
            enabled: window.paneCount < 4
            onTriggered: window.setPaneCount(window.paneCount + 1)
        }
        FileMenuItem {
            text: qsTr("Vue unique")
            enabled: window.paneCount > 1
            onTriggered: window.setPaneCount(1)
        }
        FileMenuSeparator {}
        FileMenuItem {
            text: qsTr("Nouveau dossier")
            enabled: window.fileFolder && !FileActions.busy
            onTriggered: window.newEntry(window.directory.folder, false)
        }
        FileMenuItem {
            text: qsTr("Se connecter à un serveur…")
            enabled: !!window.directory
            onTriggered: networkDialog.open()
        }
        FileMenuItem {
            text: qsTr("Ouvrir un dossier…")
            enabled: !!window.directory
            onTriggered: {
                openFolderDialog.openFor("folder", window.localFolder
                    ? decodeURIComponent(window.directory.folder.toString().replace("file://", "")) : FileActions.home)
            }
        }
        FileMenuItem {
            text: qsTr("Actualiser")
            onTriggered: {
                for (let i = 0; i < window.paneCount; ++i)
                    panes.itemAt(i)?.directory.reload()
            }
        }
        FileMenuSeparator {}
        FileMenuItem {
            text: qsTr("Annuler la dernière opération")
            enabled: FileActions.canUndo
            onTriggered: FileActions.undo()
        }
        FileMenuItem {
            text: qsTr("Coller")
            enabled: window.fileFolder && FileActions.canPaste && FileActions.canStartTransfer
            onTriggered: FileActions.paste(window.directory.folder)
        }
        FileMenuItem {
            text: qsTr("Afficher les fichiers cachés")
            checkable: true
            enabled: window.fileFolder
            checked: window.fileFolder && window.directory.showHidden
            onTriggered: window.directory.showHidden = checked
        }
        FileMenuItem {
            text: qsTr("Afficher les miniatures")
            checkable: true
            enabled: !!window.current
            checked: !!window.current && window.current.showPreviews
            onTriggered: window.current.showPreviews = checked
        }
        ViewMenu {}
        FileMenuItem {
            text: qsTr("Ouvrir dans Nashi Terminal")
            enabled: window.localFolder
            onTriggered: FileActions.openTerminal(window.directory.folder)
        }
        FileMenuItem {
            text: qsTr("Monter les supports au branchement")
            checkable: true
            checked: FileActions.autoMount
            onTriggered: FileActions.autoMount = checked
        }
        FileMenuItem {
            text: qsTr("Vider la corbeille…")
            visible: !!window.directory && window.directory.inTrash
            enabled: !FileActions.busy
            onTriggered: emptyTrashDialog.open()
        }
    }

    // Paramètres d’affichage de la vue active
    component ViewMenu: NMenu {
        id: viewMenu

        title: qsTr("Paramètres d’affichage")
        popupType: Popup.Window
        enabled: !!window.current

        readonly property var sortModes: [
            { label: qsTr("Nom"), column: DirectoryModel.Name },
            { label: qsTr("Taille"), column: DirectoryModel.Size },
            { label: qsTr("Date"), column: DirectoryModel.Modified },
            { label: qsTr("Type"), column: DirectoryModel.Type }
        ]

        Item {
            implicitWidth: parent ? parent.width : 200
            implicitHeight: 40

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 6
                spacing: 4

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Zoom")
                    color: Theme.textColor
                    font.pixelSize: WindowMetrics.MenuFontSize
                }
                FilesButton {
                    quiet: true
                    text: "−"
                    fontSize: 18
                    implicitWidth: 30
                    implicitHeight: 30
                    radius: Theme.radiusMenuItem
                    enabled: !!window.current && window.current.zoom > 0.75
                    Accessible.name: qsTr("Zoom arrière")
                    onClicked: window.zoomBy(-0.25)
                }
                Text {
                    Layout.preferredWidth: 42
                    horizontalAlignment: Text.AlignHCenter
                    text: Math.round((window.current?.zoom ?? 1) * 100) + " %"
                    color: Theme.textColor
                    font.pixelSize: WindowMetrics.MenuFontSize
                    TapHandler { onTapped: window.zoomBy(0) }
                }
                FilesButton {
                    quiet: true
                    text: "+"
                    fontSize: 18
                    implicitWidth: 30
                    implicitHeight: 30
                    radius: Theme.radiusMenuItem
                    enabled: !!window.current && window.current.zoom < 2
                    Accessible.name: qsTr("Zoom avant")
                    onClicked: window.zoomBy(0.25)
                }
            }
        }
        FileMenuSeparator {}
        FileMenuItem {
            text: qsTr("Icônes")
            checkable: true
            checked: window.current?.viewMode === "icons"
            onTriggered: window.setViewMode("icons")
        }
        FileMenuItem {
            text: qsTr("Compacte")
            checkable: true
            checked: window.current?.viewMode === "compact"
            onTriggered: window.setViewMode("compact")
        }
        FileMenuItem {
            text: qsTr("Détails")
            checkable: true
            checked: window.current?.viewMode === "details"
            onTriggered: window.setViewMode("details")
        }
        FileMenuSeparator {}
        Repeater {
            model: viewMenu.sortModes

            delegate: FileMenuItem {
                required property var modelData

                text: qsTr("Trier par %1").arg(modelData.label.toLowerCase())
                checkable: true
                checked: !!window.directory && window.directory.sortColumn === modelData.column
                onTriggered: window.chooseSort(modelData.column, window.directory.sortDescending)
            }
        }
        FileMenuSeparator {}
        FileMenuItem {
            text: qsTr("Ordre croissant")
            checkable: true
            checked: !!window.directory && !window.directory.sortDescending
            onTriggered: window.chooseSort(window.directory.sortColumn, false)
        }
        FileMenuItem {
            text: qsTr("Ordre décroissant")
            checkable: true
            checked: !!window.directory && window.directory.sortDescending
            onTriggered: window.chooseSort(window.directory.sortColumn, true)
        }
    }

    FileMenu {
        id: backgroundMenu

        property url folder
        property bool inTrash
        property bool local

        FileMenuItem {
            text: qsTr("Nouveau fichier…")
            visible: !backgroundMenu.inTrash
            enabled: !FileActions.busy
            onTriggered: window.newEntry(backgroundMenu.folder, true)
        }
        FileMenuItem {
            text: qsTr("Nouveau dossier…")
            visible: !backgroundMenu.inTrash
            enabled: !FileActions.busy
            onTriggered: window.newEntry(backgroundMenu.folder, false)
        }
        FileMenuItem {
            text: qsTr("Coller")
            visible: !backgroundMenu.inTrash
            enabled: FileActions.canPaste && FileActions.canStartTransfer
            onTriggered: FileActions.paste(backgroundMenu.folder)
        }
        FileMenuItem {
            text: qsTr("Ouvrir dans Nashi Terminal")
            visible: backgroundMenu.local
            onTriggered: FileActions.openTerminal(backgroundMenu.folder)
        }
        FileMenuItem {
            text: qsTr("Propriétés…")
            visible: backgroundMenu.local
            onTriggered: propertiesDialog.show([backgroundMenu.folder])
        }
        FileMenuItem {
            text: qsTr("Vider la corbeille…")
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
        readonly property bool local: !!source && source.local
        readonly property bool atTrashRoot: inTrash && source.folder.toString() === FileActions.trashUrl.toString()

        FileMenuItem {
            text: qsTr("Ouvrir")
            enabled: itemMenu.targets.length === 1
            onTriggered: {
                if (itemMenu.isDirectory)
                    itemMenu.source?.openFolder(itemMenu.target)
                else
                    FileActions.openFile(itemMenu.target)
            }
        }
        FileMenuItem {
            text: qsTr("Ouvrir avec…")
            visible: !itemMenu.isDirectory && (itemMenu.local || itemMenu.inTrash)
            enabled: itemMenu.targets.length === 1
            onTriggered: openWithDialog.show(itemMenu.target, itemMenu.itemName)
        }
        FileMenuItem {
            text: qsTr("Ouvrir dans Nashi Terminal")
            visible: itemMenu.isDirectory && itemMenu.local
            enabled: itemMenu.targets.length === 1
            onTriggered: FileActions.openTerminal(itemMenu.target)
        }
        FileMenuItem {
            text: qsTr("Copier")
            visible: !itemMenu.inTrash
            onTriggered: FileActions.copyToClipboard(itemMenu.targets, false)
        }
        FileMenuItem {
            text: qsTr("Couper")
            visible: !itemMenu.inTrash
            onTriggered: FileActions.copyToClipboard(itemMenu.targets, true)
        }
        FileMenuItem {
            text: qsTr("Renommer…")
            visible: !itemMenu.inTrash
            enabled: !FileActions.busy && itemMenu.targets.length === 1
            onTriggered: window.rename(itemMenu.target, itemMenu.itemName)
        }
        FileMenuSeparator { visible: !itemMenu.inTrash }
        FileMenuItem {
            text: qsTr("Compresser…")
            visible: itemMenu.local
            enabled: itemMenu.targets.length > 0
            onTriggered: FileActions.compress(itemMenu.targets)
        }
        FileMenuItem {
            text: qsTr("Extraire…")
            visible: itemMenu.local && !itemMenu.isDirectory && itemMenu.targets.length === 1
                && FileActions.isArchive(itemMenu.target)
            onTriggered: FileActions.extractArchive(itemMenu.target)
        }
        FileMenuItem {
            text: qsTr("Mettre à la corbeille…")
            visible: itemMenu.local
            enabled: !FileActions.busy
            onTriggered: window.trash(itemMenu.targets, itemMenu.itemName)
        }
        FileMenuItem {
            text: qsTr("Restaurer")
            visible: itemMenu.atTrashRoot
            enabled: !FileActions.busy
            onTriggered: FileActions.restore(itemMenu.targets)
        }
        FileMenuItem {
            text: qsTr("Supprimer définitivement…")
            enabled: !FileActions.busy && itemMenu.targets.length > 0
            onTriggered: window.confirmDelete(itemMenu.targets, itemMenu.itemName)
        }
        FileMenuSeparator { visible: itemMenu.local }
        FileMenuItem {
            text: qsTr("Propriétés…")
            visible: itemMenu.local
            onTriggered: propertiesDialog.show(itemMenu.targets)
        }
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
