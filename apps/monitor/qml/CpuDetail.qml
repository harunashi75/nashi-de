import QtQuick
import QtQuick.Layouts
import NashiKit

DetailFrame {
    id: page

    required property var resource
    required property string span
    property string view: "global"

    title: qsTr("Processeur")
    subtitle: resource.model

    GraphCard {
        Layout.fillWidth: true
        title: qsTr("Utilisation du processeur")
        scale: Fmt.percent(100)
        span: page.span
        graphHeight: 190
        graph.values: page.resource.history
        visible: page.view === "global"
    }

    NCard {
        Layout.fillWidth: true
        visible: page.view === "cores"
        spacing: 8

        Text {
            text: qsTr("Utilisation par cœur logique")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }

        Flow {
            id: cores

            readonly property int columns: Math.max(1, Math.floor((width + spacing) / (170 + spacing)))

            Layout.fillWidth: true
            spacing: 8

            Repeater {
                model: page.view === "cores" ? page.resource.coreHistory.length : 0

                Item {
                    id: cell

                    required property int index

                    width: (cores.width - (cores.columns - 1) * cores.spacing) / cores.columns
                    height: 74

                    Graph {
                        anchors.fill: parent
                        values: page.resource.coreHistory[cell.index] ?? []
                        grid: false
                    }

                    Text {
                        x: 8
                        y: 5
                        text: cell.index + 1
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.fontCaption
                    }

                    Text {
                        anchors { right: parent.right; top: parent.top; margins: 5 }
                        text: Fmt.percent(page.resource.coreUsage[cell.index] ?? 0)
                        color: Theme.textColor
                        font.pixelSize: Theme.fontCaption
                    }
                }
            }
        }
    }

    NSegmented {
        Layout.alignment: Qt.AlignHCenter
        implicitWidth: 280
        implicitHeight: 36
        options: [
            { value: "global", text: qsTr("Global") },
            { value: "cores", text: qsTr("Par cœur") }
        ]
        current: page.view
        onActivated: value => page.view = value
    }

    NCard {
        Layout.fillWidth: true

        StatFlow {
            Layout.fillWidth: true
            model: [
                { label: qsTr("Utilisation"), value: Fmt.percent(page.resource.value), large: true },
                { label: qsTr("Vitesse"), value: page.resource.frequency > 0 ? Fmt.frequency(page.resource.frequency) : "", large: true },
                { label: qsTr("Processus"), value: page.resource.processes, large: true },
                { label: qsTr("Threads"), value: page.resource.threadCount > 0 ? page.resource.threadCount : "", large: true },
                { label: qsTr("Temps de fonctionnement"), value: Fmt.duration(page.resource.uptime), large: true },
                { label: qsTr("Température"), value: page.resource.temperature > 0 ? Fmt.temperature(page.resource.temperature) : "", large: true }
            ]
        }
    }

    NCard {
        Layout.fillWidth: true

        StatFlow {
            Layout.fillWidth: true
            cellWidth: 200
            model: [
                { label: qsTr("Vitesse maximale"), value: page.resource.maxFrequency > 0 ? Fmt.frequency(page.resource.maxFrequency) : "" },
                { label: qsTr("Vitesse minimale"), value: page.resource.minFrequency > 0 ? Fmt.frequency(page.resource.minFrequency) : "" },
                { label: qsTr("Régulateur"), value: page.resource.governor },
                { label: qsTr("Sockets"), value: page.resource.sockets },
                { label: qsTr("Cœurs"), value: page.resource.cores },
                { label: qsTr("Processeurs logiques"), value: page.resource.threads },
                { label: qsTr("Virtualisation"), value: page.resource.hypervisor ? qsTr("Machine virtuelle")
                    : page.resource.virtualization ? qsTr("Activée") : qsTr("Non disponible") },
                { label: qsTr("Charge moyenne (1 / 5 / 15 min)"), value: page.resource.load.map(v => Fmt.number(v, 2)).join("  ") },
                { label: qsTr("Cache L1"), value: page.resource.l1d > 0
                    ? Fmt.size(page.resource.l1d + page.resource.l1i) : "" },
                { label: qsTr("Cache L2"), value: page.resource.l2 > 0 ? Fmt.size(page.resource.l2) : "" },
                { label: qsTr("Cache L3"), value: page.resource.l3 > 0 ? Fmt.size(page.resource.l3) : "" }
            ]
        }
    }
}
