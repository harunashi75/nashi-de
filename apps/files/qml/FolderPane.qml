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
    // « icons », « compact » ou « details »
    property string viewMode: "icons"
    property real zoom: 1
    readonly property bool listMode: viewMode === "details"
    readonly property bool rowMode: viewMode !== "icons"
    property bool showPreviews: true
    property alias directory: directory
    property var selectedRows: new Set()
    property int selectionAnchor: -1
    readonly property var selectedUrls: Array.from(selectedRows, row => directory.urlAt(row))
    readonly property string selectedName: selectedRows.size === 1
        ? directory.nameAt(selectedRows.values().next().value) : ""
    readonly property bool showSizeColumn: grid.width >= 300
    readonly property bool showDateColumn: grid.width >= 400
    readonly property real sizeColumnWidth: Math.min(105, grid.width * 0.2)
    readonly property real dateColumnWidth: Math.min(150, grid.width * 0.3)
    signal activated()
    signal closeRequested()
    signal contextRequested(url file, string name, bool isDirectory, var urls, real x, real y)
    signal backgroundContextRequested(real x, real y)
    signal error(string message)

    // Maquette : .folder-pane (liseré gris #8884, accent si active)
    radius: Theme.radiusCard
    color: Theme.surfaceColor
    border.width: paneDrop.containsDrag ? 2 : activePane && canClose ? 1 : 0
    border.color: paneDrop.containsDrag ? Theme.accentColor : Theme.withAlpha(Theme.accentColor, 0.7)

    Drag.dragType: Drag.Automatic
    Drag.source: dragSource
    Drag.supportedActions: Qt.CopyAction | Qt.MoveAction
    Drag.onDragFinished: pane.Drag.mimeData = ({})

    // Qt écarte les cibles descendantes de l’Item qui sert de source.
    QtObject { id: dragSource }

    function startFileDrag() {
        if (pane.Drag.active || !FileActions.canStartTransfer || selectedUrls.length === 0)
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

    // Sélection des tuiles touchées par le rectangle (coordonnées du contenu).
    // La géométrie est calculée : les entrées hors écran n’ont pas de delegate.
    function selectArea(area: rect, base: var, toggle: bool) {
        const columns = Math.max(1, Math.round(grid.width / grid.cellWidth))
        const inset = rowMode ? 1 : grid.tileMargin
        const selection = new Set(base)
        for (let i = 0; i < grid.count; ++i) {
            const x = (i % columns) * grid.cellWidth
            const y = grid.originY + Math.floor(i / columns) * grid.cellHeight
            if (area.x + area.width < x + inset || area.x > x + grid.cellWidth - inset
                    || area.y + area.height < y + inset || area.y > y + grid.cellHeight - inset)
                continue
            if (toggle && base.has(i))
                selection.delete(i)
            else
                selection.add(i)
        }
        selectedRows = selection
    }

    function setViewMode(mode: string) {
        viewMode = mode
        activateGrid()
        if (grid.currentIndex >= 0)
            grid.positionViewAtIndex(grid.currentIndex, GridView.Contain)
    }

    function sortBy(column: int) {
        setSort(column, directory.sortColumn === column && !directory.sortDescending)
    }

    function setSort(column: int, descending: bool) {
        activateGrid()
        const selection = selectedUrls
        const cursor = directory.urlAt(grid.currentIndex)
        const anchor = directory.urlAt(selectionAnchor)
        directory.sortBy(column, descending)
        selectedRows = new Set(selection.map(url => directory.rowForUrl(url)).filter(row => row >= 0))
        selectionAnchor = directory.rowForUrl(anchor)
        grid.currentIndex = directory.rowForUrl(cursor)
        if (grid.currentIndex >= 0)
            grid.positionViewAtIndex(grid.currentIndex, GridView.Contain)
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

    Connections {
        target: FileActions
        function onMountRemoved(folder) { directory.forgetMount(folder, FileActions.home) }
        function onTrashChanged() {
            if (directory.inTrash)
                directory.reload()
        }
    }

    component FileDropArea: DropArea {
        required property url destination

        enabled: FileActions.canStartTransfer
        onEntered: event => {
            event.accepted = event.hasUrls && FileActions.canDrop(event.urls, destination)
        }
        onDropped: event => {
            if (FileActions.drop(event.urls, destination, event.proposedAction))
                event.acceptProposedAction()
        }
    }

    component SortHeader: FilesButton {
        id: header

        required property int column
        required property string label
        readonly property bool sorted: directory.sortColumn === column
        property int alignment: Text.AlignLeft

        Layout.minimumWidth: 0
        implicitHeight: pane.compact ? 23 : 26
        radius: 6
        quiet: !sorted
        text: label + (sorted ? (directory.sortDescending ? " ↓" : " ↑") : "")
        Accessible.name: sorted ? (directory.sortDescending ? qsTr("%1, tri décroissant") : qsTr("%1, tri croissant")).arg(label) : label
        onClicked: pane.sortBy(column)

        contentItem: Text {
            text: header.text
            color: Theme.textColor
            font.pixelSize: 12
            font.weight: header.sorted ? Font.DemiBold : Font.Normal
            horizontalAlignment: header.alignment
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
    }

    component EntryIcon: Item {
        id: visual

        required property string iconName
        required property var preview
        required property int iconSize
        readonly property bool hasPreview: pane.showPreviews && thumbnail.hasImage

        // Dossiers et types de fichiers viennent du thème d'icônes, en couleurs
        NIcon {
            anchors.centerIn: parent
            name: visual.iconName
            tint: "transparent"
            horizontalPadding: 0
            size: visual.iconSize
            visible: !visual.hasPreview
        }

        FileThumbnail {
            id: thumbnail

            anchors.fill: parent
            image: visual.preview
            visible: visual.hasPreview
        }
    }

    component DetailsText: Text {
        id: details

        property string additionalDetails: ""

        textFormat: Text.PlainText
        color: Theme.mutedTextColor
        font.pixelSize: 11
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
        ToolTip.text: additionalDetails === "" ? text : text + "\n" + additionalDetails
        ToolTip.visible: (truncated || additionalDetails !== "") && valueHover.hovered
        ToolTip.delay: 500
        HoverHandler { id: valueHover }
    }

    FileDropArea {
        id: paneDrop

        anchors.fill: parent
        destination: directory.folder
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: pane.compact ? 8 : 14
        anchors.topMargin: pane.compact ? 8 : 12
        spacing: pane.compact && pane.rowMode ? 4 : 7

        RowLayout {
            Layout.fillWidth: true
            visible: pane.canClose
            spacing: 6

            Item { Layout.fillWidth: true }

            FilesButton {
                implicitWidth: 25
                implicitHeight: 24
                quiet: true
                text: qsTr("×")
                ToolTip.text: qsTr("Fermer cette vue")
                Accessible.name: ToolTip.text
                onClicked: pane.closeRequested()
            }

            TapHandler {
                acceptedButtons: Qt.LeftButton
                onTapped: pane.activateGrid()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 8
            Layout.rightMargin: 12
            spacing: 6
            visible: pane.listMode

            SortHeader {
                Layout.fillWidth: true
                column: DirectoryModel.Name
                label: qsTr("Nom")
            }
            SortHeader {
                visible: pane.showSizeColumn
                Layout.preferredWidth: pane.sizeColumnWidth
                column: DirectoryModel.Size
                label: qsTr("Taille")
                alignment: Text.AlignRight
            }
            SortHeader {
                visible: pane.showDateColumn
                Layout.preferredWidth: pane.dateColumnWidth
                column: DirectoryModel.Modified
                label: qsTr("Date")
                ToolTip.text: qsTr("Date de modification")
            }
            FilesButton {
                id: otherSort

                visible: !pane.showDateColumn
                implicitWidth: 44
                implicitHeight: pane.compact ? 23 : 26
                radius: 6
                quiet: true
                text: qsTr("Tri ▾")
                ToolTip.text: qsTr("Autres options de tri")
                Accessible.name: ToolTip.text
                onClicked: sortMenu.open()

                NMenu {
                    id: sortMenu

                    x: otherSort.width - width
                    y: otherSort.height

                    NMenuItem {
                        visible: !pane.showSizeColumn
                        height: visible ? implicitHeight : 0
                        text: qsTr("Taille") + (directory.sortColumn === DirectoryModel.Size
                            ? (directory.sortDescending ? " ↓" : " ↑") : "")
                        onTriggered: pane.sortBy(DirectoryModel.Size)
                    }
                    NMenuItem {
                        text: qsTr("Date de modification") + (directory.sortColumn === DirectoryModel.Modified
                            ? (directory.sortDescending ? " ↓" : " ↑") : "")
                        onTriggered: pane.sortBy(DirectoryModel.Modified)
                    }
                }
            }
        }

        GridView {
            id: grid

            Layout.fillWidth: true
            Layout.fillHeight: true
            // Mêmes tailles que Dolphin par défaut (64 px), réduites en vue compacte
            readonly property int iconExtent: Math.round((pane.compact ? 48 : 64) * pane.zoom)
            readonly property int rowIconExtent: Math.round(22 * pane.zoom)
            readonly property int tileMargin: 4
            readonly property real columnTarget: pane.viewMode === "compact" ? Math.round((pane.compact ? 150 : 190) * pane.zoom)
                : Math.round((pane.compact ? 92 : 120) * pane.zoom)
            cellWidth: pane.listMode ? width : width / Math.max(1, Math.floor(width / columnTarget))
            cellHeight: pane.rowMode ? Math.max(pane.compact ? 28 : 34, rowIconExtent + 10) : iconExtent + 54
            clip: true
            currentIndex: -1
            keyNavigationEnabled: false
            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: NScrollBar {}

            MouseArea {
                id: backgroundPointer

                property bool banding: false
                property point start
                property var baseSelection: new Set()
                property bool toggle: false

                // Rectangle tiré depuis le point de départ jusqu’au pointeur
                function updateBand() {
                    const x = Math.max(0, Math.min(width, mouseX)) + grid.contentX
                    const y = Math.max(0, Math.min(height, mouseY)) + grid.contentY
                    band.x = Math.min(start.x, x)
                    band.y = Math.min(start.y, y)
                    band.width = Math.abs(x - start.x)
                    band.height = Math.abs(y - start.y)
                    pane.selectArea(Qt.rect(band.x, band.y, band.width, band.height), baseSelection, toggle)
                }

                function endBand() {
                    if (banding && pane.selectedRows.size > 0)
                        pane.selectionAnchor = pane.selectedRows.values().next().value
                    banding = false
                }

                parent: grid.contentItem
                x: grid.contentX
                y: grid.contentY
                width: grid.width
                height: grid.height
                z: -1
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                preventStealing: true
                onPressed: mouse => {
                    pane.activateGrid()
                    if (mouse.button !== Qt.LeftButton)
                        return
                    toggle = (mouse.modifiers & Qt.ControlModifier) !== 0
                    if (!toggle && (mouse.modifiers & Qt.ShiftModifier) === 0)
                        pane.clearSelection()
                    baseSelection = new Set(pane.selectedRows)
                    start = Qt.point(mouse.x + grid.contentX, mouse.y + grid.contentY)
                }
                onPositionChanged: mouse => {
                    if ((pressedButtons & Qt.LeftButton) === 0)
                        return
                    const threshold = Application.styleHints.startDragDistance
                    if (!banding && Math.abs(mouse.x + grid.contentX - start.x) < threshold
                            && Math.abs(mouse.y + grid.contentY - start.y) < threshold)
                        return
                    banding = true
                    updateBand()
                }
                onReleased: endBand()
                onCanceled: endBand()
                onClicked: mouse => {
                    if (mouse.button === Qt.RightButton) {
                        pane.clearSelection()
                        const point = backgroundPointer.mapToItem(pane, mouse.x, mouse.y)
                        pane.backgroundContextRequested(point.x, point.y)
                    }
                }
            }

            // La vue peut aussi défiler à la molette pendant la sélection
            onContentYChanged: {
                if (backgroundPointer.banding)
                    Qt.callLater(() => {
                        if (backgroundPointer.banding)
                            backgroundPointer.updateBand()
                    })
            }

            // Défilement automatique quand le pointeur sort en haut ou en bas
            Timer {
                interval: 30
                repeat: true
                running: backgroundPointer.banding
                    && (backgroundPointer.mouseY < 0 || backgroundPointer.mouseY > grid.height)
                onTriggered: {
                    const overshoot = backgroundPointer.mouseY < 0
                        ? backgroundPointer.mouseY : backgroundPointer.mouseY - grid.height
                    const bottom = grid.originY + Math.max(0, grid.contentHeight - grid.height)
                    grid.contentY = Math.max(grid.originY,
                        Math.min(bottom, grid.contentY + Math.max(-24, Math.min(24, overshoot))))
                }
            }

            Rectangle {
                id: band

                parent: grid.contentItem
                z: 2
                visible: backgroundPointer.banding
                color: Theme.withAlpha(Theme.accentColor, 0.2)
                border.width: 1
                border.color: Theme.accentColor
                radius: 3
            }

            Keys.onPressed: event => {
                if (event.modifiers & Qt.AltModifier)
                    return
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
                else {
                    const point = grid.mapToItem(pane, grid.width / 2, 24)
                    pane.backgroundContextRequested(point.x, point.y)
                }
            }

            model: directory

            delegate: Item {
                id: entry

                required property int index
                required property string fileName
                required property url fileUrl
                required property bool isDirectory
                required property string iconName
                required property string sizeLabel
                required property string dateLabel
                required property var filePreview
                readonly property string hiddenDetails: [
                    pane.showSizeColumn ? "" : sizeLabel,
                    pane.showDateColumn ? "" : dateLabel
                ].filter(detail => detail !== "").join("\n")
                readonly property bool selected: pane.selectedRows.has(index)
                readonly property bool keyboardCurrent: grid.activeFocus && grid.currentIndex === index
                readonly property bool needsPreview: visible && pane.showPreviews && !isDirectory
                    && !directory.inTrash && y + height > grid.contentY && y < grid.contentY + grid.height

                width: grid.cellWidth
                height: grid.cellHeight

                onNeedsPreviewChanged: {
                    if (!needsPreview)
                        directory.cancelPreviewRequest(fileUrl)
                }

                Timer {
                    interval: 80
                    running: entry.needsPreview
                    onTriggered: directory.requestPreview(entry.fileUrl)
                }

                FileDropArea {
                    id: folderDrop

                    anchors.fill: tile
                    enabled: entry.isDirectory && FileActions.canStartTransfer
                    destination: entry.fileUrl
                }

                // Maquette : .file-grid .tile (surface, survol = liseré accent)
                Rectangle {
                    id: tile

                    anchors.fill: parent
                    anchors.leftMargin: pane.rowMode ? 2 : grid.tileMargin
                    anchors.rightMargin: anchors.leftMargin
                    anchors.topMargin: pane.rowMode ? 1 : grid.tileMargin
                    anchors.bottomMargin: anchors.topMargin
                    radius: pane.rowMode ? 10 : Theme.radiusControl
                    color: entry.selected || folderDrop.containsDrag ? Theme.accentSoftColor
                        : pointer.containsMouse ? Theme.surfaceHoverColor
                        : pane.rowMode ? "transparent" : Theme.panelColor
                    border.width: folderDrop.containsDrag ? 2
                        : entry.selected || entry.keyboardCurrent ? 1 : 0
                    border.color: Theme.accentColor

                    Loader {
                        anchors.fill: parent
                        sourceComponent: pane.listMode ? detailsRow : pane.rowMode ? compactRow : card
                    }

                    Component {
                        id: card

                        Item {
                            ColumnLayout {
                                anchors.centerIn: parent
                                width: parent.width - 8
                                spacing: 4

                                EntryIcon {
                                    Layout.alignment: Qt.AlignHCenter
                                    Layout.preferredWidth: hasPreview ? Math.min(grid.iconExtent + 16, tile.width - 8)
                                        : grid.iconExtent
                                    Layout.preferredHeight: grid.iconExtent
                                    iconName: entry.iconName
                                    iconSize: grid.iconExtent
                                    preview: entry.filePreview
                                }

                                Text {
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignHCenter
                                    textFormat: Text.PlainText
                                    text: entry.fileName
                                    color: Theme.textColor
                                    font.pixelSize: 12
                                    wrapMode: Text.Wrap
                                    maximumLineCount: 2
                                    elide: Text.ElideRight
                                }
                            }
                        }
                    }

                    Component {
                        id: compactRow

                        Item {
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 6
                                anchors.rightMargin: 8
                                spacing: 6

                                EntryIcon {
                                    Layout.preferredWidth: grid.rowIconExtent
                                    Layout.preferredHeight: grid.rowIconExtent
                                    iconName: entry.iconName
                                    iconSize: grid.rowIconExtent - 2
                                    preview: entry.filePreview
                                }
                                Text {
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 0
                                    textFormat: Text.PlainText
                                    text: entry.fileName
                                    color: Theme.textColor
                                    font.pixelSize: 12
                                    elide: Text.ElideMiddle
                                }
                            }
                        }
                    }

                    Component {
                        id: detailsRow

                        Item {
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 6
                                anchors.rightMargin: 10
                                spacing: 6

                                EntryIcon {
                                    Layout.preferredWidth: grid.rowIconExtent
                                    Layout.preferredHeight: grid.rowIconExtent
                                    iconName: entry.iconName
                                    iconSize: grid.rowIconExtent - 2
                                    preview: entry.filePreview
                                }
                                DetailsText {
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 0
                                    text: entry.fileName
                                    color: Theme.textColor
                                    font.pixelSize: 12
                                    elide: Text.ElideMiddle
                                    additionalDetails: entry.hiddenDetails
                                }
                                DetailsText {
                                    visible: pane.showSizeColumn
                                    Layout.preferredWidth: pane.sizeColumnWidth
                                    Layout.minimumWidth: 0
                                    text: entry.sizeLabel
                                    horizontalAlignment: Text.AlignRight
                                }
                                DetailsText {
                                    visible: pane.showDateColumn
                                    Layout.preferredWidth: pane.dateColumnWidth
                                    Layout.minimumWidth: 0
                                    text: entry.dateLabel
                                }
                            }
                        }
                    }
                }

                Accessible.role: Accessible.ListItem
                Accessible.name: fileName
                Accessible.description: pane.listMode ? hiddenDetails : ""
                Accessible.selected: selected
                Accessible.onPressAction: {
                    pane.activateGrid()
                    pane.selectRow(index, Qt.NoModifier)
                    pane.openEntry(fileUrl, isDirectory)
                }

                MouseArea {
                    id: pointer

                    anchors.fill: tile
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor

                    onClicked: mouse => {
                        if (mouse.button === Qt.RightButton) {
                            const point = pointer.mapToItem(entry, mouse.x, mouse.y)
                            pane.showContext(entry, point.x, point.y)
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

                    parent: tile
                    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                    target: null
                    enabled: !directory.inTrash && FileActions.canStartTransfer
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
                ? qsTr("%n élément(s) sélectionné(s)", "", pane.selectedRows.size)
                : grid.count > 0 ? qsTr("%n élément(s)", "", grid.count)
                : directory.search.trim() !== "" ? qsTr("0 élément · Aucun résultat")
                : directory.inTrash ? qsTr("0 élément · Corbeille vide") : qsTr("0 élément · Dossier vide")
            color: Theme.mutedTextColor
            font.pixelSize: 11
            elide: Text.ElideRight
        }
    }
}
