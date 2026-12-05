pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiEditor

// Sélecteur de fichiers de Nashi Editor : ouvrir un fichier,
// enregistrer sous, ou choisir un dossier de projet
NDialog {
    id: dialog

    required property EditorBackend backend
    // "open", "save" ou "folder"
    property string mode: "open"
    property string folder: backend.homePath
    property bool showHidden: false
    // Nom déjà présent : demande une confirmation avant d'écraser
    property bool confirmOverwrite: false

    readonly property bool saving: mode === "save"
    readonly property bool choosingFolder: mode === "folder"
    readonly property string target: saving && nameField.text.trim() !== ""
        ? backend.join(folder, nameField.text.trim()) : ""

    signal chosen(string path)

    function openFor(kind, startFolder, name) {
        mode = kind
        folder = backend.isDir(startFolder) ? startFolder : backend.homePath
        nameField.text = name ?? ""
        confirmOverwrite = false
        open()
    }

    function go(path) {
        filter.text = ""
        folder = path
        refresh()
        if (!saving)
            list.forceActiveFocus()
    }

    function goUp() {
        if (folder !== "/")
            go(backend.parentFolder(folder))
    }

    function refresh() {
        let entries = backend.entries(folder, filter.text, showHidden)
        if (choosingFolder)
            entries = entries.filter(entry => entry.isDir)
        list.model = entries
        list.currentIndex = saving ? -1 : 0
    }

    function finish(path) {
        close()
        chosen(path)
    }

    function activate(entry) {
        if (entry.isDir) {
            go(entry.path)
            return
        }
        if (saving) {
            nameField.text = entry.name
            accept()
            return
        }
        finish(entry.path)
    }

    function accept() {
        if (saving) {
            const path = target
            if (path === "")
                return
            if (backend.isDir(path)) {
                go(path)
                nameField.text = ""
                return
            }
            if (backend.exists(path) && !confirmOverwrite) {
                confirmOverwrite = true
                return
            }
            finish(path)
        } else if (choosingFolder) {
            const item = list.currentItem
            finish(item && list.currentIndex >= 0 ? item.modelData.path : folder)
        } else if (list.currentItem) {
            activate(list.currentItem.modelData)
        }
    }

    title: saving ? "Enregistrer sous" : choosingFolder ? "Ouvrir un dossier" : "Ouvrir un fichier"
    modal: true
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
                    model: dialog.backend.places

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
                        text: dialog.backend.displayPath(dialog.folder)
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

                            width: list.width
                            padding: 8
                            Accessible.name: modelData.name
                            // Un clic ouvre un dossier ou sélectionne le fichier
                            onClicked: {
                                list.currentIndex = index
                                if (modelData.isDir && !dialog.choosingFolder) {
                                    dialog.go(modelData.path)
                                } else if (dialog.saving) {
                                    nameField.text = modelData.name
                                    dialog.confirmOverwrite = false
                                }
                            }
                            onDoubleClicked: dialog.activate(modelData)

                            contentItem: Row {
                                spacing: 10

                                NIcon {
                                    anchors.verticalCenter: parent.verticalCenter
                                    source: "qrc:/qt/qml/NashiKit/icons/"
                                        + (row.modelData.isDir ? "place-folder" : "file-text") + ".svg"
                                    tint: Theme.accentTextColor
                                    size: 18
                                }
                                Text {
                                    width: row.availableWidth - 28
                                    anchors.verticalCenter: parent.verticalCenter
                                    textFormat: Text.PlainText
                                    elide: Text.ElideMiddle
                                    text: row.modelData.name
                                    color: Theme.textColor
                                    font.pixelSize: Theme.fontBody
                                }
                            }

                            background: Rectangle {
                                radius: Theme.radiusMenuItem
                                color: row.ListView.isCurrentItem ? Theme.accentSoftColor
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

        RowLayout {
            Layout.fillWidth: true
            visible: dialog.saving
            spacing: 8

            Text {
                text: "Nom"
                color: Theme.textColor
                font.pixelSize: 13
            }
            NTextField {
                id: nameField

                Layout.fillWidth: true
                inCard: true
                Accessible.name: "Nom du fichier"
                onTextChanged: dialog.confirmOverwrite = false
                onAccepted: dialog.accept()
            }
        }

        Text {
            Layout.fillWidth: true
            visible: dialog.confirmOverwrite
            textFormat: Text.PlainText
            text: "« " + nameField.text.trim() + " » existe déjà. Enregistrer de nouveau pour le remplacer."
            color: Theme.dangerColor
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.Wrap
        }
    }

    footer: Item {
        implicitHeight: buttons.implicitHeight + 16

        NSwitchRow {
            anchors.left: parent.left
            anchors.leftMargin: 20
            anchors.verticalCenter: buttons.verticalCenter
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
                text: dialog.saving ? (dialog.confirmOverwrite ? "Remplacer" : "Enregistrer")
                    : dialog.choosingFolder ? "Choisir" : "Ouvrir"
                enabled: dialog.saving ? nameField.text.trim() !== ""
                    : dialog.choosingFolder || list.count > 0
                onClicked: dialog.accept()
            }
        }
    }

    component NSwitchRow: Row {
        spacing: 8

        NSwitch {
            id: hiddenSwitch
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
}
