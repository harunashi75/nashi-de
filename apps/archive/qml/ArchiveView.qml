pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiArchive

// Contenu d'une archive ouverte : dossier courant, sélection, extraction
ColumnLayout {
    id: view

    required property ArchiveSession session

    property var selectedPaths: []
    property var pendingPaths: []

    signal openRequested()
    signal composeRequested()

    spacing: 10

    // Une autre archive ou un autre dossier : la sélection n'a plus de sens
    Connections {
        target: view.session

        function onFolderChanged() { view.selectedPaths = [] }
    }

    function toggle(path, additive) {
        if (!additive) {
            selectedPaths = selectedPaths.length === 1 && selectedPaths[0] === path ? [] : [path]
            return
        }
        selectedPaths = selectedPaths.includes(path)
            ? selectedPaths.filter(p => p !== path) : selectedPaths.concat([path])
    }

    NFileDialog {
        id: destinationDialog

        parent: Overlay.overlay
        anchors.centerIn: Overlay.overlay
        width: Math.min(720, Overlay.overlay ? Overlay.overlay.width - 40 : 720)
        height: Math.min(520, Overlay.overlay ? Overlay.overlay.height - 40 : 520)
        title: qsTr("Extraire vers…")
        onChosen: paths => view.session.extract(view.session.fileUrl(paths[0]), view.pendingPaths, false)
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        NButton {
            text: qsTr("Extraire ici")
            primary: true
            enabled: !view.session.busy
            onClicked: view.session.extractHere()
        }
        NButton {
            text: view.selectedPaths.length > 0 ? qsTr("Extraire la sélection…") : qsTr("Extraire vers…")
            enabled: !view.session.busy
            onClicked: {
                view.pendingPaths = view.selectedPaths
                destinationDialog.openFor("folder", view.session.archivePath.slice(0, view.session.archivePath.lastIndexOf("/")))
            }
        }
        Item { Layout.fillWidth: true }
        NButton { text: qsTr("Ouvrir…"); onClicked: view.openRequested() }
        NButton { text: qsTr("Nouvelle"); onClicked: view.composeRequested() }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        NButton {
            visible: view.session.folder !== ""
            text: "←"
            Accessible.name: qsTr("Dossier parent")
            onClicked: view.session.up()
        }
        Text {
            Layout.fillWidth: true
            textFormat: Text.PlainText
            text: view.session.folder === "" ? qsTr("Contenu de l’archive") : view.session.folder
            color: Theme.textColor
            font.pixelSize: 15
            font.weight: Font.DemiBold
            elide: Text.ElideMiddle
        }
        Text {
            visible: view.session.needsPassword
            text: qsTr("🔒 protégée")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontCaption
        }
        Text {
            text: qsTr("%n fichier(s)", "", view.session.fileCount)
                + " · " + view.session.sizeText(view.session.totalSize)
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontCaption
        }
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
            model: view.session.rows
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: NScrollBar {}

            delegate: Rectangle {
                id: row

                required property var modelData
                readonly property bool picked: view.selectedPaths.includes(modelData.path)

                width: list.width
                height: 40
                radius: Theme.radiusControl - 4
                color: picked ? Theme.accentSoftColor : (hover.hovered ? Theme.surfaceHoverColor : "transparent")

                Accessible.role: Accessible.ListItem
                Accessible.name: modelData.name

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 10

                    NIcon {
                        name: row.modelData.isDir ? "folder" : "text-x-generic"
                        size: 18
                        tint: row.modelData.isDir ? Theme.accentColor : Theme.mutedTextColor
                    }
                    Text {
                        Layout.fillWidth: true
                        textFormat: Text.PlainText
                        text: row.modelData.name
                        color: Theme.textColor
                        font.pixelSize: 13
                        elide: Text.ElideMiddle
                    }
                    Text {
                        text: row.modelData.sizeText
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.fontCaption
                    }
                    Text {
                        Layout.preferredWidth: 110
                        horizontalAlignment: Text.AlignRight
                        text: row.modelData.modified
                        color: Theme.subtleTextColor
                        font.pixelSize: Theme.fontCaption
                        visible: view.width > 560
                        elide: Text.ElideRight
                    }
                }

                HoverHandler { id: hover }
                TapHandler {
                    onTapped: (point, button) => view.toggle(row.modelData.path,
                        point.modifiers & (Qt.ControlModifier | Qt.ShiftModifier))
                    onDoubleTapped: if (row.modelData.isDir) view.session.enter(row.modelData.path)
                }
            }

            Text {
                anchors.centerIn: parent
                visible: list.count === 0
                text: qsTr("Dossier vide")
                color: Theme.mutedTextColor
                font.pixelSize: 13
            }
        }
    }
}
