pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiEditor

// Explorateur de projet (maquette : .ed-project). Avec un dossier :
// son arborescence ; sans dossier : les fichiers ouverts.
Rectangle {
    id: panel

    required property EditorBackend backend
    property string root: ""
    property bool showHidden: false
    // Vues des fichiers ouverts (name, path, dirty)
    property var openDocuments: []
    property int currentDocument: -1
    property string currentPath: ""

    // Lignes visibles de l'arbre : { name, path, isDir, depth, expanded }
    property var rows: []

    signal fileActivated(string path)
    signal documentActivated(int index)
    signal chooseFolder()
    signal closeFolder()

    function children(path, depth) {
        return backend.entries(path, "", showHidden).map(entry => ({
            name: entry.name, path: entry.path, isDir: entry.isDir, depth: depth, expanded: false
        }))
    }

    // Relit le disque en gardant les dossiers ouverts
    function refresh() {
        if (root === "") {
            rows = []
            return
        }
        const open = new Set(rows.filter(row => row.expanded).map(row => row.path))
        const build = (path, depth) => {
            let result = []
            for (const row of children(path, depth)) {
                result.push(row)
                if (row.isDir && open.has(row.path)) {
                    row.expanded = true
                    result = result.concat(build(row.path, depth + 1))
                }
            }
            return result
        }
        rows = build(root, 0)
    }

    function toggle(index) {
        const row = rows[index]
        const next = rows.slice()
        if (row.expanded) {
            let end = index + 1
            while (end < next.length && next[end].depth > row.depth)
                ++end
            next.splice(index + 1, end - index - 1)
        } else {
            next.splice(index + 1, 0, ...children(row.path, row.depth + 1))
        }
        next[index] = Object.assign({}, row, { expanded: !row.expanded })
        rows = next
    }

    onRootChanged: {
        rows = []
        refresh()
    }
    onShowHiddenChanged: refresh()

    color: "transparent"

    component Entry: ItemDelegate {
        id: entry

        property string label
        property string glyph
        property int depth: 0
        property bool current: false
        property bool marked: false
        // « ▸ » ou « ▾ » pour un dossier
        property string chevron: ""
        property bool inTree: false

        width: ListView.view ? ListView.view.width : implicitWidth
        leftPadding: 8 + depth * 14
        rightPadding: 8
        topPadding: 4
        bottomPadding: 4
        Accessible.name: label

        contentItem: RowLayout {
            spacing: 7

            // Toujours là, pour aligner fichiers et dossiers
            Text {
                visible: entry.inTree
                Layout.preferredWidth: 8
                text: entry.chevron
                color: Theme.mutedTextColor
                font.pixelSize: 10
            }
            NIcon {
                source: "qrc:/qt/qml/NashiKit/icons/" + entry.glyph + ".svg"
                tint: Theme.accentTextColor
                size: 15
            }
            Text {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                text: entry.label
                elide: Text.ElideRight
                color: Theme.textColor
                font.pixelSize: 13
                font.weight: entry.current ? Font.DemiBold : Font.Normal
            }
            Text {
                visible: entry.marked
                text: "●"
                color: Theme.accentTextColor
                font.pixelSize: 9
            }
        }

        background: Rectangle {
            radius: 9
            color: entry.current ? Theme.accentSoftColor
                : entry.hovered ? Theme.surfaceColor : "transparent"
            border.width: entry.visualFocus ? 2 : 0
            border.color: Theme.accentTextColor
        }
    }

    HoverHandler { id: panelHover }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 4
        spacing: 4

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 8
            spacing: 2
            // Relire et fermer : seulement quand la souris est dans le panneau
            property real actions: panelHover.hovered ? 1 : 0

            Text {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                text: panel.root === "" ? qsTr("EXPLORATEUR") : panel.backend.fileName(panel.root).toUpperCase() || "/"
                elide: Text.ElideRight
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
                font.weight: Font.DemiBold
                ToolTip.visible: panel.root !== "" && titleMouse.containsMouse
                ToolTip.text: panel.backend.displayPath(panel.root)

                MouseArea {
                    id: titleMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    acceptedButtons: Qt.NoButton
                }
            }
            ToolButton {
                visible: panel.root !== ""
                opacity: parent.actions
                text: "⟳"
                font.pixelSize: 14
                implicitWidth: 28
                implicitHeight: 28
                Accessible.name: qsTr("Relire le dossier")
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Relire le dossier")
                onClicked: panel.refresh()
                contentItem: Text { text: parent.text; color: Theme.mutedTextColor; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; font: parent.font }
                background: Rectangle { radius: 10; color: parent.hovered ? Theme.surfaceHoverColor : "transparent" }
            }
            ToolButton {
                visible: panel.root !== ""
                opacity: parent.actions
                text: qsTr("×")
                font.pixelSize: 15
                implicitWidth: 28
                implicitHeight: 28
                Accessible.name: qsTr("Fermer le dossier")
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Fermer le dossier")
                onClicked: panel.closeFolder()
                contentItem: Text { text: parent.text; color: Theme.mutedTextColor; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; font: parent.font }
                background: Rectangle { radius: 10; color: parent.hovered ? Theme.surfaceHoverColor : "transparent" }
            }
        }

        Entry {
            Layout.fillWidth: true
            visible: panel.root === ""
            label: qsTr("＋ Ouvrir un dossier")
            glyph: "place-folder"
            onClicked: panel.chooseFolder()
        }

        Text {
            Layout.leftMargin: 4
            Layout.topMargin: 6
            visible: panel.root === ""
            text: qsTr("FICHIERS OUVERTS")
            color: Theme.subtleTextColor
            font.pixelSize: Theme.fontCaption
            font.weight: Font.DemiBold
        }

        // Fichiers ouverts
        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: panel.root === ""
            clip: true
            spacing: 0
            boundsBehavior: Flickable.StopAtBounds
            model: panel.openDocuments
            ScrollBar.vertical: NScrollBar {}

            delegate: Entry {
                required property var modelData
                required property int index

                label: modelData.name
                glyph: "file-text"
                current: index === panel.currentDocument
                marked: modelData.dirty
                ToolTip.visible: hovered && modelData.path !== ""
                ToolTip.text: panel.backend.displayPath(modelData.path)
                onClicked: panel.documentActivated(index)
            }
        }

        // Arborescence du dossier
        ListView {
            id: tree

            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: panel.root !== ""
            clip: true
            spacing: 0
            boundsBehavior: Flickable.StopAtBounds
            model: panel.rows
            ScrollBar.vertical: NScrollBar {}

            delegate: Entry {
                required property var modelData
                required property int index

                label: modelData.name
                depth: modelData.depth
                glyph: modelData.isDir ? "place-folder" : "file-text"
                chevron: modelData.isDir ? (modelData.expanded ? "▾" : "▸") : ""
                inTree: true
                current: !modelData.isDir && modelData.path === panel.currentPath
                onClicked: modelData.isDir ? panel.toggle(index) : panel.fileActivated(modelData.path)
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 12
                visible: tree.count === 0
                text: qsTr("Dossier vide")
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }
        }
    }
}
