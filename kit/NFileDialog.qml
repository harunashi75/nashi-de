pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Sélecteur de fichiers Nashi, à la place des fenêtres du système : un
// fichier, plusieurs fichiers ou un dossier.
//
//   NFileDialog {
//       id: dialog
//       anchors.centerIn: Overlay.overlay
//       onChosen: paths => …          // chemins absolus
//   }
//   dialog.openFor("openMany", startFolder)
NDialog {
    id: dialog

    // "open" (un fichier), "openMany" (plusieurs) ou "folder"
    property string mode: "open"
    property string folder: FileBrowser.homePath
    property bool showHidden: false
    // Motifs (« *.zip ») qui limitent les fichiers montrés, avec l'interrupteur
    // « Tous les fichiers » pour les lever
    property var patterns: []
    property bool showAll: false
    // Chemins retenus en mode « openMany »
    property var picked: []

    readonly property bool choosingFolder: mode === "folder"
    readonly property bool several: mode === "openMany"

    signal chosen(var paths)

    function openFor(kind, startFolder) {
        mode = kind
        folder = startFolder && FileBrowser.isDir(startFolder) ? startFolder : FileBrowser.homePath
        picked = []
        open()
    }

    function go(path) {
        filter.text = ""
        folder = path
        picked = []
        refresh()
        list.forceActiveFocus()
    }

    function goUp() {
        if (folder !== "/")
            go(FileBrowser.parentFolder(folder))
    }

    function refresh() {
        let entries = FileBrowser.entries(folder, filter.text, showHidden, showAll ? [] : patterns)
        if (choosingFolder)
            entries = entries.filter(entry => entry.isDir)
        list.model = entries
        list.currentIndex = choosingFolder ? -1 : 0
    }

    function finish(paths) {
        close()
        chosen(paths)
    }

    function toggle(path) {
        picked = picked.includes(path) ? picked.filter(p => p !== path) : picked.concat([path])
    }

    // Entrée : ouvre un dossier, sinon choisit
    function activate(entry) {
        if (entry.isDir && !choosingFolder) {
            go(entry.path)
        } else {
            finish([entry.path])
        }
    }

    function accept() {
        if (choosingFolder) {
            const item = list.currentItem
            finish([item && list.currentIndex >= 0 ? item.modelData.path : folder])
        } else if (several && picked.length > 0) {
            finish(picked)
        } else if (list.currentItem) {
            activate(list.currentItem.modelData)
        }
    }

    title: choosingFolder ? "Choisir un dossier" : several ? "Choisir des fichiers" : "Choisir un fichier"
    modal: true
    focus: true
    onOpened: {
        refresh()
        list.forceActiveFocus()
    }
    onShowHiddenChanged: if (visible) refresh()
    onShowAllChanged: if (visible) refresh()

    contentItem: ColumnLayout {
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 10

            ColumnLayout {
                Layout.preferredWidth: 150
                Layout.fillWidth: false
                Layout.alignment: Qt.AlignTop
                spacing: 4

                Repeater {
                    model: FileBrowser.places

                    delegate: ItemDelegate {
                        id: place

                        required property var modelData
                        readonly property bool current: modelData.path === dialog.folder

                        Layout.fillWidth: true
                        padding: 8
                        Accessible.name: modelData.name
                        onClicked: dialog.go(modelData.path)

                        contentItem: Row {
                            spacing: 8

                            NIcon {
                                anchors.verticalCenter: parent.verticalCenter
                                source: "qrc:/qt/qml/NashiKit/icons/place-" + place.modelData.glyph + ".svg"
                                tint: Theme.accentTextColor
                                size: 16
                            }
                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                text: place.modelData.name
                                color: Theme.textColor
                                font.pixelSize: Theme.fontSmall
                            }
                        }

                        background: Rectangle {
                            radius: Theme.radiusMenuItem
                            color: place.current ? Theme.accentSoftColor
                                : place.hovered ? Theme.surfaceHoverColor : "transparent"
                            border.width: place.visualFocus ? 2 : 0
                            border.color: Theme.accentTextColor
                        }
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    NButton {
                        text: "↑"
                        enabled: dialog.folder !== "/"
                        Accessible.name: "Dossier parent"
                        onClicked: dialog.goUp()
                    }

                    Text {
                        Layout.fillWidth: true
                        textFormat: Text.PlainText
                        elide: Text.ElideLeft
                        text: FileBrowser.displayPath(dialog.folder)
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.fontSmall
                    }

                    NTextField {
                        id: filter

                        Layout.preferredWidth: 140
                        placeholderText: "Filtrer"
                        Accessible.name: "Filtrer par nom"
                        onTextChanged: if (dialog.visible) dialog.refresh()
                        onAccepted: dialog.accept()
                        Keys.onDownPressed: list.forceActiveFocus()
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: Theme.radiusMedium
                    color: Theme.surfaceColor

                    ListView {
                        id: list

                        anchors.fill: parent
                        anchors.margins: 6
                        clip: true
                        boundsBehavior: Flickable.StopAtBounds
                        activeFocusOnTab: true
                        ScrollBar.vertical: NScrollBar {}

                        Keys.onReturnPressed: if (currentItem) dialog.activate(currentItem.modelData)
                        Keys.onEnterPressed: if (currentItem) dialog.activate(currentItem.modelData)
                        Keys.onSpacePressed: {
                            if (dialog.several && currentItem && !currentItem.modelData.isDir)
                                dialog.toggle(currentItem.modelData.path)
                        }
                        Keys.onPressed: event => {
                            if (event.key === Qt.Key_Backspace) {
                                dialog.goUp()
                                event.accepted = true
                            }
                        }

                        delegate: ItemDelegate {
                            id: row

                            required property int index
                            required property var modelData
                            readonly property bool marked: dialog.picked.includes(modelData.path)

                            width: list.width
                            padding: 8
                            Accessible.name: modelData.name
                            // Un clic ouvre un dossier ; sur un fichier, il le retient
                            // (plusieurs fichiers : il l'ajoute ou le retire)
                            onClicked: {
                                list.currentIndex = index
                                if (modelData.isDir && !dialog.choosingFolder)
                                    dialog.go(modelData.path)
                                else if (dialog.several && !modelData.isDir)
                                    dialog.toggle(modelData.path)
                            }
                            onDoubleClicked: if (!dialog.several || modelData.isDir) dialog.activate(modelData)

                            contentItem: Row {
                                spacing: 10

                                NIcon {
                                    anchors.verticalCenter: parent.verticalCenter
                                    source: "qrc:/qt/qml/NashiKit/icons/"
                                        + (row.modelData.isDir ? "place-folder" : "file-generic") + ".svg"
                                    tint: Theme.accentTextColor
                                    size: 18
                                }
                                Text {
                                    width: row.availableWidth - 28 - (row.marked ? 24 : 0)
                                    anchors.verticalCenter: parent.verticalCenter
                                    textFormat: Text.PlainText
                                    elide: Text.ElideMiddle
                                    text: row.modelData.name
                                    color: Theme.textColor
                                    font.pixelSize: Theme.fontBody
                                }
                                Text {
                                    visible: row.marked
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: "✓"
                                    color: Theme.accentTextColor
                                    font.pixelSize: Theme.fontBody
                                    font.bold: true
                                }
                            }

                            background: Rectangle {
                                radius: Theme.radiusMenuItem
                                color: row.marked || row.ListView.isCurrentItem ? Theme.accentSoftColor
                                    : row.hovered ? Theme.surfaceHoverColor : "transparent"
                            }
                        }
                    }

                    Text {
                        anchors.centerIn: parent
                        visible: list.count === 0
                        text: dialog.choosingFolder ? "Aucun sous-dossier ici" : "Dossier vide"
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.fontSmall
                    }
                }
            }
        }
    }

    footer: Item {
        implicitHeight: buttons.implicitHeight + 16

        Row {
            anchors.left: parent.left
            anchors.leftMargin: 20
            anchors.verticalCenter: buttons.verticalCenter
            spacing: 16

            Row {
                spacing: 8

                NSwitch {
                    anchors.verticalCenter: parent.verticalCenter
                    checked: dialog.showHidden
                    onToggled: value => dialog.showHidden = value
                    Accessible.name: "Afficher les fichiers cachés"
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Fichiers cachés"
                    color: Theme.mutedTextColor
                    font.pixelSize: Theme.fontSmall
                }
            }

            Row {
                visible: dialog.patterns.length > 0 && !dialog.choosingFolder
                spacing: 8

                NSwitch {
                    anchors.verticalCenter: parent.verticalCenter
                    checked: dialog.showAll
                    onToggled: value => dialog.showAll = value
                    Accessible.name: "Afficher tous les fichiers"
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Tous les fichiers"
                    color: Theme.mutedTextColor
                    font.pixelSize: Theme.fontSmall
                }
            }
        }

        Row {
            id: buttons

            anchors.right: parent.right
            anchors.rightMargin: 20
            spacing: 8

            NButton {
                text: "Annuler"
                onClicked: dialog.close()
            }
            NButton {
                primary: true
                text: dialog.choosingFolder ? "Choisir"
                    : dialog.several ? (dialog.picked.length > 0 ? "Ajouter (" + dialog.picked.length + ")" : "Ajouter")
                    : "Ouvrir"
                enabled: dialog.choosingFolder || (dialog.several ? dialog.picked.length > 0 : list.count > 0)
                onClicked: dialog.accept()
            }
        }
    }
}
