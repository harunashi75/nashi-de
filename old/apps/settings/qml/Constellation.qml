pragma ComponentBehavior: Bound

import QtQuick

import NashiKit

// Les pages d'un même domaine, reliées entre elles
Item {
    id: constellation

    property var pages: []
    signal chosen(string page)

    readonly property int cellWidth: 118
    readonly property int cellHeight: 112
    readonly property int columns: Math.max(1, Math.min(pages.length, Math.floor(width / cellWidth)))
    readonly property int rows: Math.ceil(pages.length / columns)

    implicitHeight: rows * cellHeight + 22

    // La place d'une étoile : lignes centrées, une étoile sur deux plus basse
    function cellX(i) {
        const row = Math.floor(i / columns)
        const inRow = Math.min(columns, pages.length - row * columns)
        return (width - inRow * cellWidth) / 2 + (i % columns) * cellWidth
    }
    function cellY(i) {
        return Math.floor(i / columns) * cellHeight + (i % 2) * 20
    }

    onPagesChanged: links.requestPaint()
    onColumnsChanged: links.requestPaint()

    Canvas {
        id: links

        anchors.fill: parent
        onWidthChanged: requestPaint()
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            ctx.strokeStyle = Theme.withAlpha(Theme.accentColor, 0.25)
            ctx.lineWidth = 1
            for (let i = 1; i < constellation.pages.length; ++i) {
                // Pas de lien d'une ligne à la suivante : il barrerait les noms
                if (i % constellation.columns === 0)
                    continue
                ctx.beginPath()
                ctx.moveTo(constellation.cellX(i - 1) + constellation.cellWidth / 2, constellation.cellY(i - 1) + 34)
                ctx.lineTo(constellation.cellX(i) + constellation.cellWidth / 2, constellation.cellY(i) + 34)
                ctx.stroke()
            }
        }

        Connections {
            target: Theme
            function onAccentColorChanged() { links.requestPaint() }
        }
    }

    Repeater {
        model: constellation.pages

        NavItem {
            required property var modelData
            required property int index

            x: constellation.cellX(index)
            y: constellation.cellY(index)
            width: constellation.cellWidth
            height: constellation.cellHeight - 8
            text: modelData.title
            summary: modelData.summary
            iconSource: "qrc:/qt/qml/NashiKit/icons/settings-" + modelData.icon + ".svg"
            onClicked: constellation.chosen(modelData.id)
        }
    }
}
