import QtQuick
import QtQuick.Layouts
import NashiKit

DetailFrame {
    id: page

    required property var resource
    required property string span

    readonly property real total: Math.max(1, resource.total)
    readonly property real cachedOnly: Math.min(resource.cached, Math.max(0, resource.total - resource.used))
    readonly property real buffersOnly: Math.min(resource.buffers, Math.max(0, resource.total - resource.used - cachedOnly))

    title: qsTr("Mémoire")
    subtitle: Fmt.size(resource.total)

    GraphCard {
        Layout.fillWidth: true
        title: qsTr("Utilisation de la mémoire")
        scale: Fmt.size(page.resource.total)
        span: page.span
        graphHeight: 170
        graph.values: page.resource.history
    }

    NCard {
        Layout.fillWidth: true
        spacing: 8

        Text {
            text: qsTr("Composition de la mémoire")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 26
            radius: Theme.radiusSmall - 4
            color: Theme.panelColor
            clip: true

            Row {
                anchors.fill: parent

                Rectangle {
                    width: parent.width * page.resource.used / page.total
                    height: parent.height
                    color: Theme.accentColor
                }

                Rectangle {
                    width: parent.width * page.cachedOnly / page.total
                    height: parent.height
                    color: Theme.accentSecondaryColor
                    opacity: 0.7
                }

                Rectangle {
                    width: parent.width * page.buffersOnly / page.total
                    height: parent.height
                    color: Theme.accentSoftColor
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 18

            Repeater {
                model: [
                    { text: qsTr("Utilisée"), color: Theme.accentColor },
                    { text: qsTr("En cache"), color: Theme.accentSecondaryColor },
                    { text: qsTr("Tampons"), color: Theme.accentSoftColor },
                    { text: qsTr("Libre"), color: Theme.panelColor }
                ]

                Row {
                    id: legend

                    required property var modelData

                    spacing: 6

                    Rectangle {
                        width: 10
                        height: 10
                        radius: 5
                        anchors.verticalCenter: parent.verticalCenter
                        color: legend.modelData.color
                        border.width: 1
                        border.color: Theme.hairlineColor
                    }

                    Text {
                        text: legend.modelData.text
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.fontSmall
                    }
                }
            }

            Item { Layout.fillWidth: true }
        }
    }

    GraphCard {
        Layout.fillWidth: true
        visible: page.resource.swapTotal > 0
        title: qsTr("Mémoire d’échange")
        scale: Fmt.size(page.resource.swapTotal)
        span: page.span
        graphHeight: 80
        graph.values: page.resource.swapHistory
    }

    NCard {
        Layout.fillWidth: true

        StatFlow {
            Layout.fillWidth: true
            model: [
                { label: qsTr("Utilisée"), value: Fmt.size(page.resource.used), large: true },
                { label: qsTr("Disponible"), value: Fmt.size(page.resource.available), large: true },
                { label: qsTr("Libre"), value: Fmt.size(page.resource.free), large: true },
                { label: qsTr("En cache"), value: Fmt.size(page.resource.cached) },
                { label: qsTr("Tampons"), value: Fmt.size(page.resource.buffers) },
                { label: qsTr("Partagée"), value: Fmt.size(page.resource.shared) },
                { label: qsTr("À écrire sur disque"), value: Fmt.size(page.resource.dirty) },
                { label: qsTr("Échange utilisé"), value: page.resource.swapTotal > 0
                    ? qsTr("%1 sur %2").arg(Fmt.size(page.resource.swapUsed)).arg(Fmt.size(page.resource.swapTotal)) : "" }
            ]
        }
    }
}
