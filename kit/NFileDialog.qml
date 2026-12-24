pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Sélecteur de fichiers Nashi, à la place des fenêtres du système : un
// fichier, plusieurs fichiers, un dossier, ou un nom pour enregistrer.
//
//   NFileDialog {
//       id: dialog
//       title: "Choisir une photo"
//       patterns: ["*.png", "*.jpg"]
//       onChosenUrls: urls => …       // ou onChosen: paths => … (chemins)
//   }
//   dialog.openFor("open", startFolder)
//   dialog.openFor("save", startFolder, "nom.txt")
//
// Centré sur la fenêtre par défaut.
NDialog {
    id: dialog

    // "open" (un fichier), "openMany" (plusieurs), "folder" ou "save"
    property string mode: "open"
    // Nom déjà présent : demande une confirmation avant d'écraser
    property bool confirmOverwrite: false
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
    readonly property bool saving: mode === "save"

    signal chosen(var paths)
    // Les mêmes choix en URL de fichier, pour les API qui en attendent
    signal chosenUrls(var urls)

    parent: Overlay.overlay
    anchors.centerIn: Overlay.overlay
    width: Math.min(720, (Overlay.overlay ? Overlay.overlay.width : 760) - 40)
    height: Math.min(520, (Overlay.overlay ? Overlay.overlay.height : 560) - 40)

    function openFor(kind, startFolder, name) {
        mode = kind
        folder = startFolder && FileBrowser.isDir(startFolder) ? startFolder : FileBrowser.homePath
        picked = []
        nameField.text = name ?? ""
        confirmOverwrite = false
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
        list.currentIndex = choosingFolder || saving ? -1 : 0
    }

    function finish(paths) {
        close()
        chosen(paths)
        chosenUrls(paths.map(path => FileBrowser.fileUrl(path)))
    }

    function toggle(path) {
        picked = picked.includes(path) ? picked.filter(p => p !== path) : picked.concat([path])
    }

    // Entrée : ouvre un dossier, sinon choisit
    function activate(entry) {
        if (entry.isDir && !choosingFolder) {
            go(entry.path)
        } else if (saving) {
            nameField.text = entry.name
            accept()
        } else {
            finish([entry.path])
        }
    }

    function accept() {
        if (saving) {
            const name = nameField.text.trim()
            if (name === "")
                return
            const path = FileBrowser.join(folder, name)
            if (FileBrowser.isDir(path)) {
                go(path)
                nameField.text = ""
                return
            }
            if (FileBrowser.exists(path) && !confirmOverwrite) {
                confirmOverwrite = true
                return
            }
            finish([path])
        } else if (choosingFolder) {
            const item = list.currentItem
            finish([item && list.currentIndex >= 0 ? item.modelData.path : folder])
        } else if (several && picked.length > 0) {
            finish(picked)
        } else if (list.currentItem) {
            activate(list.currentItem.modelData)
        }
    }

    title: saving ? qsTr("Enregistrer sous") : choosingFolder ? qsTr("Choisir un dossier")
        : several ? qsTr("Choisir des fichiers") : qsTr("Choisir un fichier")
    modal: true

    // Le fond assombri suit les coins arrondis de la fenêtre
    Overlay.modal: Rectangle {
        radius: Window.window && Window.window.visibility === Window.Windowed ? Theme.radiusLarge : 0
        color: Qt.rgba(0, 0, 0, 0.4)
    }
    focus: true
    onOpened: {
        refresh()
        if (saving) {
            nameField.forceActiveFocus()
            // Sélectionne le nom sans l'extension
            const dot = nameField.text.lastIndexOf(".")
            nameField.select(0, dot > 0 ? dot : nameField.text.length)
        } else {
            list.forceActiveFocus()
        }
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
                        Accessible.name: qsTr("Dossier parent")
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
                        placeholderText: qsTr("Filtrer")
                        Accessible.name: qsTr("Filtrer par nom")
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
                                else if (dialog.saving) {
                                    nameField.text = modelData.name
                                    dialog.confirmOverwrite = false
                                } else if (dialog.several && !modelData.isDir)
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
                        text: dialog.choosingFolder ? qsTr("Aucun sous-dossier ici") : qsTr("Dossier vide")
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.fontSmall
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: dialog.saving
            spacing: 8

            Text {
                text: qsTr("Nom")
                color: Theme.textColor
                font.pixelSize: Theme.scaled(13)
            }
            NTextField {
                id: nameField

                Layout.fillWidth: true
                inCard: true
                Accessible.name: qsTr("Nom du fichier")
                onTextChanged: dialog.confirmOverwrite = false
                onAccepted: dialog.accept()
            }
        }

        Text {
            Layout.fillWidth: true
            visible: dialog.confirmOverwrite
            textFormat: Text.PlainText
            text: qsTr("« %1 » existe déjà. Enregistrer de nouveau pour le remplacer.").arg(nameField.text.trim())
            color: Theme.dangerColor
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.Wrap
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
                    Accessible.name: qsTr("Afficher les fichiers cachés")
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("Fichiers cachés")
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
                    Accessible.name: qsTr("Afficher tous les fichiers")
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("Tous les fichiers")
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
                text: qsTr("Annuler")
                onClicked: dialog.close()
            }
            NButton {
                primary: true
                text: dialog.saving ? (dialog.confirmOverwrite ? qsTr("Remplacer") : qsTr("Enregistrer"))
                    : dialog.choosingFolder ? qsTr("Choisir")
                    : dialog.several ? (dialog.picked.length > 0 ? qsTr("Ajouter (%1)").arg(dialog.picked.length) : qsTr("Ajouter"))
                    : qsTr("Ouvrir")
                enabled: dialog.saving ? nameField.text.trim() !== ""
                    : dialog.choosingFolder || (dialog.several ? dialog.picked.length > 0 : list.count > 0)
                onClicked: dialog.accept()
            }
        }
    }
}
