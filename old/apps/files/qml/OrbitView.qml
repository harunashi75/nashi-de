pragma ComponentBehavior: Bound

import QtQuick
import NashiKit
import NashiFiles

// Plus de dossiers en grille : les dossiers sont des amas, les fichiers des
// étoiles. Les récents sont près de toi, les anciens s'éloignent.
NScene {
    id: view

    required property var host
    readonly property var directory: host.directory

    signal itemMenu(url file, string name, bool isDirectory, real x, real y)
    signal backgroundMenu(real x, real y)

    // Change quand le dossier est relu
    property int revision: 0
    readonly property var stars: directory && revision >= 0 ? directory.stars(10, 26) : []
    readonly property var folders: stars.filter(s => s.directory)
    readonly property var files: stars.filter(s => !s.directory)
    readonly property int hidden: directory && revision >= 0 ? Math.max(0, total - stars.length) : 0
    property int total: 0
    readonly property string here: directory ? directory.title : ""

    help: directory && directory.inTrash
        ? qsTr("La corbeille. Clic droit sur une étoile pour la restaurer.")
        : qsTr("Les récents sont près du centre. Glisse une étoile dans un amas ou dans le trou noir ; clic droit pour tout le reste.")
    placeholder: qsTr("Cherche, ou « nouveau dossier Vacances »")

    Connections {
        target: view.directory
        function onModelReset() {
            view.total = view.directory.rowCount()
            view.revision++
        }
        function onLocationChanged() { view.clear() }
    }
    onDirectoryChanged: {
        total = directory ? directory.rowCount() : 0
        revision++
    }

    // La recherche suit la saisie
    onTypedChanged: {
        if (visible && directory)
            directory.search = /^([\/~]|nouveau |new )/i.test(typed) ? "" : typed.trim()
    }

    onAsked: phrase => {
        const folder = phrase.match(/^(?:nouveau dossier|new folder)\s+(.+)$/i)
        const file = phrase.match(/^(?:nouveau fichier|new file)\s+(.+)$/i)
        if (phrase.startsWith("/") || phrase.startsWith("~") || /^(smb|sftp):/i.test(phrase)) {
            directory.openPath(phrase)
        } else if (folder) {
            FileActions.createFolder(directory.folder, folder[1])
        } else if (file) {
            FileActions.createFile(directory.folder, file[1])
        } else {
            directory.search = phrase
            const found = directory.stars(2, 2)
            directory.search = ""
            if (found.length === 1)
                open(found[0])
            else
                say(found.length ? qsTr("Plusieurs portent ce nom : précise.") : qsTr("Rien de ce nom ici."))
        }
    }

    function open(star) {
        if (star.directory)
            directory.openFolder(star.url)
        else
            FileActions.openFile(star.url)
    }

    function when(ms) { return new Date(ms).toLocaleDateString(Qt.locale(), "d MMM yyyy") }

    property var clusters: []

    function clusterAt(x, y, except) {
        for (let i = 0; i < folders.length; ++i) {
            const c = clusters[i]
            if (c && c !== except && Math.hypot(c.cx - x, c.cy - y) < 38)
                return c
        }
        return null
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.RightButton
        onClicked: mouse => {
            const p = mapToItem(view, mouse.x, mouse.y)
            view.backgroundMenu(p.x, p.y)
        }
    }

    // Les lieux, en petites planètes
    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 6
        z: 3

        Repeater {
            model: FileActions.places.slice(0, Math.max(3, Math.floor(view.stageItem.width / 100)))

            delegate: NPill {
                required property var modelData

                implicitHeight: 28
                text: modelData.name
                selected: !!view.directory && view.directory.folder.toString() === modelData.url.toString()
                onClicked: modelData.udi && !modelData.mounted
                    ? view.host.mountDevice(modelData.udi) : view.directory.openFolder(modelData.url)
            }
        }
    }

    // Toi, au centre : le dossier où l'on est
    NOrb {
        id: me

        cx: view.cx
        cy: view.cy
        radius: 30
        strength: 0.4

        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Remonter d’un dossier")
        Keys.onReturnPressed: view.directory.goUp()

        Text {
            anchors.centerIn: parent
            text: view.directory && view.directory.canGoUp ? "↑" : "✦"
            color: Theme.textColor
            font.pixelSize: 18
        }
        Text {
            anchors { top: parent.bottom; topMargin: 2; horizontalCenter: parent.horizontalCenter }
            width: Math.min(implicitWidth, 160)
            elide: Text.ElideMiddle
            textFormat: Text.PlainText
            text: view.here
            color: Theme.accentTextColor
            font.pixelSize: 12
        }
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            enabled: !!view.directory && view.directory.canGoUp
            onClicked: view.directory.goUp()
        }
    }

    component Star: NOrb {
        id: star

        required property var modelData
        required property int index
        property real homeX
        property real homeY
        property real px: -1
        property real py: -1
        property bool labelled: true

        cx: px >= 0 ? px : Math.max(radius, Math.min(view.stageItem.width - radius, homeX))
        cy: (py >= 0 ? py : Math.max(radius + 30, Math.min(view.stageItem.height - radius - 16, homeY)))
            + (grip.pressed ? 0 : Math.sin(view.t * 0.7 + index * 1.7) * 2)
        selected: grip.pressed
        z: grip.pressed || grip.containsMouse ? 3 : 1

        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: modelData.name
        Keys.onReturnPressed: view.open(modelData)
        Keys.onDeletePressed: if (view.directory.local && !view.directory.inTrash) view.host.trash([modelData.url], modelData.name)

        Text {
            anchors { top: parent.bottom; topMargin: 1; horizontalCenter: parent.horizontalCenter }
            visible: star.labelled || grip.containsMouse || star.activeFocus
            width: Math.min(implicitWidth, grip.containsMouse ? 260 : 108)
            elide: Text.ElideMiddle
            textFormat: Text.PlainText
            text: grip.containsMouse && !star.modelData.directory
                ? star.modelData.name + " · " + view.when(star.modelData.modified) : star.modelData.name
            color: Theme.textColor
            font.pixelSize: 11
        }

        MouseArea {
            id: grip

            property point from
            property bool moved: false

            anchors.fill: parent
            anchors.margins: -6
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            cursorShape: pressed && moved ? Qt.ClosedHandCursor : Qt.PointingHandCursor

            onPressed: mouse => {
                from = mapToItem(view.stageItem, mouse.x, mouse.y)
                moved = false
                if (mouse.button === Qt.RightButton) {
                    const p = mapToItem(view, mouse.x, mouse.y)
                    view.itemMenu(star.modelData.url, star.modelData.name, star.modelData.directory, p.x, p.y)
                }
            }
            onPositionChanged: mouse => {
                if (!(pressedButtons & Qt.LeftButton) || !view.directory.local || view.directory.inTrash)
                    return
                const at = mapToItem(view.stageItem, mouse.x, mouse.y)
                if (!moved && Math.hypot(at.x - from.x, at.y - from.y) < 8)
                    return
                if (!moved) {
                    star.px = star.cx
                    star.py = star.cy
                    moved = true
                }
                star.px = Math.max(0, Math.min(view.stageItem.width, star.px + at.x - from.x))
                star.py = Math.max(0, Math.min(view.stageItem.height, star.py + at.y - from.y))
                from = at
            }
            onReleased: mouse => {
                if (mouse.button !== Qt.LeftButton)
                    return
                if (!moved) {
                    view.open(star.modelData)
                    return
                }
                const x = star.px, y = star.py
                star.px = star.py = -1
                const target = view.clusterAt(x, y, star)
                if (hole.swallows(x, y, 10))
                    FileActions.trash([star.modelData.url])
                else if (target)
                    FileActions.drop([star.modelData.url], target.modelData.url, Qt.MoveAction)
            }
        }
    }

    Repeater {
        model: view.folders

        delegate: Star {
            readonly property real angle: index / Math.max(1, view.folders.length) * 2 * Math.PI - Math.PI / 2 + 0.3

            homeX: view.cx + Math.cos(angle) * Math.max(120, view.stageItem.width / 2 - 90)
            homeY: view.cy + Math.sin(angle) * Math.max(80, view.stageItem.height / 2 - 62)
            radius: 26
            hue: (index % 6) * 0.06 - 0.15
            strength: 0.12

            Text {
                anchors.centerIn: parent
                text: "✦"
                color: Theme.textColor
                opacity: 0.7
                font.pixelSize: 16
            }
        }
        onItemAdded: (index, item) => view.clusters[index] = item
    }

    Repeater {
        model: view.files

        delegate: Star {
            // En tournant autour de toi : plus c'est ancien, plus c'est loin
            readonly property real angle: index * 2.39996
            readonly property real far: 0.3 + 0.7 * Math.sqrt((index + 1) / Math.max(8, view.files.length))

            homeX: view.cx + Math.cos(angle) * far * Math.max(100, view.stageItem.width / 2 - 165)
            homeY: view.cy + Math.sin(angle) * far * Math.max(70, view.stageItem.height / 2 - 100)
            radius: Math.max(7, 13 - index * 0.3)
            hue: [0, -0.1, 0.1, 0.2, -0.2][modelData.name.length % 5]
            strength: 0.75
            labelled: index < 12 || view.typed !== "" || view.files.length <= 16
        }
    }

    NHole {
        id: hole

        cx: view.stageItem.width - 34
        cy: view.stageItem.height - 34
        visible: !!view.directory && view.directory.local && !view.directory.inTrash
        text: qsTr("corbeille")
    }

    Row {
        anchors { left: parent.left; bottom: parent.bottom; bottomMargin: 30 }
        spacing: 6

        NPill {
            visible: !!view.directory && view.directory.canGoBack
            text: "‹"
            Accessible.name: qsTr("Précédent")
            onClicked: view.directory.goBack()
        }
        NPill {
            visible: FileActions.canUndo
            text: qsTr("annuler")
            onClicked: FileActions.undo()
        }
        NPill {
            visible: !!view.directory && view.directory.inTrash && view.total > 0
            text: qsTr("vider la corbeille")
            onClicked: view.host.askEmptyTrash()
        }
    }

    Text {
        anchors { right: parent.right; bottom: parent.bottom; rightMargin: 76; bottomMargin: 2 }
        visible: view.hidden > 0
        text: qsTr("%n autre(s) plus loin : cherche-les", "", view.hidden)
        color: Theme.mutedTextColor
        font.pixelSize: Theme.fontCaption
    }
}
