import QtQuick
import NashiKit

// Les fenêtres ouvertes, en petits points sous la ligne d'intention : un
// trait pour la fenêtre active, un point pour une fenêtre ouverte, un anneau
// pour une fenêtre réduite. Un groupe de points est un espace ; celui où l'on
// est prend l'accent, les autres sont gris. Aucune icône : le nom s'écrit
// au survol (label), au-dessus de la ligne. Un point se glisse vers un autre
// groupe, ou après le dernier pour ouvrir un espace.
// Maquette : design/Nashi_0_4_points.html
FocusScope {
    id: dots

    // TaskManager.windows, et les espaces de WorkspaceControl
    property var windows: []
    property var spaceIds: []
    property var spaceNames: []
    property int currentSpace: 0
    // La place disponible : au-delà, les points se serrent
    property real maximumWidth: Calme.lineWidth

    readonly property int count: model.count
    // Le nom de la fenêtre montrée du pointeur, ou choisie au clavier
    readonly property string label: {
        if (dragged !== "" && known[dragged] && dropSpace >= 0 && dropSpace !== home(known[dragged]))
            return (known[dragged].title || known[dragged].resourceClass || "") + " → "
                + (dropSpace < spaceIds.length ? spaceNames[dropSpace] ?? "" : qsTr("nouvel espace"))
        const window = known[pointed !== "" ? pointed : activeFocus && cursor >= 0 && cursor < model.count
            ? model.get(cursor).key : ""]
        if (!window)
            return ""
        const space = home(window)
        const title = window.title || window.resourceClass || ""
        return space === here ? title : title + " · " + (spaceNames[space] ?? "")
    }

    signal picked(string internalId)
    // Glissée vers un autre espace (son identifiant) ; vide : un nouveau
    signal moved(string internalId, string space)
    // Retour à la ligne, avec ce qui vient d'être tapé
    signal leaveRequested(string text)

    property string pointed: ""
    // La fenêtre dont on glisse le point, et l'espace dessous ; après le
    // dernier, un nouveau
    property string dragged: ""
    property int dropSpace: -1
    property int cursor: -1
    // La dernière fenêtre active : quand la ligne a le clavier, c'est elle
    // qui le retrouvera
    property string lastActive: ""
    property var known: ({})
    readonly property int here: Math.max(0, currentSpace)

    implicitWidth: row.width
    visible: count > 0

    // L'espace d'une fenêtre ; partout, ou inconnu : celui où l'on est
    function home(window) {
        const spaces = window.desktops ?? []
        const at = spaces.includes(spaceIds[here]) ? here : spaceIds.indexOf(spaces[0])
        return at < 0 ? here : at
    }

    // Où est un groupe de points, dans row : [début, fin]
    function extent(space) {
        let from = -1, to = -1
        for (let i = 0; i < repeater.count; ++i) {
            const item = repeater.itemAt(i)
            if (!item || item.space !== space)
                continue
            if (from < 0)
                from = item.x + item.lead
            to = item.x + item.width
        }
        return [from, to]
    }

    // L'espace le plus proche de ce point
    function spaceAt(x) {
        let best = -1, distance = Infinity, end = 0
        for (let space = 0; space < Math.max(1, spaceIds.length); ++space) {
            const [from, to] = extent(space)
            if (from < 0)
                continue
            end = Math.max(end, to)
            const away = Math.max(from - x, x - to, 0)
            if (away < distance) {
                distance = away
                best = space
            }
        }
        return x > end + 14 ? Math.max(1, spaceIds.length) : best
    }

    function drop() {
        const window = known[dragged]
        if (window && dropSpace >= 0 && dropSpace !== home(window))
            moved(dragged, spaceIds[dropSpace] ?? "")
        dragged = ""
        dropSpace = -1
    }

    function sync() {
        const sorted = windows.slice().sort((a, b) => (a.opened ?? 0) - (b.opened ?? 0))
        const byId = {}
        for (const window of sorted)
            byId[window.internalId] = window
        known = byId

        const active = sorted.find(window => window.active)
        const last = byId[lastActive]
        if (active)
            lastActive = active.internalId
        else if (!last || last.minimized || home(last) !== here)
            lastActive = ""

        const wanted = []
        for (let space = 0; space < Math.max(1, spaceIds.length); ++space) {
            const inside = sorted.filter(window => home(window) === space)
            inside.forEach((window, i) => wanted.push({ key: window.internalId, space: space, first: i === 0 }))
            // L'espace vide où l'on est garde sa place, s'il y en a d'autres
            if (inside.length === 0 && space === here && sorted.length > 0)
                wanted.push({ key: "", space: space, first: true })
        }

        // Le modèle est corrigé, jamais refait : un titre qui change ne doit
        // ni couper un clic, ni relancer les fondus
        for (let i = model.count - 1; i >= 0; --i) {
            if (!wanted.some(entry => entry.key === model.get(i).key))
                model.remove(i)
        }
        wanted.forEach((entry, i) => {
            let at = i
            while (at < model.count && model.get(at).key !== entry.key)
                ++at
            if (at >= model.count) {
                model.insert(i, entry)
                return
            }
            if (at !== i)
                model.move(at, i, 1)
            model.set(i, entry)
        })
        if (dragged !== "" && !byId[dragged])
            dragged = ""
        if (pointed !== "" && !byId[pointed])
            pointed = ""
        cursor = Math.min(cursor, model.count - 1)
    }

    onWindowsChanged: sync()
    onSpaceIdsChanged: sync()
    onHereChanged: sync()
    Component.onCompleted: sync()

    // Flèche du bas depuis la ligne vide : le clavier vient sur les points
    function takeFocus() {
        if (count === 0)
            return
        cursor = 0
        for (let i = 0; i < model.count; ++i) {
            if (model.get(i).key === lastActive)
                cursor = i
        }
        forceActiveFocus()
    }

    Keys.onPressed: event => {
        event.accepted = true
        if (event.key === Qt.Key_Left || event.key === Qt.Key_Right) {
            const step = event.key === Qt.Key_Left ? -1 : 1
            cursor = (cursor + step + count) % count
        } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) {
            const key = cursor >= 0 && cursor < count ? model.get(cursor).key : ""
            if (key !== "" && !event.isAutoRepeat)
                picked(key)
        } else if (event.key === Qt.Key_Escape || event.key === Qt.Key_Up) {
            leaveRequested("")
        } else if (event.text !== "" && event.text >= " " && !(event.modifiers & (Qt.ControlModifier | Qt.AltModifier))) {
            leaveRequested(event.text)
        } else {
            event.accepted = false
        }
    }

    ListModel {
        id: model
        dynamicRoles: false
    }

    // Où le point glissé va tomber
    Rectangle {
        readonly property var place: dots.dragged === "" || dots.dropSpace < 0 ? [0, 0]
            : dots.dropSpace < Math.max(1, dots.spaceIds.length) ? dots.extent(dots.dropSpace)
            : [row.width + row.gap - 4, row.width + row.gap + 13]
        x: row.x + place[0] - 3
        width: place[1] - place[0] + 6
        height: 18
        anchors.verticalCenter: parent.verticalCenter
        radius: 9
        color: Theme.veilHoverColor
        border { width: 1; color: Calme.track }
        visible: dots.dragged !== "" && dots.dropSpace >= 0
    }

    Row {
        id: row

        anchors.horizontalCenter: parent.horizontalCenter
        height: parent.height

        readonly property int gap: 19
        readonly property real cell: Math.max(6, Math.min(17,
            (dots.maximumWidth - 13 - gap * dots.spaceIds.length) / Math.max(1, model.count)))

        Repeater {
            id: repeater

            model: model

            delegate: Item {
                id: dot

                required property int index
                required property string key
                required property int space
                required property bool first

                readonly property var window: dots.known[key] ?? null
                readonly property bool here: space === dots.here
                readonly property bool current: key !== "" && here && key === dots.lastActive
                readonly property bool minimized: window !== null && window.minimized === true
                readonly property bool lit: key !== "" && (dots.pointed === key
                    || (dots.activeFocus && dots.cursor === index))
                readonly property int lead: first && index > 0 ? row.gap : 0
                readonly property color ink: here || lit ? Calme.light : Calme.track

                width: lead + row.cell + (current ? 13 : 0)
                height: row.height
                Behavior on width { NumberAnimation { duration: Calme.fast; easing.type: Easing.OutCubic } }

                Accessible.role: Accessible.Button
                Accessible.name: window ? (window.title || window.resourceClass || "") : ""
                Accessible.ignored: key === ""
                Accessible.onPressAction: dots.picked(key)

                // Ce qui sépare deux espaces
                Rectangle {
                    visible: dot.lead > 0
                    x: (dot.lead - width) / 2
                    anchors.verticalCenter: parent.verticalCenter
                    width: 1
                    height: 12
                    color: Calme.track
                }

                Rectangle {
                    id: mark

                    readonly property real side: Math.min(7, row.cell - 2)

                    anchors.verticalCenter: parent.verticalCenter
                    x: dot.lead + (dot.width - dot.lead - width) / 2
                    width: dot.current ? side + 13 : side
                    height: dot.key === "" ? 1.5 : side
                    radius: height / 2
                    color: dot.minimized ? "transparent" : dot.ink
                    border { width: dot.minimized ? 1.5 : 0; color: dot.ink }
                    // En clair, un point pâle se perdrait sur le papier
                    opacity: dot.lit || dot.current || dot.minimized || !dot.here ? 1 : Calme.dark ? 0.55 : 0.75
                    scale: dot.lit ? 1.35 : 1
                    transform: Translate { x: drag.active ? drag.activeTranslation.x : 0 }
                    Behavior on width { NumberAnimation { duration: Calme.fast; easing.type: Easing.OutCubic } }
                    Behavior on scale { NumberAnimation { duration: Calme.fast } }
                    Behavior on opacity { NumberAnimation { duration: Calme.fast } }
                    Behavior on color { ColorAnimation { duration: Calme.fast } }
                }

                // Toute la hauteur se vise, jusqu'au bord de l'écran
                Item {
                    anchors { fill: parent; leftMargin: dot.lead }
                    enabled: dot.key !== ""

                    HoverHandler {
                        cursorShape: Qt.PointingHandCursor
                        onHoveredChanged: {
                            if (hovered)
                                dots.pointed = dot.key
                            else if (dots.pointed === dot.key)
                                dots.pointed = ""
                        }
                    }
                    TapHandler { onTapped: dots.picked(dot.key) }
                    DragHandler {
                        id: drag

                        property bool dropped: true

                        target: null
                        onActiveChanged: {
                            if (active) {
                                dropped = true
                                dots.dragged = dot.key
                            } else if (dropped) {
                                dots.drop()
                            }
                        }
                        // Interrompu : rien ne bouge
                        onCanceled: {
                            dropped = false
                            dots.dragged = ""
                            dots.dropSpace = -1
                        }
                        onCentroidChanged: {
                            if (active)
                                dots.dropSpace = dots.spaceAt(parent.mapToItem(row, centroid.position).x)
                        }
                    }
                }
            }
        }
    }
}
