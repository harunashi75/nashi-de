import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

// Une ressource dans la liste de gauche : miniature de son graphe,
// nom et valeur courante
ItemDelegate {
    id: tile

    required property var resource
    property bool selected: false

    readonly property string summary: {
        const r = resource
        switch (r.kind) {
        case "cpu":
            return Fmt.percent(r.value) + (r.frequency > 0 ? "  " + Fmt.frequency(r.frequency) : "")
        case "memory":
            return Fmt.size(r.used) + " / " + Fmt.size(r.total) + "  (" + Fmt.percent(r.value) + ")"
        case "disk":
            return Fmt.percent(r.value) + "  " + r.type
        case "network":
            return "↓ " + Fmt.bitRate(r.receiveRate) + "  ↑ " + Fmt.bitRate(r.sendRate)
        case "gpu":
            return Fmt.percent(r.value) + (r.temperature > 0 ? "  " + Fmt.temperature(r.temperature) : "")
        }
        return ""
    }

    padding: 10
    Accessible.name: resource.title + ", " + summary

    background: Rectangle {
        radius: Theme.radiusMenuItem + 4
        color: tile.selected ? Theme.accentSoftColor
            : tile.hovered ? Theme.surfaceHoverColor : "transparent"
        border.width: tile.visualFocus ? 2 : 0
        border.color: Theme.accentTextColor
    }

    contentItem: RowLayout {
        spacing: 10

        Graph {
            Layout.preferredWidth: 64
            Layout.preferredHeight: 46
            fixedScale: tile.resource.fixedScale
            minimumScale: 12500
            values: tile.resource.history
            values2: tile.resource.history2
            grid: false
            background: Theme.cardColor
            radius: 8
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 1

            Text {
                Layout.fillWidth: true
                text: tile.resource.title
                color: Theme.textColor
                font.pixelSize: Theme.fontBody
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                text: tile.summary
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontCaption
                elide: Text.ElideRight
            }
        }
    }
}
