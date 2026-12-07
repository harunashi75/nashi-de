pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiUI
import NashiKit

// Sorties audio (haut-parleurs, casque, HDMI, Bluetooth…) : un clic
// en fait la sortie par défaut, les flux en cours la suivent.
ColumnLayout {
    id: list

    spacing: 2

    Repeater {
        model: AudioControl.outputs

        delegate: Rectangle {
            id: output

            required property var modelData

            Layout.fillWidth: true
            implicitHeight: 40

            radius: 12
            color: mouse.containsMouse || activeFocus ? Theme.panelColor : "transparent"
            border.width: activeFocus ? 2 : 0
            border.color: Theme.accentTextColor

            activeFocusOnTab: true
            Accessible.role: Accessible.RadioButton
            Accessible.name: modelData.description
            Accessible.checkable: true
            Accessible.checked: modelData.active
            Accessible.onPressAction: AudioControl.setOutput(modelData.name)
            Keys.onReturnPressed: AudioControl.setOutput(modelData.name)
            Keys.onSpacePressed: AudioControl.setOutput(modelData.name)

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                spacing: 10

                NIcon {
                    name: output.modelData.kind === "headphones"
                        ? "audio-headphones-symbolic"
                        : "audio-volume-high-symbolic"
                    tint: output.modelData.active ? Theme.accentTextColor : Theme.mutedTextColor
                    size: 18
                }

                Text {
                    Layout.fillWidth: true

                    text: output.modelData.description
                    textFormat: Text.PlainText
                    color: Theme.textColor
                    font.pixelSize: 13
                    font.weight: output.modelData.active ? Font.Bold : Font.Normal
                    elide: Text.ElideRight
                }

                Text {
                    visible: output.modelData.active
                    text: "✓"
                    color: Theme.accentTextColor
                    font.pixelSize: 14
                }
            }

            MouseArea {
                id: mouse

                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor

                onClicked: AudioControl.setOutput(output.modelData.name)
            }
        }
    }
}
