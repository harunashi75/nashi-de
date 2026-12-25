pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit
import NashiPlaces

// Un dossier en étalage : les dossiers sont des mots, plus grands quand on y
// va souvent ; les images et les documents montrent leur visage ; le reste
// tient en lignes. Ce qui sert souvent vient d'abord, puis tout, du plus récent
// au plus ancien (ou par nature). Prend toute la fenêtre, pour le dire en marge.
NList {
    id: view

    required property DirectoryModel directory
    // La fenêtre : la sélection, le curseur, les verbes
    required property var host
    required property ArchiveJobs jobs
    property bool shown: false
    // Rangé par moments, ce qui sert souvent en tête ; sinon par nature
    property bool byTime: true

    readonly property real page: host.pageWidth
    readonly property real side: (width - page) / 2
    readonly property int gap: 20

    // Les choses dessinées en ce moment
    property var items: []
    property int moved: 0
    property bool fresh: false
    // Les lignes telles qu'elles sont dessinées
    property string drawn: ""
    // adresse → visites, et la plus grande
    property var visits: ({})
    property int mostVisits: 0

    readonly property var columns: ({
        pictures: Math.max(2, Math.floor((page + gap) / (190 + gap))),
        documents: Math.max(2, Math.floor((page + gap) / (118 + gap))),
        rest: page >= Theme.scaled(640) ? 2 : 1,
    })

    function cell(band) {
        const n = columns[band]
        const space = band === "rest" ? 40 : gap
        return Math.floor((page - (n - 1) * space) / n)
    }

    function title(band) {
        switch (band) {
        case "folders": return qsTr("dossiers")
        case "pictures": return qsTr("images")
        case "documents": return qsTr("documents")
        }
        return qsTr("le reste")
    }

    // ------------------------------------------------------------
    // Les lignes suivent le dossier, une fois par rafale de changements
    // ------------------------------------------------------------

    function changed() {
        moved++
        Qt.callLater(rebuild)
    }

    function restart() {
        fresh = true
        changed()
    }

    function rebuild() {
        // Refaire les lignes effacerait le nom qu'on est en train d'écrire
        if (shown && host.renamingUrl !== "" && !fresh)
            return
        const often = shown && byTime ? PlaceLogic.oftenIn(directory.folder) : []
        const lines = shown ? directory.shelf(columns, byTime, often) : []
        const folders = urlsOf(lines.filter(line => line.band === "folders"))
        visits = folders.length > 0 ? PlaceLogic.visitsOf(folders) : {}
        mostVisits = Object.values(visits).reduce((most, n) => Math.max(most, n), 0)
        // Un fichier qui change sans changer de place ne redessine rien
        const layout = lines.map(line => [line.title, line.band, ...line.urls].join("\n")).join("\n\n")
        if (layout !== drawn)
            rows = lines
        drawn = layout
        if (fresh)
            toTop()
        fresh = false
    }

    onShownChanged: restart()
    onColumnsChanged: changed()
    onByTimeChanged: restart()

    Connections {
        target: view.directory
        function onLocationChanged() { view.restart() }
        function onSortChanged() { view.restart() }
        function onModelReset() { view.changed() }
        function onRowsInserted() { view.changed() }
        function onRowsRemoved() { view.changed() }
        // Un fichier modifié change de moment ; une vignette ne change rien
        function onDataChanged(from, to, roles) {
            if (view.byTime && roles.length === 0)
                view.changed()
        }
    }
    Connections {
        target: view.host
        function onRenamingUrlChanged() { view.changed() }
    }

    // ------------------------------------------------------------
    // L'ordre de l'étalage, qui n'est pas celui du dossier
    // ------------------------------------------------------------

    readonly property var order: orderOf(rows, moved)

    // Le dernier argument ne sert qu'à refaire le calcul quand il change
    function rowFor(url, moved) { return directory.rowForUrl(url) }
    function entryFor(row, stamp, moved) { return directory.entryAt(row) }
    function previewFor(row, stamp, moved) { return directory.previewAt(row) }
    function orderOf(lines, moved) {
        return urlsOf(lines).map(url => directory.rowForUrl(url)).filter(row => row >= 0)
    }

    function urlsOf(lines) {
        return [].concat(...lines.map(line => Array.from(line.urls)))
    }

    function itemFor(row) {
        return items.find(item => item.row === row) ?? null
    }

    // La chose sous un point de « from », ou rien
    function itemUnder(from, x, y) {
        return items.find(item => item.contains(item.mapFromItem(from, x, y))) ?? null
    }

    function reveal(row) {
        const url = directory.urlAt(row).toString()
        const line = rows.findIndex(line => Array.from(line.urls).some(other => other.toString() === url))
        if (line >= 0)
            positionViewAtIndex(line, ListView.Contain)
        // Une ligne plus haute que la vue (beaucoup de dossiers)
        const item = itemFor(row)
        if (!item)
            return
        const top = item.mapToItem(contentItem, 0, 0).y
        if (top < contentY)
            contentY = top - 12
        else if (top + item.height > contentY + height)
            contentY = top + item.height - height + 12
    }

    // La rangée où mène une flèche : la voisine dans l'ordre, ou la plus
    // proche à l'œil sur la ligne d'au-dessus ou d'au-dessous
    function neighbour(row, dx, dy) {
        const at = order.indexOf(row)
        if (at < 0)
            return order[0] ?? -1
        if (dx !== 0)
            return order[Math.max(0, Math.min(order.length - 1, at + dx))]
        reveal(row)
        const from = itemFor(row)
        if (!from)
            return order[Math.max(0, Math.min(order.length - 1, at + dy))]
        const here = from.mapToItem(contentItem, 0, 0)
        const middle = here.x + from.width / 2
        let best = null
        let bestY = 0
        let bestX = 0
        for (const item of items) {
            if (item.row < 0)
                continue
            const spot = item.mapToItem(contentItem, 0, 0)
            // Le bas des choses est aligné sur une même ligne
            const down = ((spot.y + item.height) - (here.y + from.height)) * dy
            if (down < 8)
                continue
            const across = Math.abs(spot.x + item.width / 2 - middle)
            if (!best || down < bestY - 8 || (down < bestY + 8 && across < bestX)) {
                best = item
                bestY = down
                bestX = across
            }
        }
        return best ? best.row : row
    }

    clip: true
    currentIndex: -1
    cacheBuffer: 400
    boundsBehavior: Flickable.StopAtBounds
    // Tout tient : les clics dans le vide vont à la surface
    interactive: contentHeight > height
    ScrollBar.vertical: NScrollBar {}

    delegate: Item {
        id: line

        required property var modelData
        readonly property string band: modelData.band

        width: ListView.view.width
        height: note.room + things.height + (modelData.last ? 38 : band === "rest" ? 0 : 22)

        // Le vide entre les choses
        TapHandler {
            onTapped: eventPoint => {
                if (!view.itemUnder(line, eventPoint.position.x, eventPoint.position.y))
                    view.host.clearSelection()
            }
        }

        Item {
            x: view.side
            width: view.page

            NMarginNote {
                id: note
                y: aside ? (line.band === "folders" ? 8 : line.band === "rest" ? 12 : 0) : 0
                text: line.modelData.first ? line.modelData.title || view.title(line.band) : ""
            }

            Flow {
                id: things

                y: note.room
                width: view.page
                spacing: line.band === "rest" || (line.band === "folders" && !line.modelData.flowing) ? 40
                    : line.band === "folders" ? 0 : view.gap

                Repeater {
                    model: line.modelData.urls
                    delegate: line.band === "folders" && line.modelData.flowing ? folder
                        : line.band === "pictures" ? picture : line.band === "documents" ? document : plain
                }
            }
        }
    }

    // Un dossier : un mot
    Component {
        id: folder

        ShelfItem {
            id: place

            required property url modelData
            // De 18 à 34 : la racine adoucit l'écart entre peu et souvent
            readonly property real weight: view.mostVisits > 0
                ? Math.sqrt((view.visits[url.toString()] ?? 0) / view.mostVisits) : 0.25

            url: modelData
            shelf: view
            width: Math.min(view.page, word.width + number.implicitWidth + 8 + 36)
            height: Theme.scaled(50)
            nameSpot: word

            Rectangle {
                x: -8
                y: 4
                width: parent.width - 20
                height: parent.height - 6
                radius: Theme.radiusSmall
                color: place.selected ? Theme.accentSofterColor : place.current ? Theme.veilColor : "transparent"
            }
            Text {
                id: word

                anchors.baseline: parent.top
                anchors.baselineOffset: Theme.scaled(37)
                width: Math.min(implicitWidth, view.page - number.implicitWidth - 50)
                textFormat: Text.PlainText
                elide: Text.ElideMiddle
                text: place.name
                color: place.renaming ? "transparent" : Theme.textColor
                font.pixelSize: Theme.scaled(Math.round(18 + 16 * place.weight))
                font.weight: Font.Light

                Rectangle {
                    y: word.baselineOffset + 6
                    width: parent.width
                    height: 1
                    color: Theme.accentColor
                    opacity: place.hovered ? 1 : 0
                    Behavior on opacity { NumberAnimation { duration: Theme.motionFast } }
                }
            }
            Text {
                id: number

                anchors.left: word.right
                anchors.leftMargin: 8
                anchors.baseline: word.baseline
                // « modified » : recompter quand le dossier change
                text: place.entry.modified ? Math.max(0, PlaceWords.count(place.url)) : ""
                color: Theme.subtleTextColor
                font.pixelSize: Theme.fontCaption
            }
        }
    }

    // Le nom sous une image ou un document
    component Caption: Text {
        id: caption

        required property ShelfItem of

        width: parent.width
        textFormat: Text.PlainText
        elide: Text.ElideMiddle
        text: of.name
        color: of.renaming ? "transparent" : of.hovered || of.selected || of.current ? Theme.textColor : Theme.mutedTextColor
        font.pixelSize: Theme.fontCaption
        Behavior on color { ColorAnimation { duration: Theme.motionFast } }
    }

    // Le visage d'une chose, posé au bas de son cadre, dans ses proportions
    component Face: Item {
        id: face

        required property ShelfItem of
        property string missing: ""
        // Le début d'un texte, écrit sur sa feuille
        property string words: ""
        property bool paper: false
        readonly property size natural: thumbnail.imageSize
        readonly property real scaling: thumbnail.hasImage
            ? Math.min(1, width / natural.width, height / natural.height) : 1

        Item {
            id: sheet

            readonly property bool blank: !thumbnail.hasImage

            anchors.bottom: parent.bottom
            anchors.bottomMargin: face.of.hovered ? 3 : 0
            width: blank ? parent.width : Math.round(face.natural.width * face.scaling)
            height: blank ? parent.height : Math.round(face.natural.height * face.scaling)
            Behavior on anchors.bottomMargin { NumberAnimation { duration: Theme.motionFast } }

            Rectangle {
                anchors.fill: parent
                visible: sheet.blank
                radius: face.paper ? 3 : Theme.radiusSmall
                color: Theme.surfaceColor
                border.width: face.paper ? 1 : 0
                border.color: Theme.lineColor

                Text {
                    anchors.centerIn: parent
                    visible: face.words === ""
                    text: face.missing
                    color: Theme.subtleTextColor
                    font.pixelSize: Theme.fontCaption
                }
                // Tout petit : c'est une allure, pas une lecture
                Text {
                    anchors.fill: parent
                    anchors.margins: 11
                    clip: true
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                    text: face.words
                    color: Theme.mutedTextColor
                    font.pixelSize: 7
                    lineHeight: 1.3
                }
            }
            FileThumbnail {
                id: thumbnail

                anchors.fill: parent
                radius: face.paper ? 3 : Theme.radiusSmall
                image: view.previewFor(face.of.row, face.of.stamp, view.moved)
                // Une page blanche éblouit la nuit
                opacity: face.paper && Theme.darkMode && !face.of.hovered && !face.of.selected ? 0.82 : 1
                Behavior on opacity { NumberAnimation { duration: Theme.motionFast } }
            }
            Rectangle {
                anchors.fill: parent
                anchors.margins: -5
                visible: face.of.selected || face.of.current
                radius: Theme.radiusSmall + 3
                color: "transparent"
                border.width: face.of.selected ? 2 : 1
                border.color: face.of.selected ? Theme.accentColor : Theme.outlineColor
            }
        }
    }

    function extension(name) {
        const dot = name.lastIndexOf(".")
        return dot > 0 ? name.slice(dot + 1).toLowerCase() : ""
    }

    Component {
        id: picture

        ShelfItem {
            id: image

            required property url modelData

            url: modelData
            shelf: view
            wantsPreview: true
            width: view.cell("pictures")
            height: Math.round(width * 0.68) + 8 + title.implicitHeight
            nameSpot: title

            Face {
                of: image
                width: parent.width
                height: Math.round(parent.width * 0.68)
                missing: view.extension(image.name)
            }
            Caption { id: title; of: image; anchors.bottom: parent.bottom }
        }
    }

    Component {
        id: document

        ShelfItem {
            id: sheet

            required property url modelData

            url: modelData
            shelf: view
            // « entry.modified » : relire quand le fichier change
            readonly property string words: entry.modified ? PlaceWords.excerpt(url) : ""

            wantsPreview: words === ""
            width: view.cell("documents")
            height: Math.round(width * 1.36) + 8 + title.implicitHeight
            nameSpot: title

            Face {
                of: sheet
                paper: true
                width: parent.width
                height: Math.round(parent.width * 1.36)
                missing: view.extension(sheet.name)
                words: sheet.words
            }
            Caption { id: title; of: sheet; anchors.bottom: parent.bottom }
        }
    }

    // Le reste (et les dossiers quand il y en a trop) : une ligne
    Component {
        id: plain

        ShelfItem {
            id: strip

            required property url modelData

            url: modelData
            shelf: view
            width: view.cell("rest")
            height: 40
            nameSpot: label

            Rectangle {
                anchors.fill: parent
                anchors.leftMargin: -8
                anchors.rightMargin: -8
                radius: Theme.radiusSmall
                color: strip.selected ? Theme.accentSofterColor
                    : strip.current || strip.hovered ? Theme.veilColor : "transparent"
            }
            Text {
                id: label

                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(implicitWidth, parent.width - about.implicitWidth - 20)
                textFormat: Text.PlainText
                elide: Text.ElideMiddle
                text: strip.name
                color: strip.renaming ? "transparent" : Theme.textColor
                font.pixelSize: Theme.scaled(strip.isDir ? 17 : 15)
                font.weight: strip.isDir ? Font.Light : Font.Normal
            }
            Text {
                id: about

                anchors.right: parent.right
                anchors.baseline: label.baseline
                visible: !strip.renaming
                textFormat: Text.PlainText
                text: strip.name === "" || strip.isDir ? "" : PlaceWords.size(strip.entry.bytes)
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }
            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: 1
                color: Theme.lineColor
            }
        }
    }
}
