pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiSettings

Rectangle {
    id: arrangement

    required property var outputs
    required property int selectedId
    required property bool editable
    signal selected(int id)

    readonly property var activeOutputs: outputs.filter(output => output.enabled && output.width > 0 && output.height > 0)
    readonly property real leftEdge: Math.min(...activeOutputs.map(output => output.x))
    readonly property real topEdge: Math.min(...activeOutputs.map(output => output.y))
    readonly property real desktopWidth: Math.max(...activeOutputs.map(output => output.x + output.width)) - leftEdge
    readonly property real desktopHeight: Math.max(...activeOutputs.map(output => output.y + output.height)) - topEdge
    readonly property real ratio: activeOutputs.length === 0 ? 1
        : Math.min((width - 56) / desktopWidth, (height - 56) / desktopHeight)
    readonly property real startX: (width - desktopWidth * ratio) / 2
    readonly property real startY: (height - desktopHeight * ratio) / 2

    Layout.fillWidth: true
    implicitHeight: 184
    radius: Theme.radiusMedium
    color: Theme.cardColor
    clip: true

    Repeater {
        model: arrangement.activeOutputs

        Rectangle {
            id: tile

            required property var modelData
            readonly property int outputId: modelData.id
            readonly property bool chosen: arrangement.selectedId === outputId
            readonly property bool movable: arrangement.editable && modelData.positionable
                && arrangement.activeOutputs.length > 1
            property real deltaX: 0
            property real deltaY: 0

            x: arrangement.startX + (modelData.x - arrangement.leftEdge) * arrangement.ratio + deltaX
            y: arrangement.startY + (modelData.y - arrangement.topEdge) * arrangement.ratio + deltaY
            width: modelData.width * arrangement.ratio
            height: modelData.height * arrangement.ratio
            z: drag.active ? 2 : chosen ? 1 : 0

            radius: 9
            color: chosen ? Theme.accentSoftColor : Theme.surfaceColor
            border.width: chosen || activeFocus ? 2 : 1
            border.color: chosen || activeFocus ? Theme.accentColor : Theme.hairlineColor
            activeFocusOnTab: true

            Accessible.role: Accessible.Button
            Accessible.name: modelData.primary ? qsTr("%1 (principal)").arg(modelData.name) : modelData.name
            Accessible.onPressAction: arrangement.selected(outputId)
            Keys.onSpacePressed: arrangement.selected(outputId)
            Keys.onReturnPressed: arrangement.selected(outputId)
            Keys.onPressed: event => {
                if (!movable)
                    return
                const step = event.modifiers & Qt.ShiftModifier ? 100 : 20
                let dx = 0
                let dy = 0
                switch (event.key) {
                case Qt.Key_Left: dx = -step; break
                case Qt.Key_Right: dx = step; break
                case Qt.Key_Up: dy = -step; break
                case Qt.Key_Down: dy = step; break
                default: return
                }
                event.accepted = true
                arrangement.selected(outputId)
                ScreenSettings.moveOutput(outputId, modelData.x + dx, modelData.y + dy)
            }

            Text {
                anchors {
                    left: parent.left
                    right: parent.right
                    verticalCenter: parent.verticalCenter
                    margins: 8
                }
                text: tile.modelData.name
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: 13
                font.weight: tile.chosen ? Font.DemiBold : Font.Normal
                color: Theme.textColor
            }

            TapHandler {
                onTapped: arrangement.selected(tile.outputId)
            }

            HoverHandler {
                cursorShape: tile.movable ? Qt.OpenHandCursor : Qt.PointingHandCursor
            }

            DragHandler {
                id: drag
                target: null
                enabled: tile.movable
                cursorShape: Qt.ClosedHandCursor
                onActiveTranslationChanged: {
                    if (active) {
                        tile.deltaX = activeTranslation.x
                        tile.deltaY = activeTranslation.y
                    }
                }
                onActiveChanged: {
                    if (active) {
                        arrangement.selected(tile.outputId)
                        return
                    }
                    if (tile.deltaX === 0 && tile.deltaY === 0)
                        return
                    const x = tile.modelData.x + tile.deltaX / arrangement.ratio
                    const y = tile.modelData.y + tile.deltaY / arrangement.ratio
                    tile.deltaX = 0
                    tile.deltaY = 0
                    ScreenSettings.moveOutput(tile.outputId, x, y, Math.round(8 / arrangement.ratio))
                }
            }
        }
    }
}
