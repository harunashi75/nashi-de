import QtQuick

// Une liste qui garde sa place.
//
// Une ListView dont le modèle est un tableau JS repart en haut dès qu'on le
// remplace, et il l'est au moindre changement. Ici on donne le tableau à
// « rows », et la vue reste où elle était. Pour repartir en haut (autre
// page, recherche) : toTop().
//
//   NList { rows: window.results; delegate: … }
ListView {
    id: list

    property var rows: []
    property bool keeping: false
    property real lastOrigin: 0

    function toTop() {
        // Après les liaisons : les nouvelles rangées sont peut-être en route
        Qt.callLater(list.positionViewAtBeginning)
    }

    // À appeler autour d'un changement qui reconstruit tout
    function keepPlace(change) {
        keeping = true
        const from = contentY - originY
        const current = currentIndex
        change()
        forceLayout()
        currentIndex = Math.min(current, count - 1)
        contentY = originY + from
        // Les rangées manquantes naissent, puis la fin de liste borne la vue
        forceLayout()
        returnToBounds()
        keeping = false
        lastOrigin = originY
    }

    // L'en-tête grandit (il se remplit après coup) : une liste restée en haut
    // y reste, au lieu de glisser dessous
    onOriginYChanged: {
        if (!keeping && contentY <= lastOrigin + 1 && contentY > originY)
            toTop()
        lastOrigin = originY
    }

    onRowsChanged: keepPlace(() => { model = rows })
}
