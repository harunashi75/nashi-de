import QtQuick
import NashiKit
import NashiWorkshop

// L'Atelier (design/calme/atelier.html) : créer. Chaque page et chaque
// tableau a sa surface. Sans rien à ouvrir, une page neuve : on écrit tout
// de suite, le nom vient du titre.
QtObject {
    id: atelier

    required property var initialPages
    required property var initialTables
    // « nouveau tableau » : son nom, ou null
    property var newTable: null
    // « nouvelle page » : son nom, ou null
    property var newPage: null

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

    property Component pageComponent: Component { PageWindow {} }
    property Component tableComponent: Component { TableWindow {} }

    Component.onCompleted: {
        if (newTable !== null)
            keep(tableComponent.createObject(null, { initialName: newTable }))
        else if (newPage !== null)
            keep(pageComponent.createObject(null, { initialName: newPage }))
        for (const page of initialPages)
            keep(pageComponent.createObject(null, { initialDocument: page }))
        for (const table of initialTables)
            keep(tableComponent.createObject(null, { initialDocument: table }))
        if (windows.length === 0)
            keep(pageComponent.createObject(null, { initialName: "" }))
    }
}
