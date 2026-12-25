pragma ComponentBehavior: Bound

import QtCore
import QtQuick
import QtQuick.Controls
import NashiKit
import NashiReader

// Ouvrir, en étalage (comme un dossier dans Lieux) : les endroits et les
// dossiers sont des mots, les pages, les images et les films montrent leur
// visage. Taper filtre ; Retour arrière remonte ; Échap renonce.
Popup {
    id: shelf

    // « page », « image », « film », « subtitles », ou « any » : tout ce que
    // le Lecteur sait ouvrir, plusieurs à la fois avec Ctrl
    property string kind: "any"
    readonly property PdfFolder pdfs: PdfFolder {}
    readonly property PhotoFolder photos: PhotoFolder {}
    readonly property MediaFolder films: MediaFolder {}
    property url folder: StandardPaths.writableLocation(kind === "image" ? StandardPaths.PicturesLocation
        : kind === "film" ? StandardPaths.MusicLocation : StandardPaths.HomeLocation)
    property string filter: ""
    property var picked: []
    property int cursor: -1

    readonly property bool several: kind === "any"
    readonly property real page: Math.min(840, width - 2 * (width < 700 ? 28 : 56))
    readonly property real side: (width - page) / 2
    readonly property int gap: 20

    // Un fichier, ou un dossier entier à lire
    signal chosen(url file)
    signal chosenSeveral(var files)

    readonly property var places: {
        const all = [
            [qsTr("Accueil"), StandardPaths.HomeLocation],
            [qsTr("Bureau"), StandardPaths.DesktopLocation],
            [qsTr("Documents"), StandardPaths.DocumentsLocation],
            [qsTr("Téléchargements"), StandardPaths.DownloadLocation],
        ]
        if (kind === "image" || kind === "any")
            all.push([qsTr("Images"), StandardPaths.PicturesLocation])
        if (kind === "film" || kind === "any" || kind === "subtitles")
            all.push([qsTr("Musique"), StandardPaths.MusicLocation], [qsTr("Vidéos"), StandardPaths.MoviesLocation])
        const seen = []
        const found = []
        for (const [name, location] of all) {
            const url = StandardPaths.writableLocation(location)
            const path = shelf.pdfs.path(url)
            // Un endroit absent est rendu comme le dossier personnel
            if (path === "" || seen.includes(path) || !FileBrowser.isDir(path))
                continue
            seen.push(path)
            found.push({ name: name, url: url })
        }
        // Racine : donne aussi accès aux clés USB (/run/media)
        found.push({ name: qsTr("Ordinateur"), url: "file:///" })
        return found
    }

    // ------------------------------------------------------------
    // Ce qu'il y a dans le dossier
    // ------------------------------------------------------------

    property var things: []
    // adresse → visites (la mémoire de Nashi), et la plus grande
    property var visits: ({})
    property int mostVisits: 0
    readonly property var lines: linesOf(things, page)
    // Les choses dans l'ordre où on les voit : { thing, line, column }
    readonly property var order: {
        const all = []
        lines.forEach((line, row) => line.things.forEach((thing, column) =>
            all.push({ thing: thing, line: row, column: column })))
        return all
    }

    // La forme d'un fichier : une page, une image, un film, ou une ligne
    function shapeOf(entry, from) {
        if (entry.isDir)
            return "folder"
        if (from !== "film")
            return from
        if (entry.isSubtitle)
            return "subtitle"
        return entry.isAudio ? "sound" : /\.(m3u8?|pls)$/i.test(entry.name) ? "playlist" : "film"
    }

    function read() {
        const sources = kind === "any" ? ["page", "image", "film"] : [kind === "subtitles" ? "film" : kind]
        const found = []
        const seen = new Set()
        for (const from of sources) {
            const entries = from === "page" ? shelf.pdfs.entries(folder, filter)
                : from === "image" ? shelf.photos.entries(folder, filter)
                : shelf.films.entries(folder, filter, kind === "subtitles")
            for (const entry of entries) {
                const key = entry.url.toString()
                if (seen.has(key))
                    continue
                seen.add(key)
                found.push({ name: entry.name, url: entry.url, shape: shapeOf(entry, from) })
            }
        }
        if (kind === "any") {
            // Les pages .odt et les tableaux .ods : l'Atelier les ouvrira
            for (const entry of FileBrowser.entries(shelf.pdfs.path(folder), filter, false, ["*.odt", "*.ods"])) {
                if (!entry.isDir)
                    found.push({ name: entry.name, url: FileBrowser.fileUrl(entry.path), shape: "page" })
            }
        }
        const folders = found.filter(thing => thing.shape === "folder").map(thing => thing.url)
        visits = folders.length > 0 ? PlaceLogic.visitsOf(folders) : {}
        mostVisits = Object.values(visits).reduce((most, n) => Math.max(most, n), 0)
        things = found
        // Filtrer vise la première chose ; sinon le clavier n'est nulle part
        cursor = filter !== "" && order.length > 0 ? 0 : -1
    }

    function linesOf(things, page) {
        const titles = { folder: qsTr("dossiers"), page: qsTr("à lire"), image: qsTr("images"), film: qsTr("films"),
            sound: qsTr("à écouter"), playlist: qsTr("listes"), subtitle: qsTr("sous-titres") }
        const fit = (cell, gap) => Math.max(2, Math.floor((page + gap) / (cell + gap)))
        const lines = []
        for (const shape of ["folder", "page", "image", "film", "sound", "playlist", "subtitle"]) {
            const all = things.filter(thing => thing.shape === shape)
            // Des centaines de dossiers : en colonnes, la liste ne dessine que ce qu'on voit
            const flowing = shape === "folder" && all.length <= 40
            const columns = flowing ? all.length
                : shape === "page" ? fit(118, gap)
                : shape === "image" || shape === "film" ? fit(190, gap)
                : shape === "folder" ? 3 : page >= Theme.scaled(640) ? 2 : 1
            for (let i = 0; i < all.length; i += columns) {
                lines.push({ shape: shape, title: i === 0 ? titles[shape] : "", columns: columns,
                    flowing: flowing, things: all.slice(i, i + columns), last: i + columns >= all.length })
            }
        }
        return lines
    }

    function go(url) {
        filter = ""
        picked = []
        folder = url
        read()
        view.toTop()
        surface.forceActiveFocus()
    }

    function goUp() {
        if (shelf.pdfs.path(folder) !== "/")
            go(shelf.pdfs.parentFolder(folder))
    }

    function activate(thing) {
        if (thing.shape === "folder") {
            go(thing.url)
            return
        }
        if (picked.length > 0) {
            finish()
            return
        }
        close()
        if (several)
            chosenSeveral([thing.url])
        else
            chosen(thing.url)
    }

    function finish() {
        const files = picked
        close()
        chosenSeveral(files)
    }

    function toggle(thing) {
        const url = thing.url.toString()
        picked = picked.some(other => other.toString() === url)
            ? picked.filter(other => other.toString() !== url) : picked.concat([thing.url])
    }

    function press(thing, modifiers) {
        if (several && thing.shape !== "folder" && (picked.length > 0 || (modifiers & Qt.ControlModifier)))
            toggle(thing)
        else
            activate(thing)
    }

    // Où mène une flèche
    function step(dx, dy) {
        if (order.length === 0)
            return
        if (cursor < 0) {
            cursor = 0
        } else if (dx !== 0) {
            cursor = Math.max(0, Math.min(order.length - 1, cursor + dx))
        } else {
            const from = order[cursor]
            const row = from.line + dy
            if (row < 0 || row >= lines.length)
                return
            const column = lines[from.line].flowing || lines[row].flowing ? 0
                : Math.min(from.column, lines[row].things.length - 1)
            cursor = order.findIndex(spot => spot.line === row && spot.column === column)
        }
        view.positionViewAtIndex(order[cursor].line, ListView.Contain)
    }

    parent: Overlay.overlay
    x: 0
    y: 0
    width: parent?.width ?? 0
    height: parent?.height ?? 0
    padding: 0
    modal: true
    focus: true
    closePolicy: Popup.NoAutoClose

    onAboutToShow: {
        filter = ""
        picked = []
        read()
        view.toTop()
    }
    onOpened: surface.forceActiveFocus()

    enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.motionFast } }
    exit: Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Theme.motionFast } }

    Overlay.modal: Item {}

    background: Rectangle {
        color: Theme.windowColor
        radius: Window.window && Window.window.visibility === Window.Windowed ? Theme.radiusLarge : 0
        border.width: radius > 0 ? 1 : 0
        border.color: Theme.lineColor
    }

    component Word: Text {
        id: word

        property bool on: false
        signal clicked()

        textFormat: Text.PlainText
        color: on || press.lit ? Theme.textColor : Theme.mutedTextColor
        font.pixelSize: Theme.scaled(15)

        NPress { id: press; onClicked: word.clicked() }
        Rectangle {
            y: parent.height + 3
            width: parent.width
            height: 1
            visible: word.on
            color: Theme.accentColor
        }
    }

    // Ce que toutes les choses ont en commun
    component Thing: Item {
        id: thing

        required property var modelData
        required property int index
        property int row: -1
        readonly property string name: modelData.name
        readonly property bool hovered: hover.hovered
        readonly property bool selected: shelf.picked.some(url => url.toString() === modelData.url.toString())
        readonly property bool current: {
            const spot = shelf.order[shelf.cursor]
            return !!spot && spot.line === row && spot.column === index
        }

        Accessible.role: Accessible.Button
        Accessible.name: name
        Accessible.onPressAction: shelf.press(modelData, Qt.NoModifier)

        HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
        TapHandler {
            onTapped: shelf.press(thing.modelData, point.modifiers)
        }
    }

    contentItem: FocusScope {
        id: surface

        focus: true

        Keys.onPressed: event => {
            const plain = !(event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))
            if (event.key === Qt.Key_Escape) {
                if (shelf.filter !== "") {
                    shelf.filter = ""
                    shelf.read()
                } else {
                    shelf.close()
                }
            } else if (event.key === Qt.Key_Backspace) {
                if (shelf.filter !== "") {
                    shelf.filter = shelf.filter.slice(0, -1)
                    shelf.read()
                } else {
                    shelf.goUp()
                }
            } else if (event.key === Qt.Key_Left && plain) {
                shelf.step(-1, 0)
            } else if (event.key === Qt.Key_Right && plain) {
                shelf.step(1, 0)
            } else if (event.key === Qt.Key_Up && plain) {
                shelf.step(0, -1)
            } else if (event.key === Qt.Key_Down && plain) {
                shelf.step(0, 1)
            } else if (event.key === Qt.Key_Up && (event.modifiers & Qt.AltModifier)) {
                shelf.goUp()
            } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                const spot = shelf.order[shelf.cursor]
                if (shelf.picked.length > 0)
                    shelf.finish()
                else if (spot)
                    shelf.activate(spot.thing)
            } else if (event.text.length === 1 && event.text >= " " && plain) {
                shelf.filter += event.text
                shelf.read()
                view.toTop()
            } else {
                return
            }
            event.accepted = true
        }

        TapHandler { onTapped: surface.forceActiveFocus() }

        Column {
            id: head

            x: shelf.side
            y: 24
            width: shelf.page

            Item {
                width: parent.width
                height: titleText.height + 4

                Text {
                    id: titleText

                    width: parent.width - giveUp.width - 20
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    text: shelf.kind === "page" ? qsTr("Ouvrir une page")
                        : shelf.kind === "image" ? qsTr("Ouvrir une image")
                        : shelf.kind === "film" ? qsTr("Ouvrir un film ou un son")
                        : shelf.kind === "subtitles" ? qsTr("Ajouter des sous-titres") : qsTr("Ouvrir")
                    color: Theme.textColor
                    font.pixelSize: Theme.scaled(30)
                    font.weight: Font.Light
                }
                Word {
                    id: giveUp

                    anchors.right: parent.right
                    anchors.baseline: titleText.baseline
                    text: qsTr("annule")
                    onClicked: shelf.close()
                }
            }
            Text {
                width: parent.width
                bottomPadding: 22
                textFormat: Text.PlainText
                elide: Text.ElideMiddle
                text: shelf.filter !== "" ? qsTr("« %1 »  · Échap pour tout revoir").arg(shelf.filter)
                    : qsTr("Dans %1 · tape pour filtrer, Retour arrière remonte.")
                        .arg(FileBrowser.displayPath(shelf.pdfs.path(shelf.folder)))
                color: shelf.filter !== "" ? Theme.accentColor : Theme.mutedTextColor
                font.pixelSize: Theme.fontBody
            }
            Flow {
                width: parent.width
                spacing: 22
                bottomPadding: 28

                Repeater {
                    model: shelf.places

                    delegate: Word {
                        required property var modelData

                        text: modelData.name
                        on: shelf.pdfs.path(modelData.url) === shelf.pdfs.path(shelf.folder)
                        onClicked: shelf.go(modelData.url)
                    }
                }
                Word {
                    visible: shelf.pdfs.path(shelf.folder) !== "/"
                    text: qsTr("remonte")
                    onClicked: shelf.goUp()
                }
            }
        }

        NList {
            id: view

            y: head.y + head.height
            width: parent.width
            height: parent.height - y - (foot.visible ? foot.height + 32 : 14)
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            rows: shelf.lines
            currentIndex: -1
            ScrollBar.vertical: NScrollBar {}

            delegate: Item {
                id: line

                required property var modelData
                required property int index
                readonly property string shape: modelData.shape
                readonly property int columns: modelData.columns
                readonly property real between: shape === "page" || shape === "image" || shape === "film" ? shelf.gap : 40
                readonly property real cell: Math.floor((shelf.page - (columns - 1) * between) / columns)

                width: view.width
                height: content.y + content.height + (modelData.last ? 38 : 22)

                Item {
                    x: shelf.side

                    NMarginNote {
                        id: note
                        y: aside ? (line.modelData.flowing ? Theme.scaled(20) : 2) : 0
                        text: line.modelData.title
                    }
                }
                Flow {
                    id: content

                    x: shelf.side
                    y: note.room
                    width: shelf.page
                    spacing: line.modelData.flowing ? 0 : line.between

                    Repeater {
                        model: line.modelData.things
                        delegate: line.modelData.flowing ? folderWord
                            : line.shape === "page" || line.shape === "image" || line.shape === "film" ? face : plain
                    }
                }

                Component {
                    id: folderWord

                    Thing {
                        id: place

                        // De 17 à 30 : plus grand quand on y va souvent
                        readonly property real weight: shelf.mostVisits > 0
                            ? Math.sqrt((shelf.visits[modelData.url.toString()] ?? 0) / shelf.mostVisits) : 0.3

                        row: line.index
                        width: Math.min(shelf.page, name1.width + 8 + number.implicitWidth + 32)
                        height: Theme.scaled(46)

                        Rectangle {
                            x: -8
                            width: name1.width + 24 + number.implicitWidth
                            height: parent.height
                            visible: place.current
                            radius: Theme.radiusSmall
                            color: Theme.veilColor
                        }
                        Text {
                            id: name1

                            anchors.baseline: parent.top
                            anchors.baselineOffset: Theme.scaled(32)
                            width: Math.min(implicitWidth, shelf.page - 40 - number.implicitWidth)
                            textFormat: Text.PlainText
                            elide: Text.ElideMiddle
                            text: place.name
                            color: Theme.textColor
                            font.pixelSize: Theme.scaled(Math.round(17 + 13 * place.weight))
                            font.weight: Font.Light

                            Rectangle {
                                y: name1.baselineOffset + 6
                                width: parent.width
                                height: 1
                                color: Theme.accentColor
                                opacity: place.hovered ? 1 : 0
                                Behavior on opacity { NumberAnimation { duration: Theme.motionFast } }
                            }
                        }
                        Text {
                            id: number

                            anchors.left: name1.right
                            anchors.leftMargin: 8
                            anchors.baseline: name1.baseline
                            text: ReaderFiles.count(place.modelData.url)
                            color: Theme.subtleTextColor
                            font.pixelSize: Theme.fontCaption
                        }
                    }
                }

                Component {
                    id: plain

                    Thing {
                        id: strip

                        row: line.index
                        width: line.cell
                        height: 34

                        Rectangle {
                            anchors.fill: parent
                            anchors.leftMargin: -8
                            anchors.rightMargin: -8
                            radius: Theme.radiusSmall
                            color: strip.selected ? Theme.accentSofterColor
                                : strip.current || strip.hovered ? Theme.veilColor : "transparent"
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width
                            textFormat: Text.PlainText
                            elide: Text.ElideMiddle
                            text: strip.name
                            color: Theme.textColor
                            font.pixelSize: Theme.scaled(line.shape === "folder" ? 17 : 15)
                            font.weight: line.shape === "folder" ? Font.Light : Font.Normal
                        }
                    }
                }

                Component {
                    id: face

                    Thing {
                        id: item

                        readonly property bool paper: line.shape === "page"

                        row: line.index
                        width: line.cell
                        height: frame.height + 8 + caption.height

                        Item {
                            id: frame

                            width: parent.width
                            height: Math.round(width * (item.paper ? 1.36 : 0.68))

                            Item {
                                id: sheet

                                readonly property bool ready: picture.status === Image.Ready
                                // Dans ses proportions, posé au bas du cadre
                                readonly property real scaling: ready
                                    ? Math.min(1, frame.width / picture.implicitWidth, frame.height / picture.implicitHeight) : 1

                                anchors.bottom: parent.bottom
                                anchors.bottomMargin: item.hovered ? 3 : 0
                                width: ready ? Math.round(picture.implicitWidth * scaling) : frame.width
                                height: ready ? Math.round(picture.implicitHeight * scaling) : frame.height
                                Behavior on anchors.bottomMargin { NumberAnimation { duration: Theme.motionFast } }

                                // Un PDF n'a pas de fond : son papier est blanc
                                Rectangle {
                                    anchors.fill: parent
                                    radius: item.paper ? 3 : Theme.radiusSmall
                                    color: !sheet.ready ? Theme.surfaceColor : item.paper ? "white" : "transparent"
                                    border.width: sheet.ready ? 0 : 1
                                    border.color: Theme.lineColor
                                    opacity: picture.opacity

                                    Text {
                                        anchors.centerIn: parent
                                        visible: !sheet.ready
                                        text: item.name.slice(item.name.lastIndexOf(".") + 1).toLowerCase()
                                        color: Theme.subtleTextColor
                                        font.pixelSize: Theme.fontCaption
                                    }
                                }
                                Image {
                                    id: picture

                                    anchors.fill: parent
                                    asynchronous: true
                                    autoTransform: true
                                    source: line.shape === "film" ? ReaderFiles.savedPreview(item.modelData.url)
                                        : /\.od[ts]$/i.test(item.name) ? "" : item.modelData.url
                                    sourceSize: item.paper ? Qt.size(line.cell * 2, 0) : Qt.size(line.cell * 2, line.cell * 2)
                                    // Une page blanche éblouit la nuit
                                    opacity: item.paper && ready && Theme.darkMode && !item.hovered && !item.selected ? 0.82 : 1
                                    readonly property bool ready: status === Image.Ready
                                    Behavior on opacity { NumberAnimation { duration: Theme.motionFast } }
                                }
                                Rectangle {
                                    anchors.fill: parent
                                    anchors.margins: -5
                                    visible: item.selected || item.current
                                    radius: Theme.radiusSmall + 3
                                    color: "transparent"
                                    border.width: item.selected ? 2 : 1
                                    border.color: item.selected ? Theme.accentColor : Theme.outlineColor
                                }
                            }
                        }
                        Text {
                            id: caption

                            anchors.bottom: parent.bottom
                            width: parent.width
                            textFormat: Text.PlainText
                            elide: Text.ElideMiddle
                            text: item.name
                            color: item.hovered || item.selected || item.current ? Theme.textColor : Theme.mutedTextColor
                            font.pixelSize: Theme.fontCaption
                        }
                    }
                }
            }
        }

        Text {
            x: shelf.side
            y: view.y
            width: shelf.page
            visible: view.count === 0
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            text: shelf.filter !== "" ? qsTr("Rien ici ne s’appelle « %1 ».").arg(shelf.filter)
                : qsTr("Rien à ouvrir ici.")
            color: Theme.subtleTextColor
            font.pixelSize: Theme.fontBody
        }

        // Ce qu'on a choisi à plusieurs, ou le dossier entier
        Row {
            id: foot

            x: shelf.side
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 18
            height: visible ? implicitHeight : 0
            visible: shelf.picked.length > 0 || shelf.kind === "film"
            spacing: 22

            Word {
                visible: shelf.picked.length > 0
                text: qsTr("ouvre les %n chose(s)", "", shelf.picked.length)
                onClicked: shelf.finish()
            }
            Word {
                visible: shelf.kind === "film"
                text: qsTr("lis tout ce dossier")
                onClicked: {
                    shelf.close()
                    shelf.chosen(shelf.folder)
                }
            }
        }
    }
}
