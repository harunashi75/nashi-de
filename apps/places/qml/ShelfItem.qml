pragma ComponentBehavior: Bound

import QtQuick
import NashiKit
import NashiPlaces

// Une chose de l'étalage, quelle que soit sa forme : ce qu'elle est, si elle
// est choisie, et ses gestes. Un clic la choisit (un dossier s'ouvre), un
// double clic l'ouvre. Ses verbes sont au bas de la fenêtre et au clic droit.
Item {
    id: item

    required property url url
    required property ShelfView shelf
    // Une vignette à demander
    property bool wantsPreview: false
    // Où s'écrit le nouveau nom
    property Item nameSpot: item

    // « moved » : les rangées ont changé de place ; « stamp » : celle-ci a changé
    property int stamp: 0
    readonly property int row: shelf.rowFor(url, shelf.moved)
    readonly property var entry: shelf.entryFor(row, stamp, shelf.moved)
    readonly property string name: entry.name ?? ""
    readonly property bool isDir: entry.isDirectory ?? false
    readonly property var thing: shelf.host.folderThing(row)
    readonly property bool selected: shelf.host.selectedRows.has(row)
    readonly property bool current: row >= 0 && row === shelf.host.cursorRow
    readonly property bool renaming: name !== "" && shelf.host.renamingUrl === url.toString()
    readonly property alias hovered: hover.hovered
    readonly property real progress: shelf.jobs.progressFor(url)

    opacity: name.startsWith(".") ? 0.45 : 1

    Accessible.role: Accessible.ListItem
    Accessible.name: name
    Accessible.selected: selected
    Accessible.onPressAction: shelf.host.open(thing)

    function ask() {
        if (wantsPreview && row >= 0)
            shelf.directory.requestPreview(url)
    }

    // Le fichier a changé, ou sa vignette n'est plus gardée
    onEntryChanged: ask()

    Component.onCompleted: {
        shelf.items.push(item)
        ask()
    }
    Component.onDestruction: {
        const at = shelf.items.indexOf(item)
        if (at >= 0)
            shelf.items.splice(at, 1)
        if (wantsPreview)
            shelf.directory.cancelPreviewRequest(url)
    }

    Connections {
        target: item.shelf.directory
        function onDataChanged(from, to) {
            if (item.row < from.row || item.row > to.row)
                return
            item.stamp++
        }
    }

    function choose(modifiers) {
        shelf.host.pick(row, modifiers)
    }

    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
    TapHandler {
        id: tap

        enabled: !item.renaming
        onTapped: {
            const modifiers = tap.point.modifiers
            if (modifiers === Qt.NoModifier && (item.isDir || tap.tapCount === 2))
                item.shelf.host.open(item.thing)
            else if (tap.tapCount === 1 || modifiers !== Qt.NoModifier)
                item.choose(modifiers)
        }
    }
    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: eventPoint => {
            if (!item.selected)
                item.choose(Qt.NoModifier)
            item.shelf.host.showMenu(item.thing, eventPoint.position.x, eventPoint.position.y, item)
        }
    }
    DragHandler {
        target: null
        enabled: !item.renaming
        dragThreshold: 12
        onActiveChanged: {
            if (!active)
                return
            if (!item.selected)
                item.choose(Qt.NoModifier)
            item.shelf.host.startDrag(item.thing)
        }
    }

    // Déposer sur un dossier : dedans
    DropArea {
        anchors.fill: parent
        enabled: item.isDir && FileActions.canStartTransfer
        onEntered: event => {
            event.accepted = event.hasUrls && FileActions.canDrop(event.urls, item.url)
        }
        onDropped: event => {
            if (FileActions.drop(event.urls, item.url, event.proposedAction))
                event.acceptProposedAction()
        }
    }

    // Une opération en cours : un trait de lumière
    Rectangle {
        anchors.top: parent.bottom
        anchors.topMargin: 2
        visible: item.progress >= 0
        width: parent.width * Math.max(0, Math.min(1, item.progress))
        height: 1
        color: Theme.accentColor
    }

    Loader {
        active: item.renaming
        parent: item.nameSpot
        z: 2
        y: item.nameSpot ? (item.nameSpot.height - height) / 2 : 0

        sourceComponent: NTextField {
            width: Math.max(220, Math.min(420, item.width))
            text: item.name
            Accessible.name: qsTr("Nouveau nom")
            onAccepted: item.shelf.host.finishRename(item.url, item.name, text)
            Keys.onEscapePressed: item.shelf.host.finishRename(item.url, item.name, "")
            onActiveFocusChanged: if (!activeFocus && item.renaming) item.shelf.host.finishRename(item.url, item.name, "")
            Component.onCompleted: {
                forceActiveFocus()
                // Le nom sans son extension, comme partout
                const dot = item.name.lastIndexOf(".")
                select(0, dot > 0 && !item.isDir ? dot : item.name.length)
            }
        }
    }
}
