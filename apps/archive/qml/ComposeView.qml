pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiArchive

// Nouvelle archive : fichiers rassemblés, nom, format et dossier
ColumnLayout {
    id: view

    required property ArchiveSession session

    property url destination: ""

    signal addFiles()
    signal addFolder()
    signal cancelled()

    spacing: 10

    Connections {
        target: view.session

        function onStagedChanged() {
            if (view.session.staged.length > 0 && nameField.text === "")
                nameField.text = view.session.suggestedName()
            if (view.session.staged.length === 0)
                nameField.text = ""
        }
    }

    Component.onCompleted: {
        if (view.session.staged.length > 0)
            nameField.text = view.session.suggestedName()
    }

    NFileDialog {
        id: destinationDialog

        parent: Overlay.overlay
        anchors.centerIn: Overlay.overlay
        width: Math.min(720, Overlay.overlay ? Overlay.overlay.width - 40 : 720)
        height: Math.min(520, Overlay.overlay ? Overlay.overlay.height - 40 : 520)
        title: qsTr("Enregistrer l’archive dans…")
        onChosen: paths => view.destination = view.session.fileUrl(paths[0])
    }

    function folderOf(path) {
        return path.slice(0, Math.max(path.lastIndexOf("/"), 1))
    }

    // Dossier de l'archive : choisi, sinon celui du premier fichier
    readonly property url target: destination.toString() !== "" ? destination
        : (session.staged.length > 0 ? session.fileUrl(folderOf(session.staged[0])) : "")

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        Text {
            Layout.fillWidth: true
            text: qsTr("Nouvelle archive")
            color: Theme.textColor
            font.pixelSize: 15
            font.weight: Font.DemiBold
        }
        NButton { text: qsTr("Ajouter des fichiers…"); onClicked: view.addFiles() }
        NButton { text: qsTr("Ajouter un dossier…"); onClicked: view.addFolder() }
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.fillHeight: true
        radius: Theme.radiusCard
        color: Theme.surfaceColor
        clip: true

        ListView {
            id: list

            anchors.fill: parent
            anchors.margins: 6
            clip: true
            model: view.session.staged
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: NScrollBar {}

            delegate: Rectangle {
                id: row

                required property string modelData
                required property int index

                width: list.width
                height: 40
                radius: Theme.radiusControl - 4
                color: hover.hovered ? Theme.surfaceHoverColor : "transparent"

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 8
                    spacing: 10

                    Text {
                        Layout.fillWidth: true
                        textFormat: Text.PlainText
                        text: row.modelData.split("/").pop()
                        color: Theme.textColor
                        font.pixelSize: 13
                        elide: Text.ElideMiddle
                    }
                    Text {
                        Layout.maximumWidth: 220
                        textFormat: Text.PlainText
                        text: view.folderOf(row.modelData)
                        color: Theme.subtleTextColor
                        font.pixelSize: Theme.fontCaption
                        elide: Text.ElideMiddle
                        visible: view.width > 520
                    }
                    NButton {
                        text: qsTr("Retirer")
                        onClicked: view.session.unstage(row.index)
                    }
                }

                HoverHandler { id: hover }
            }

            Text {
                anchors.centerIn: parent
                visible: list.count === 0
                text: qsTr("Glissez des fichiers ici ou ajoutez-en.")
                color: Theme.mutedTextColor
                font.pixelSize: 13
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        NTextField {
            id: nameField

            Layout.fillWidth: true
            placeholderText: qsTr("Nom de l’archive")
            Accessible.name: qsTr("Nom de l’archive")
        }
        NComboBox {
            id: formatBox

            Layout.preferredWidth: 220
            model: view.session.formats
            textRole: "label"
            valueRole: "id"
            Accessible.name: qsTr("Format")
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        NButton {
            text: qsTr("Dossier : %1").arg(view.target.toString().split("/").pop())
            onClicked: destinationDialog.openFor("folder", decodeURIComponent(view.target.toString().replace("file://", "")))
        }
        Item { Layout.fillWidth: true }
        NButton { text: qsTr("Annuler"); onClicked: view.cancelled() }
        NButton {
            text: qsTr("Créer l’archive")
            primary: true
            enabled: !view.session.busy && view.session.staged.length > 0 && nameField.text.trim() !== ""
            onClicked: view.session.createArchive(view.target, nameField.text, formatBox.currentValue)
        }
    }
}
