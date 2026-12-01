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
    property int paneCount: 1
    property int activeIndex: 0
    property string statusText: initialError
    property bool statusIsError: initialError !== ""
    property FolderPane current: null
    onActiveIndexChanged: syncCurrentPane()

    function syncCurrentPane() {
        current = panes.itemAt(activeIndex)
    }
    readonly property var directory: current ? current.directory : null

    title: "Nashi Files"
    iconSource: "qrc:/nashi/icons/org.nashi.Files.svg"
    width: 1080
    height: 720
    minimumWidth: 690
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

    function setPaneCount(count) {
        activeIndex = Math.min(activeIndex, count - 1)
        paneCount = count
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

    function trash(url, name) {
        if (url.toString() !== "") {
            trashDialog.target = url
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
        sequence: "F2"
        enabled: window.current && window.current.selectedIndex >= 0 && !FileActions.busy
        onActivated: window.rename(window.current.selectedUrl, window.current.selectedName)
    }
    Shortcut {
        sequence: "Delete"
        enabled: window.current && window.current.selectedIndex >= 0 && !FileActions.busy && !address.activeFocus && !search.activeFocus
        onActivated: window.trash(window.current.selectedUrl, window.current.selectedName)
    }
    Shortcut {
        sequences: [StandardKey.Copy]
        enabled: window.current && window.current.selectedIndex >= 0 && !address.activeFocus && !search.activeFocus
            && !nameDialog.visible
        onActivated: FileActions.copyToClipboard(window.current.selectedUrl, false)
    }
    Shortcut {
        sequences: [StandardKey.Cut]
        enabled: window.current && window.current.selectedIndex >= 0 && !address.activeFocus && !search.activeFocus
            && !nameDialog.visible
        onActivated: FileActions.copyToClipboard(window.current.selectedUrl, true)
    }
    Shortcut {
        sequences: [StandardKey.Paste]
        enabled: !!window.directory && FileActions.canPaste && !FileActions.busy && !address.activeFocus && !search.activeFocus
            && !nameDialog.visible
        onActivated: FileActions.paste(window.directory.folder)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        anchors.topMargin: 4
        spacing: 9

        RowLayout {
            Layout.fillWidth: true
            spacing: 5

            NTextField {
                id: search

                Layout.preferredWidth: Math.min(200, window.width * 0.22)
                implicitHeight: 38
                placeholderText: "Rechercher…"
                Accessible.name: "Rechercher dans le dossier actif"
                text: window.directory ? window.directory.search : ""
                onTextEdited: {
                    if (window.directory)
                        window.directory.search = text
                }
            }

            FilesButton {
                text: "‹"
                ToolTip.text: "Précédent"
                Accessible.name: ToolTip.text
                enabled: !!window.directory && window.directory.canGoBack
                onClicked: window.directory.goBack()
            }

            FilesButton {
                text: "›"
                ToolTip.text: "Suivant"
                Accessible.name: ToolTip.text
                enabled: !!window.directory && window.directory.canGoForward
                onClicked: window.directory.goForward()
            }

            FilesButton {
                text: "↑"
                ToolTip.text: "Dossier parent"
                Accessible.name: ToolTip.text
                enabled: !!window.directory && window.directory.canGoUp
                onClicked: window.directory.goUp()
            }

            NTextField {
                id: address

                Layout.fillWidth: true
                Layout.minimumWidth: 85
                implicitHeight: 38
                Accessible.name: "Chemin du dossier actif"
                selectByMouse: true
                text: window.directory ? window.directory.path : ""

                onAccepted: {
                    if (window.directory && window.directory.openPath(text))
                        focus = false
                }

                Keys.onEscapePressed: {
                    text = Qt.binding(() => window.directory ? window.directory.path : "")
                    focus = false
                }
            }

            FilesButton {
                text: "+"
                ToolTip.text: "Nouveau dossier"
                Accessible.name: ToolTip.text
                enabled: !FileActions.busy
                onClicked: window.newFolder()
            }

            Rectangle {
                Layout.preferredWidth: layoutOptions.implicitWidth + 8
                Layout.preferredHeight: 42
                radius: 18
                color: Theme.surfaceColor

                Row {
                    id: layoutOptions

                    anchors.centerIn: parent
                    spacing: 3

                    Repeater {
                        model: 4

                        delegate: FilesButton {
                            required property int index

                            text: index + 1
                            implicitWidth: 27
                            implicitHeight: 31
                            selected: window.paneCount === index + 1
                            Accessible.checkable: true
                            Accessible.checked: selected
                            Accessible.name: index === 0 ? "Une vue" : (index + 1) + " vues"
                            ToolTip.text: Accessible.name
                            onClicked: window.setPaneCount(index + 1)
                        }
                    }
                }
            }

            FilesButton {
                id: folderOptions

                text: "⋯"
                ToolTip.text: "Options du dossier"
                Accessible.name: ToolTip.text
                onClicked: folderMenu.popup(folderOptions, 0, height + 3)
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 9

            Rectangle {
                Layout.preferredWidth: window.width < 850 ? 142 : 174
                Layout.fillHeight: true
                radius: 21
                color: Theme.surfaceColor

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 7

                    Text {
                        Layout.leftMargin: 6
                        Layout.topMargin: 5
                        text: "Emplacements"
                        color: Theme.mutedTextColor
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }

                    ListView {
                        id: placeList

                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: 4
                        clip: true
                        boundsBehavior: Flickable.StopAtBounds
                        model: FileActions.places

                        delegate: FilesButton {
                            id: place

                            required property var modelData
                            width: placeList.width
                            text: modelData.name
                            selected: !!window.directory && modelData.url.toString() === window.directory.folder.toString()
                            onClicked: window.directory?.openFolder(modelData.url)

                            contentItem: RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                anchors.rightMargin: 7
                                spacing: 6

                                NIcon {
                                    name: place.modelData.icon
                                    tint: place.selected ? Theme.inkColor : Theme.accentTextColor
                                    size: 16
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: place.text
                                    elide: Text.ElideRight
                                    color: place.selected ? Theme.inkColor : Theme.textColor
                                    font.pixelSize: 12
                                }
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

                    model: window.paneCount
                    onItemAdded: Qt.callLater(window.syncCurrentPane)
                    onItemRemoved: Qt.callLater(window.syncCurrentPane)

                    delegate: FolderPane {
                        id: pane

                        required property int index
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.columnSpan: window.paneCount === 3 && index === 2 ? 2 : 1
                        initialFolder: index === 0 ? window.initialFolder : FileActions.home
                        activePane: index === window.activeIndex

                        onActivated: window.activeIndex = index
                        onError: message => window.status(message, true)
                        onContextRequested: (file, name, isDirectory, x, y) => {
                            itemMenu.target = file
                            itemMenu.itemName = name
                            itemMenu.isDirectory = isDirectory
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

        MenuItem { text: "Nouveau dossier"; onTriggered: window.newFolder() }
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
        property string itemName
        property bool isDirectory
        property DirectoryModel source

        MenuItem {
            text: "Ouvrir"
            onTriggered: {
                if (itemMenu.isDirectory)
                    itemMenu.source?.openFolder(itemMenu.target)
                else
                    FileActions.openFile(itemMenu.target)
            }
        }
        MenuItem { text: "Copier"; onTriggered: FileActions.copyToClipboard(itemMenu.target, false) }
        MenuItem { text: "Couper"; onTriggered: FileActions.copyToClipboard(itemMenu.target, true) }
        MenuItem {
            text: "Renommer…"
            enabled: !FileActions.busy
            onTriggered: window.rename(itemMenu.target, itemMenu.itemName)
        }
        MenuSeparator {}
        MenuItem {
            text: "Mettre à la corbeille…"
            enabled: !FileActions.busy
            onTriggered: window.trash(itemMenu.target, itemMenu.itemName)
        }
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

        property url target
        property string itemName

        anchors.centerIn: parent
        width: Math.min(parent.width - 28, 385)
        modal: true
        title: "Mettre à la corbeille"
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: FileActions.trash(target)
        contentItem: Text {
            textFormat: Text.PlainText
            text: "Déplacer « " + trashDialog.itemName + " » vers la corbeille ?"
            color: Theme.textColor
            wrapMode: Text.WordWrap
        }
        background: Rectangle { radius: 22; color: Theme.panelColor; border.color: Theme.borderColor }
    }
}
