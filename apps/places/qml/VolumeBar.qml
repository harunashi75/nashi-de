pragma ComponentBehavior: Bound

import QtQuick
import NashiKit

// Les volumes d'un disque côte à côte, largeur proportionnelle à la taille.
// Calme : des contours fins ; la part prise, un voile ; le choisi, en lumière.
Item {
    id: bar

    required property var client
    required property var volumes
    required property real driveSize
    property int currentIndex: -1

    signal chosen(int index)

    readonly property int gap: 3
    readonly property int minimumWidth: 44

    // Largeurs : proportionnelles, sans passer sous le minimum
    readonly property var widths: {
        const count = volumes.length
        const room = width - gap * Math.max(0, count - 1)
        if (count === 0 || room <= 0)
            return []
        let total = 0
        for (const volume of volumes)
            total += volume.size
        if (total <= 0)
            return volumes.map(() => room / count)
        let result = volumes.map(volume => Math.max(minimumWidth, room * volume.size / total))
        for (let pass = 0; pass < 4; ++pass) {
            const sum = result.reduce((a, b) => a + b, 0)
            if (sum <= room + 0.5)
                break
            const fixed = result.reduce((a, w) => a + (w <= minimumWidth ? w : 0), 0)
            const flexible = sum - fixed
            const scale = flexible > 0 ? Math.max(0, (room - fixed) / flexible) : 1
            result = result.map(w => w <= minimumWidth ? w : Math.max(minimumWidth, w * scale))
        }
        return result
    }

    implicitHeight: 66

    Row {
        spacing: bar.gap

        Repeater {
            model: bar.volumes

            Rectangle {
                id: segment

                required property var modelData
                required property int index
                readonly property bool selected: index === bar.currentIndex
                readonly property real fill: modelData.total > 0 ? Math.min(1, modelData.used / modelData.total) : 0

                width: bar.widths[index] ?? bar.minimumWidth
                height: bar.height
                radius: Theme.radiusSmall
                color: "transparent"
                border.width: 1
                border.color: selected || activeFocus ? Theme.accentColor : Theme.outlineColor
                clip: true
                activeFocusOnTab: true
                Accessible.role: Accessible.Button
                Accessible.name: (modelData.free ? qsTr("Espace libre") : (modelData.label || modelData.name || modelData.device))
                    + ", " + bar.client.formatSize(modelData.size)
                Keys.onReturnPressed: bar.chosen(index)
                Keys.onSpacePressed: bar.chosen(index)

                // Part utilisée
                Rectangle {
                    visible: !segment.modelData.free
                    width: parent.width * segment.fill
                    height: parent.height
                    color: Theme.withAlpha(Theme.textColor, 0.06)
                }

                Column {
                    anchors.fill: parent
                    anchors.margins: 9
                    spacing: 3

                    Text {
                        width: parent.width
                        textFormat: Text.PlainText
                        text: segment.modelData.free ? qsTr("libre")
                            : (segment.modelData.label || segment.modelData.name || segment.modelData.typeName
                               || segment.modelData.device.replace("/dev/", ""))
                        color: segment.selected ? Theme.textColor : Theme.mutedTextColor
                        font.pixelSize: Theme.scaled(13)
                        elide: Text.ElideRight
                    }
                    Text {
                        width: parent.width
                        textFormat: Text.PlainText
                        text: (segment.modelData.fs ? segment.modelData.fs + " · " : "")
                            + bar.client.formatSize(segment.modelData.size)
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.fontCaption
                        elide: Text.ElideRight
                    }
                    Text {
                        width: parent.width
                        visible: segment.modelData.mounted || segment.modelData.swap
                        textFormat: Text.PlainText
                        text: segment.modelData.swap ? qsTr("actif") : segment.modelData.mountPoint
                        color: Theme.subtleTextColor
                        font.pixelSize: Theme.fontCaption
                        elide: Text.ElideMiddle
                    }
                }

                HoverHandler { id: hover }
                TapHandler {
                    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad | PointerDevice.Stylus
                    onTapped: bar.chosen(segment.index)
                }
                Rectangle {
                    anchors.fill: parent
                    radius: parent.radius
                    color: Theme.textColor
                    opacity: hover.hovered && !segment.selected ? 0.04 : 0
                }
            }
        }
    }
}
