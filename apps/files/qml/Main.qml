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
    readonly property bool compact: width <= 650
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
    readonly property var selection: current ? current.selectedUrls : []
    readonly property bool fileShortcutsEnabled: !address.activeFocus && !search.activeFocus
        && !nameDialog.visible && !trashDialog.visible

    title: "Nashi Files"
    iconSource: "qrc:/nashi/icons/org.nashi.Files.svg"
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

    function newFolder() {
        if (directory) {
            nameDialog.target = directory.folder
            nameDialog.renameItem = false
            nameField.text = ""
            nameDialog.open()
        }
    }

    function rename(url, name) {
        if (url.toString() !== "") {
            nameDialog.target = url
            nameDialog.renameItem = true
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
    Shortcut { sequence: "Ctrl+H"; onActivated: if (window.directory) window.directory.showHidden = !window.directory.showHidden }
    Shortcut { sequence: "Ctrl+Shift+N"; onActivated: window.newFolder() }
    Shortcut {
        sequences: [StandardKey.SelectAll]
        enabled: !!window.current && window.fileShortcutsEnabled
        onActivated: window.current.selectAll()
    }
    Shortcut {
        sequence: "F2"
        enabled: window.selection.length === 1 && !FileActions.busy && window.fileShortcutsEnabled
        onActivated: window.rename(window.selection[0], window.current.selectedName)
    }
    Shortcut {
        sequence: "Delete"
        enabled: window.selection.length > 0 && !FileActions.busy && window.fileShortcutsEnabled
        onActivated: window.trash(window.selection, window.current.selectedName)
    }
    Shortcut {
        sequences: [StandardKey.Copy]
        enabled: window.selection.length > 0 && window.fileShortcutsEnabled
        onActivated: FileActions.copyToClipboard(window.selection, false)
    }
    Shortcut {
        sequences: [StandardKey.Cut]
        enabled: window.selection.length > 0 && window.fileShortcutsEnabled
        onActivated: FileActions.copyToClipboard(window.selection, true)
    }
    Shortcut {
        sequences: [StandardKey.Paste]
        enabled: !!window.directory && FileActions.canPaste && !FileActions.busy && window.fileShortcutsEnabled
        onActivated: FileActions.paste(window.directory.folder)
    }

    headerItems: FilesButton {
        id: folderOptions

        text: "≡"
        width: 28
        height: 28
        ToolTip.text: "Menu de Nashi Files"
        Accessible.name: ToolTip.text
        onClicked: folderMenu.popup(folderOptions, width - folderMenu.width, height + 6)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: window.compact ? 6 : 12
        anchors.topMargin: 4
        spacing: 9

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
                implicitHeight: 38
                radius: 18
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
                        enabled: !!window.directory && !FileActions.busy
                        onClicked: window.newFolder()
                    }
                }
            }

            Row {
                spacing: 4

                Repeater {
                    model: 4

                    delegate: FilesButton {
                        id: layoutButton

                        required property int index

                        text: index + 1
                        implicitWidth: window.compact ? 34 : 43
                        implicitHeight: 31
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

                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: layoutButton.text
                                    color: gridGlyph.stroke
                                    font.pixelSize: 12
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
            spacing: 9

            ListView {
                id: placeList

                Layout.preferredWidth: window.sidebarWidth
                Layout.maximumWidth: window.sidebarWidth
                Layout.fillHeight: true
                spacing: 5
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                model: FileActions.places

                delegate: FilesButton {
                    id: place

                    required property var modelData
                    width: placeList.width
                    quiet: true
                    text: modelData.name
                    selected: !!window.directory && modelData.url.toString() === window.directory.folder.toString()
                    onClicked: window.directory?.openFolder(modelData.url)

                    contentItem: Text {
                        leftPadding: window.compact ? 7 : 16
                        rightPadding: 5
                        text: place.text
                        elide: Text.ElideRight
                        verticalAlignment: Text.AlignVCenter
                        color: place.selected ? Theme.inkColor : Theme.textColor
                        font.pixelSize: window.compact ? 12 : 14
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

        Text {
            Layout.fillWidth: true
            Layout.leftMargin: 7
            textFormat: Text.PlainText
            text: FileActions.busy ? "Opération en cours…" : window.statusText
            color: window.statusIsError ? Theme.dangerColor : Theme.mutedTextColor
            font.pixelSize: 12
            elide: Text.ElideRight
            visible: text !== ""
        }
    }

    component PathButton: FilesButton {
        quiet: true
        implicitWidth: window.compact ? 24 : 30
        implicitHeight: 31
        Accessible.name: ToolTip.text
    }

    component FileMenu: Menu {
        padding: 6
        background: Rectangle {
            implicitWidth: 235
            radius: 18
            color: Theme.panelColor
            border.color: Theme.borderColor
        }
    }

    FileMenu {
        id: folderMenu

        MenuItem {
            text: "＋ Ajouter une vue"
            enabled: window.paneCount < 4
            onTriggered: window.setPaneCount(window.paneCount + 1)
        }
        MenuItem {
            text: "Vue unique"
            enabled: window.paneCount > 1
            onTriggered: window.setPaneCount(1)
        }
        MenuSeparator {}
        MenuItem { text: "Nouveau dossier"; onTriggered: window.newFolder() }
        MenuItem {
            text: "Ouvrir un dossier…"
            enabled: !!window.directory
            onTriggered: {
                openFolderDialog.currentFolder = window.directory.folder
                openFolderDialog.open()
            }
        }
        MenuItem {
            text: "Actualiser"
            onTriggered: {
                for (let i = 0; i < window.paneCount; ++i)
                    panes.itemAt(i)?.directory.reload()
            }
        }
        MenuSeparator {}
        MenuItem {
            text: "Coller"
            enabled: FileActions.canPaste && !FileActions.busy
            onTriggered: FileActions.paste(window.directory.folder)
        }
        MenuItem {
            text: "Afficher les fichiers cachés"
            checkable: true
            checked: !!window.directory && window.directory.showHidden
            onTriggered: window.directory.showHidden = checked
        }
        MenuItem {
            text: "Ouvrir dans Nashi Terminal"
            onTriggered: FileActions.openTerminal(window.directory.folder)
        }
    }

    FileMenu {
        id: itemMenu

        property url target
        property var targets: []
        property string itemName
        property bool isDirectory
        property DirectoryModel source

        MenuItem {
            text: "Ouvrir"
            enabled: itemMenu.targets.length === 1
            onTriggered: {
                if (itemMenu.isDirectory)
                    itemMenu.source?.openFolder(itemMenu.target)
                else
                    FileActions.openFile(itemMenu.target)
            }
        }
        MenuItem { text: "Copier"; onTriggered: FileActions.copyToClipboard(itemMenu.targets, false) }
        MenuItem { text: "Couper"; onTriggered: FileActions.copyToClipboard(itemMenu.targets, true) }
        MenuItem {
            text: "Renommer…"
            enabled: !FileActions.busy && itemMenu.targets.length === 1
            onTriggered: window.rename(itemMenu.target, itemMenu.itemName)
        }
        MenuSeparator {}
        MenuItem {
            text: "Mettre à la corbeille…"
            enabled: !FileActions.busy
            onTriggered: window.trash(itemMenu.targets, itemMenu.itemName)
        }
    }

    NativeDialogs.FolderDialog {
        id: openFolderDialog

        title: "Ouvrir un dossier"
        onAccepted: window.directory?.openFolder(selectedFolder)
    }

    Dialog {
        id: nameDialog

        property bool renameItem: false
        property url target

        anchors.centerIn: parent
        width: Math.min(parent.width - 28, 385)
        modal: true
        title: renameItem ? "Renommer" : "Nouveau dossier"
        standardButtons: Dialog.Ok | Dialog.Cancel
        onOpened: {
            nameField.forceActiveFocus()
            nameField.selectAll()
        }
        onAccepted: {
            if (renameItem)
                FileActions.rename(target, nameField.text)
            else
                FileActions.createFolder(target, nameField.text)
        }
        contentItem: NTextField {
            id: nameField

            placeholderText: "Nom"
            Accessible.name: placeholderText
            onAccepted: nameDialog.accept()
        }
        background: Rectangle { radius: 22; color: Theme.panelColor; border.color: Theme.borderColor }
    }

    Dialog {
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
        background: Rectangle { radius: 22; color: Theme.panelColor; border.color: Theme.borderColor }
    }
}
