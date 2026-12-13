pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiEditor

// Le dossier à côté du texte, en Calme : des noms, sans icônes ni pastilles ;
// celui qu'on lit à l'encre, les autres pâles. Avec un dossier : son
// arborescence ; sans dossier : les fichiers ouverts.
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
                color: Theme.subtleTextColor
                font.pixelSize: 10
            }
            Text {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                text: entry.label
                elide: Text.ElideRight
                color: entry.current || entry.hovered ? Theme.textColor : Theme.mutedTextColor
                font.pixelSize: 13
                Behavior on color { ColorAnimation { duration: Theme.motionFast } }
            }
            Text {
                visible: entry.marked
                text: "•"
                color: Theme.mutedTextColor
                font.pixelSize: 12
            }
        }

        background: Rectangle {
            radius: 6
            color: entry.current ? Theme.withAlpha(Theme.textColor, 0.045) : "transparent"
            border.width: entry.visualFocus ? 1 : 0
            border.color: Theme.lineColor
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
                text: panel.root === "" ? qsTr("aucun dossier") : panel.backend.fileName(panel.root) || "/"
                elide: Text.ElideRight
                color: Theme.subtleTextColor
                font.pixelSize: Theme.fontSmall
                ToolTip.visible: panel.root !== "" && titleMouse.containsMouse
                ToolTip.text: panel.backend.displayPath(panel.root)

                MouseArea {
                    id: titleMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    acceptedButtons: Qt.NoButton
                }
            }
            Text {
                visible: panel.root !== ""
                opacity: parent.actions
                text: qsTr("relis")
                color: relireMouse.containsMouse ? Theme.textColor : Theme.subtleTextColor
                font.pixelSize: Theme.fontSmall
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Relire le dossier")
                MouseArea { id: relireMouse; anchors.fill: parent; anchors.margins: -5; hoverEnabled: true; onClicked: panel.refresh() }
            }
            Text {
                Layout.leftMargin: 12
                Layout.rightMargin: 6
                visible: panel.root !== ""
                opacity: parent.actions
                text: qsTr("ferme")
                color: fermerMouse.containsMouse ? Theme.textColor : Theme.subtleTextColor
                font.pixelSize: Theme.fontSmall
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Fermer le dossier")
                MouseArea { id: fermerMouse; anchors.fill: parent; anchors.margins: -5; hoverEnabled: true; onClicked: panel.closeFolder() }
            }
        }

        Entry {
            Layout.fillWidth: true
            visible: panel.root === ""
            label: qsTr("ouvre un dossier…")
            onClicked: panel.chooseFolder()
        }

        Text {
            Layout.leftMargin: 4
            Layout.topMargin: 6
            visible: panel.root === ""
            text: qsTr("ouverts")
            color: Theme.subtleTextColor
            font.pixelSize: Theme.fontSmall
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
                chevron: modelData.isDir ? (modelData.expanded ? "▾" : "▸") : ""
                inTree: true
                current: !modelData.isDir && modelData.path === panel.currentPath
                onClicked: modelData.isDir ? panel.toggle(index) : panel.fileActivated(modelData.path)
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 12
                visible: tree.count === 0
                text: qsTr("rien ici")
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }
        }
    }
}
