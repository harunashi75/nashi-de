pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit
import NashiPlaces

// L'accueil de Lieux : tes dossiers en mots, plus grands quand on y va
// souvent ; les disques et les clés, avec un trait pour ce qui est pris.
// Prend toute la fenêtre, pour nommer chaque nature en marge.
Flickable {
    id: view

    // La fenêtre : les choses, le curseur, les verbes
    required property var host
    // Les choses de l'accueil : { type, name, url ou path… }
    property var rows: []

    readonly property int count: rows.length
    readonly property real page: host.pageWidth
    readonly property real side: (width - page) / 2
    readonly property var folders: only("place")
    readonly property var asides: only("trash").concat(only("system"))
    readonly property var drives: only("drive")

    // adresse → visites, et la plus grande
    readonly property var visits: folders.length > 0 && visible
        ? PlaceLogic.visitsOf(folders.map(row => row.url)) : ({})
    readonly property int mostVisits: Object.values(visits).reduce((most, n) => Math.max(most, n), 0)

    // Les choses dessinées en ce moment
    property var things: []

    function only(type) {
        return rows.filter(row => row.type === type)
    }

    // La répétition donne des copies : on compare ce qui les nomme
    function rowOf(thing) {
        return rows.findIndex(row => row.type === thing.type
            && String(row.url ?? row.path) === String(thing.url ?? thing.path))
    }

    function itemAtIndex(index) {
        return things.find(item => item.index === index) ?? null
    }

    // La chose sous un point de « from », ou rien
    function itemUnder(from, x, y) {
        return things.find(item => item.contains(item.mapFromItem(from, x, y))) ?? null
    }

    function positionViewAtIndex(index, mode) {
        const item = itemAtIndex(index)
        if (!item)
            return
        const top = item.mapToItem(contentItem, 0, 0).y
        if (top < contentY)
            contentY = Math.max(0, top - 24)
        else if (top + item.height > contentY + height)
            contentY = top + item.height - height + 24
    }

    // Où mène une flèche : la suivante, ou la plus proche au-dessus, au-dessous
    function neighbour(index, dx, dy) {
        const from = itemAtIndex(index)
        if (!from)
            return count > 0 ? 0 : -1
        if (dx !== 0)
            return Math.max(0, Math.min(count - 1, index + dx))
        const here = from.mapToItem(contentItem, from.width / 2, from.height)
        let best = null
        let bestY = 0
        let bestX = 0
        for (const item of things) {
            const spot = item.mapToItem(contentItem, item.width / 2, item.height)
            const down = (spot.y - here.y) * dy
            const across = Math.abs(spot.x - here.x)
            if (down < 8)
                continue
            if (!best || down < bestY - 8 || (down < bestY + 8 && across < bestX)) {
                best = item
                bestY = down
                bestX = across
            }
        }
        return best ? best.index : index
    }

    clip: true
    boundsBehavior: Flickable.StopAtBounds
    interactive: contentHeight > height
    contentHeight: bands.height + 24
    ScrollBar.vertical: NScrollBar {}

    // Ce que toute chose de l'accueil sait faire
    component Thing: Item {
        id: item

        required property var modelData
        readonly property var thing: modelData
        readonly property int index: view.rowOf(modelData)
        readonly property bool current: index >= 0 && index === view.host.cursorRow
        readonly property bool open: hover.hovered || current
        readonly property alias hovered: hover.hovered

        Accessible.role: Accessible.Button
        Accessible.name: modelData.name + ", " + modelData.info
        Accessible.onPressAction: view.host.open(modelData)

        Component.onCompleted: view.things = view.things.concat([item])
        Component.onDestruction: view.things = view.things.filter(other => other !== item)

        HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: view.host.open(item.modelData) }
        TapHandler {
            acceptedButtons: Qt.RightButton
            onTapped: eventPoint => {
                view.host.cursorRow = item.index
                view.host.showMenu(item.modelData, eventPoint.position.x, eventPoint.position.y, item)
            }
        }
        Rectangle {
            anchors.fill: parent
            anchors.leftMargin: -8
            anchors.rightMargin: -8
            visible: item.current
            radius: Theme.radiusSmall
            color: Theme.veilColor
        }
    }

    component Band: Item {
        id: band

        property string title
        property real drop: 4
        default property alias content: inside.data

        width: view.page
        height: visible ? inside.y + inside.height + 42 : 0

        NMarginNote {
            id: note
            y: aside ? band.drop : 0
            text: band.title
        }
        Column {
            id: inside
            y: note.room
            width: parent.width
        }
    }

    Column {
        id: bands

        x: view.side
        width: view.page

        Band {
            title: qsTr("chez toi")
            drop: Theme.scaled(23)
            visible: view.folders.length + view.asides.length > 0

            Flow {
                width: parent.width

                Repeater {
                    model: view.folders

                    delegate: Thing {
                        id: place

                        // De 18 à 34 : la racine adoucit l'écart entre peu et souvent
                        readonly property real weight: view.mostVisits > 0
                            ? Math.sqrt((view.visits[modelData.url.toString()] ?? 0) / view.mostVisits) : 0.4

                        width: Math.min(view.page, word.width + 8 + number.implicitWidth)
                        height: Theme.scaled(50)

                        Text {
                            id: word

                            anchors.baseline: parent.top
                            anchors.baselineOffset: Theme.scaled(37)
                            width: Math.min(implicitWidth, view.page - number.implicitWidth - 8)
                            textFormat: Text.PlainText
                            elide: Text.ElideMiddle
                            text: place.modelData.name
                            color: Theme.textColor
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

                            // Compris l'écart avec le mot suivant
                            rightPadding: 36
                            anchors.left: word.right
                            anchors.leftMargin: 8
                            anchors.baseline: word.baseline
                            text: place.modelData.number
                            color: Theme.subtleTextColor
                            font.pixelSize: Theme.fontCaption
                        }
                    }
                }
            }

            Flow {
                width: parent.width
                topPadding: 14
                spacing: 32

                Repeater {
                    model: view.asides

                    delegate: Thing {
                        id: extra

                        width: Math.min(view.page, said.implicitWidth)
                        height: Theme.scaled(28)

                        Text {
                            id: said

                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            text: extra.modelData.info
                            color: extra.open ? Theme.textColor : Theme.mutedTextColor
                            font.pixelSize: Theme.fontBody
                        }
                    }
                }
            }
        }

        Band {
            title: qsTr("disques et clés")
            drop: Theme.scaled(10)
            visible: view.drives.length > 0

            Repeater {
                model: view.drives

                delegate: Thing {
                    id: drive

                    readonly property real used: modelData.used

                    width: Math.min(view.page, 620)
                    height: name.height + 24 + about.height + 26

                    Text {
                        id: name

                        width: parent.width
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        text: drive.modelData.name
                        color: Theme.textColor
                        font.pixelSize: Theme.scaled(23)
                        font.weight: Font.Light
                    }
                    // Ce qui est pris ; rien si on n'y est pas encore entré
                    Rectangle {
                        y: name.height + 10
                        width: parent.width
                        height: 2
                        color: Theme.lineColor

                        Rectangle {
                            width: parent.width * Math.max(0, Math.min(1, drive.used))
                            height: 2
                            color: drive.open ? Theme.accentColor : Theme.mutedTextColor
                            Behavior on color { ColorAnimation { duration: Theme.motionFast } }
                        }
                    }
                    Text {
                        id: about

                        y: name.height + 19
                        width: parent.width - (drive.open ? verbs.width + 20 : 0)
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        text: drive.modelData.info
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.scaled(14)
                    }
                    Row {
                        id: verbs

                        anchors.right: parent.right
                        y: about.y + (about.height - height) / 2
                        visible: drive.open
                        spacing: 16

                        Repeater {
                            // « entre » : un clic n'importe où sur le disque
                            model: view.host.verbsFor(drive.modelData).slice(1)

                            delegate: Text {
                                id: verb

                                required property string modelData

                                text: modelData
                                color: press.lit ? Theme.textColor : Theme.mutedTextColor
                                font.pixelSize: Theme.fontSmall

                                NPress {
                                    id: press
                                    onClicked: view.host.act(verb.modelData, drive.modelData)
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
