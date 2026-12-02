pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiFiles

Rectangle {
    id: pane

    required property url initialFolder
    property bool activePane: false
    property bool canClose: false
    property bool compact: false
    property alias directory: directory
    property var selectedRows: new Set()
    property int selectionAnchor: -1
    readonly property var selectedUrls: Array.from(selectedRows, row => directory.urlAt(row))
    readonly property string selectedName: selectedRows.size === 1
        ? directory.nameAt(selectedRows.values().next().value) : ""
    signal activated()
    signal closeRequested()
    signal contextRequested(url file, string name, bool isDirectory, var urls, real x, real y)
    signal error(string message)

    radius: 20
    color: Theme.panelColor
    border.width: activePane ? 2 : 1
    border.color: activePane || paneDrop.containsDrag ? Theme.accentColor : Theme.borderColor

    Drag.dragType: Drag.Automatic
    Drag.source: dragSource
    Drag.supportedActions: Qt.CopyAction | Qt.MoveAction
    Drag.onDragFinished: pane.Drag.mimeData = ({})

    // Qt écarte les cibles descendantes de l’Item qui sert de source.
    QtObject { id: dragSource }

    function startFileDrag() {
        if (pane.Drag.active || FileActions.busy || selectedUrls.length === 0)
            return
        pane.Drag.mimeData = { "text/uri-list": FileActions.uriList(selectedUrls) }
        pane.Drag.active = true
    }

    function activateGrid() {
        activated()
        grid.forceActiveFocus()
    }

    function clearSelection() {
        selectedRows = new Set()
        selectionAnchor = -1
        grid.currentIndex = -1
    }

    function selectRow(row: int, modifiers: int) {
        if (row < 0 || row >= grid.count)
            return
        const extend = (modifiers & Qt.ShiftModifier) !== 0
        const toggle = (modifiers & Qt.ControlModifier) !== 0
        const selection = new Set(toggle ? selectedRows : [])
        if (extend) {
            if (selectionAnchor < 0)
                selectionAnchor = row
            const last = Math.max(selectionAnchor, row)
            for (let i = Math.min(selectionAnchor, row); i <= last; ++i)
                selection.add(i)
        } else {
            selectionAnchor = row
            if (toggle && selection.has(row))
                selection.delete(row)
            else
                selection.add(row)
        }
        grid.currentIndex = row
        selectedRows = selection
    }

    function selectAll() {
        activateGrid()
        const selection = new Set()
        for (let i = 0; i < grid.count; ++i)
            selection.add(i)
        if (grid.currentIndex < 0 && grid.count > 0)
            grid.currentIndex = 0
        selectionAnchor = grid.currentIndex
        selectedRows = selection
    }

    function openEntry(file: url, isDirectory: bool) {
        if (isDirectory)
            directory.openFolder(file)
        else
            FileActions.openFile(file)
    }

    function showContext(entry, x: real, y: real) {
        activateGrid()
        if (!selectedRows.has(entry.index))
            selectRow(entry.index, Qt.NoModifier)
        grid.currentIndex = entry.index
        const point = entry.mapToItem(pane, x, y)
        contextRequested(entry.fileUrl, entry.fileName, entry.isDirectory, selectedUrls, point.x, point.y)
    }

    DirectoryModel {
        id: directory

        Component.onCompleted: openFolder(pane.initialFolder)
        onLocationChanged: {
            pane.clearSelection()
            grid.positionViewAtBeginning()
        }
        onModelReset: pane.clearSelection()
        onFailed: message => pane.error(message)
    }

    component FileDropArea: DropArea {
        required property url destination

        enabled: !FileActions.busy
        onEntered: event => {
            event.accepted = event.hasUrls && FileActions.canDrop(event.urls, destination)
        }
        onDropped: event => {
            if (FileActions.drop(event.urls, destination, event.proposedAction))
                event.acceptProposedAction()
        }
    }

    FileDropArea {
        id: paneDrop

        anchors.fill: parent
        destination: directory.folder
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: pane.compact ? 5 : 8
        spacing: 6

        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Text {
                Layout.fillWidth: true
                Layout.leftMargin: 5
                textFormat: Text.PlainText
                text: directory.folder.toString() === FileActions.home.toString() ? "Accueil" : directory.path
                color: pane.activePane ? Theme.textColor : Theme.mutedTextColor
                elide: Text.ElideMiddle
                font.weight: Font.Medium
                font.pixelSize: 12
                ToolTip.text: directory.path
                ToolTip.visible: headingHover.hovered && truncated
                ToolTip.delay: 500

                HoverHandler { id: headingHover }
            }

            FilesButton {
                visible: pane.canClose
                implicitWidth: 25
                implicitHeight: 24
                quiet: true
                text: "×"
                ToolTip.text: "Fermer cette vue"
                Accessible.name: ToolTip.text
                onClicked: pane.closeRequested()
            }

            TapHandler {
                acceptedButtons: Qt.LeftButton
                onTapped: pane.activateGrid()
            }
        }

        GridView {
            id: grid

            Layout.fillWidth: true
            Layout.fillHeight: true
            cellWidth: width / Math.max(1, Math.floor(width / (pane.compact ? 72 : 96)))
            cellHeight: 66
            clip: true
            currentIndex: -1
            keyNavigationEnabled: false
            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded; width: 6 }

            MouseArea {
                parent: grid.contentItem
                x: grid.contentX
                y: grid.contentY
                width: grid.width
                height: grid.height
                z: -1
                onClicked: {
                    pane.activateGrid()
                    pane.clearSelection()
                }
            }

            Keys.onPressed: event => {
                if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                    const entry = grid.currentItem
                    if (entry && pane.selectedRows.has(entry.index) && pane.selectedRows.size === 1)
                        pane.openEntry(entry.fileUrl, entry.isDirectory)
                } else if (event.key === Qt.Key_Space) {
                    pane.selectRow(grid.currentIndex, Qt.ControlModifier)
                } else if (event.key === Qt.Key_Escape) {
                    pane.clearSelection()
                } else {
                    const previous = grid.currentIndex
                    switch (event.key) {
                    case Qt.Key_Left: grid.moveCurrentIndexLeft(); break
                    case Qt.Key_Right: grid.moveCurrentIndexRight(); break
                    case Qt.Key_Up: grid.moveCurrentIndexUp(); break
                    case Qt.Key_Down: grid.moveCurrentIndexDown(); break
                    default: return
                    }
                    if (previous < 0 && grid.count > 0)
                        grid.currentIndex = 0
                    if ((event.modifiers & Qt.ControlModifier) === 0 || (event.modifiers & Qt.ShiftModifier))
                        pane.selectRow(grid.currentIndex, event.modifiers)
                }
                event.accepted = true
            }
            Keys.onMenuPressed: {
                if (grid.currentItem)
                    pane.showContext(grid.currentItem, grid.currentItem.width / 2, 24)
            }

            model: directory

            delegate: Item {
                id: entry

                required property int index
                required property string fileName
                required property url fileUrl
                required property bool isDirectory
                required property string iconName
                readonly property bool selected: pane.selectedRows.has(index)
                readonly property bool keyboardCurrent: grid.activeFocus && grid.currentIndex === index

                width: grid.cellWidth
                height: grid.cellHeight

                FileDropArea {
                    id: folderDrop

                    anchors.fill: parent
                    enabled: entry.isDirectory && !FileActions.busy
                    destination: entry.fileUrl
                }

                Rectangle {
                    anchors.fill: parent
                    anchors.margins: 3
                    radius: 13
                    color: entry.selected || folderDrop.containsDrag ? Theme.accentSoftColor : pointer.containsMouse ? Theme.surfaceHoverColor : Theme.surfaceColor
                    border.width: folderDrop.containsDrag ? 2
                        : entry.selected || entry.keyboardCurrent || pointer.containsMouse ? 1 : 0
                    border.color: Theme.accentColor

                    ColumnLayout {
                        anchors.centerIn: parent
                        width: parent.width - 12
                        spacing: 5

                        NIcon {
                            Layout.alignment: Qt.AlignHCenter
                            name: entry.iconName
                            tint: "transparent"
                            size: 24
                        }

                        Text {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            textFormat: Text.PlainText
                            text: entry.fileName
                            color: Theme.textColor
                            font.pixelSize: 12
                            elide: Text.ElideMiddle
                        }
                    }
                }

                Accessible.role: Accessible.ListItem
                Accessible.name: fileName
                Accessible.selected: selected
                Accessible.onPressAction: {
                    pane.activateGrid()
                    pane.selectRow(index, Qt.NoModifier)
                    pane.openEntry(fileUrl, isDirectory)
                }

                MouseArea {
                    id: pointer

                    anchors.fill: parent
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor

                    onClicked: mouse => {
                        if (mouse.button === Qt.RightButton) {
                            pane.showContext(entry, mouse.x, mouse.y)
                        } else {
                            pane.activateGrid()
                            pane.selectRow(entry.index, mouse.modifiers)
                        }
                    }
                    onDoubleClicked: mouse => {
                        if (mouse.button === Qt.LeftButton
                                && (mouse.modifiers & (Qt.ControlModifier | Qt.ShiftModifier)) === 0) {
                            pane.activateGrid()
                            pane.selectRow(entry.index, Qt.NoModifier)
                            pane.openEntry(entry.fileUrl, entry.isDirectory)
                        } else {
                            mouse.accepted = false
                        }
                    }
                }

                DragHandler {
                    id: dragHandler

                    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                    target: null
                    enabled: !FileActions.busy
                    onActiveChanged: {
                        if (!active)
                            return
                        pane.activateGrid()
                        if (!entry.selected)
                            pane.selectRow(entry.index, Qt.NoModifier)
                        Qt.callLater(() => {
                            if (dragHandler.active)
                                pane.startFileDrag()
                        })
                    }
                }
            }

        }

        Text {
            Layout.fillWidth: true
            Layout.leftMargin: 5
            text: pane.selectedRows.size > 0
                ? pane.selectedRows.size + (pane.selectedRows.size === 1 ? " élément sélectionné" : " éléments sélectionnés")
                : grid.count > 0 ? (grid.count + (grid.count === 1 ? " élément" : " éléments"))
                : (directory.search.trim() === "" ? "0 élément · Dossier vide" : "0 élément · Aucun résultat")
            color: Theme.mutedTextColor
            font.pixelSize: 11
            elide: Text.ElideRight
        }
    }
}
