pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiKit

// Un disque d'un trait : une part par partition. Les largeurs suivent la
// racine carrée des tailles, pour que les petites restent lisibles.
// parts : { title, note, size, tone } ; tone : "kept", "free", "nashi", "lost"
RowLayout {
    id: bar

    property var parts: []
    readonly property real narrowest: Math.min(86, (width - spacing * (parts.length - 1)) / Math.max(1, parts.length))

    spacing: 3
    Accessible.role: Accessible.StaticText
    Accessible.name: parts.map(part => part.title + " " + part.note).join(", ")

    Repeater {
        model: bar.parts

        delegate: Column {
            id: part

            required property var modelData
            readonly property bool nashi: modelData.tone === "nashi"
            readonly property bool lost: modelData.tone === "lost"

            Layout.fillWidth: true
            Layout.preferredWidth: 0
            Layout.minimumWidth: bar.narrowest
            Layout.horizontalStretchFactor: Math.max(1, Math.round(Math.sqrt(modelData.size / 1e6)))
            spacing: 2

            Rectangle {
                width: parent.width
                height: 10
                radius: 2
                color: part.nashi ? Theme.accentColor : part.lost ? Theme.dangerColor
                    : part.modelData.tone === "free" ? "transparent" : Theme.trackColor
                border.width: part.modelData.tone === "free" ? 1 : 0
                border.color: Theme.trackColor
            }
            Text {
                width: parent.width
                textFormat: Text.PlainText
                text: part.modelData.title
                color: part.nashi ? Theme.textColor : part.lost ? Theme.dangerColor : Theme.mutedTextColor
                font.pixelSize: Theme.scaled(12)
                elide: Text.ElideRight
            }
            Text {
                width: parent.width
                textFormat: Text.PlainText
                text: part.modelData.note
                color: Theme.subtleTextColor
                font.pixelSize: Theme.scaled(11)
                elide: Text.ElideRight
            }
        }
    }
}
