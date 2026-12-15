import QtQuick
import NashiKit
import NashiReader

// Le Lecteur (design/calme/apps.html) : une chose ouverte, une surface qui
// s'adapte. Une page (PDF), une image ou un film s'ouvrent chacun dans sa
// surface, comme les choses d'une activité ; les films rejoignent la
// lecture déjà ouverte. Sans rien à ouvrir : l'accueil, une phrase et
// « ouvrir… ».
QtObject {
    id: reader

    required property var initialFiles
    // « nouveau tableau » : son nom, ou null
    property var newTable: null
    // « nouvelle page » : son nom, ou null
    property var newPage: null

    property var film: null
    property var welcome: null
    // Sans parent, une fenêtre n'est tenue que par cette liste : sans elle,
    // le ramasse-miettes JS la fermerait.
    property var windows: []

    // Ce qui est ouvert, pour « reprendre » l'activité
    readonly property var shown: windows.reduce((all, window) => all.concat(window.openItems ?? []), [])
    onShownChanged: OpenFiles.set(shown)

    function keep(window) {
        windows = windows.concat([window])
        window.closing.connect(() => windows = windows.filter(w => w !== window))
        return window
    }

    function open(urls) {
        const pages = [], tables = [], texts = [], images = [], films = []
        for (const url of urls) {
            const kind = ReaderFiles.kind(url)
            if (kind === "page")
                pages.push(url)
            else if (kind === "table")
                tables.push(url)
            else if (kind === "text")
                texts.push(url)
            else if (kind === "image")
                images.push(url)
            else if (kind === "film")
                films.push(url)
        }
        for (const page of pages)
            keep(pageComponent.createObject(null, { initialDocument: page }))
        for (const table of tables)
            keep(tableComponent.createObject(null, { initialDocument: table }))
        for (const text of texts)
            keep(textComponent.createObject(null, { initialDocument: text }))
        if (images.length > 0)
            keep(imageComponent.createObject(null, { initialImages: images }))
        if (films.length > 0) {
            if (film) {
                film.open(films)
                film.raise()
                film.requestActivate()
            } else {
                film = keep(filmComponent.createObject(null, { initialMedia: films }))
            }
        }
        const opened = pages.length + tables.length + texts.length + images.length + films.length > 0
        if (opened && welcome)
            welcome.close()
        else if (!opened)
            showWelcome(urls.length > 0)
    }

    function showWelcome(unknown) {
        if (!welcome)
            welcome = keep(welcomeComponent.createObject(null))
        welcome.notice = unknown ? qsTr("Le Lecteur ne sait pas ouvrir ça.") : ""
        welcome.raise()
        welcome.requestActivate()
    }

    property Component pageComponent: Component { PageWindow {} }
    property Component tableComponent: Component { TableWindow {} }
    property Component textComponent: Component { TextWindow {} }
    property Component imageComponent: Component { ImageWindow {} }
    property Component filmComponent: Component {
        FilmWindow {
            onClosing: reader.film = null
        }
    }
    property Component welcomeComponent: Component {
        ReaderWelcome {
            onClosing: reader.welcome = null
        }
    }

    property Connections routes: Connections {
        target: ReaderFiles
        function onOpenRequested(urls) { reader.open(urls) }
    }

    Component.onCompleted: {
        if (newTable !== null)
            keep(tableComponent.createObject(null, { initialName: newTable }))
        else if (newPage !== null)
            keep(textComponent.createObject(null, { initialName: newPage }))
        else if (initialFiles.length > 0)
            open(initialFiles)
        else
            showWelcome(false)
    }
}
