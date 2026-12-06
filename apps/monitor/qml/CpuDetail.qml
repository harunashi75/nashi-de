import QtQuick
import QtQuick.Layouts
import NashiKit

DetailFrame {
    id: page

    required property var resource
    required property string span
    property string view: "global"

    title: "Processeur"
    subtitle: resource.model

    GraphCard {
        Layout.fillWidth: true
        title: "Utilisation du processeur"
        scale: "100 %"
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
            text: "Utilisation par cœur logique"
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
            { value: "global", text: "Global" },
            { value: "cores", text: "Par cœur" }
        ]
        current: page.view
        onActivated: value => page.view = value
    }

    NCard {
        Layout.fillWidth: true

        StatFlow {
            Layout.fillWidth: true
            model: [
                { label: "Utilisation", value: Fmt.percent(page.resource.value), large: true },
                { label: "Vitesse", value: page.resource.frequency > 0 ? Fmt.frequency(page.resource.frequency) : "", large: true },
                { label: "Processus", value: page.resource.processes, large: true },
                { label: "Threads", value: page.resource.threadCount > 0 ? page.resource.threadCount : "", large: true },
                { label: "Temps de fonctionnement", value: Fmt.duration(page.resource.uptime), large: true },
                { label: "Température", value: page.resource.temperature > 0 ? Fmt.temperature(page.resource.temperature) : "", large: true }
            ]
        }
    }

    NCard {
        Layout.fillWidth: true

        StatFlow {
            Layout.fillWidth: true
            cellWidth: 200
            model: [
                { label: "Vitesse maximale", value: page.resource.maxFrequency > 0 ? Fmt.frequency(page.resource.maxFrequency) : "" },
                { label: "Vitesse minimale", value: page.resource.minFrequency > 0 ? Fmt.frequency(page.resource.minFrequency) : "" },
                { label: "Régulateur", value: page.resource.governor },
                { label: "Sockets", value: page.resource.sockets },
                { label: "Cœurs", value: page.resource.cores },
                { label: "Processeurs logiques", value: page.resource.threads },
                { label: "Virtualisation", value: page.resource.hypervisor ? "Machine virtuelle"
                    : page.resource.virtualization ? "Activée" : "Non disponible" },
                { label: "Charge moyenne (1 / 5 / 15 min)", value: page.resource.load.map(v => Fmt.number(v, 2)).join("  ") },
                { label: "Cache L1", value: page.resource.l1d > 0
                    ? Fmt.size(page.resource.l1d + page.resource.l1i) : "" },
                { label: "Cache L2", value: page.resource.l2 > 0 ? Fmt.size(page.resource.l2) : "" },
                { label: "Cache L3", value: page.resource.l3 > 0 ? Fmt.size(page.resource.l3) : "" }
            ]
        }
    }
}
