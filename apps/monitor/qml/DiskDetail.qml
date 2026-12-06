import QtQuick
import QtQuick.Layouts
import NashiKit

DetailFrame {
    id: page

    required property var resource
    required property string span

    title: resource.title
    subtitle: resource.name

    GraphCard {
        Layout.fillWidth: true
        title: "Temps d’activité"
        scale: "100 %"
        span: page.span
        graphHeight: 140
        graph.values: page.resource.history
    }

    GraphCard {
        Layout.fillWidth: true
        title: "Débit de transfert · lecture et écriture"
        scale: Fmt.rate(graph.maximum)
        span: page.span
        graphHeight: 110
        graph.fixedScale: false
        graph.minimumScale: 1024 * 1024
        graph.values: page.resource.readHistory
        graph.values2: page.resource.writeHistory
    }

    NCard {
        Layout.fillWidth: true

        StatFlow {
            Layout.fillWidth: true
            model: [
                { label: "Activité", value: Fmt.percent(page.resource.value), large: true },
                { label: "Temps de réponse", value: Fmt.number(page.resource.response, 1) + " ms", large: true },
                { label: "Lecture", value: Fmt.rate(page.resource.readRate), large: true },
                { label: "Écriture", value: Fmt.rate(page.resource.writeRate), large: true },
                { label: "Capacité", value: Fmt.size(page.resource.capacity) },
                { label: "Occupé", value: page.resource.mountedTotal > 0
                    ? Fmt.size(page.resource.used) + " sur " + Fmt.size(page.resource.mountedTotal) : "" },
                { label: "Type", value: page.resource.type },
                { label: "Périphérique", value: "/dev/" + page.resource.device },
                { label: "Disque système", value: page.resource.system ? "Oui" : "Non" }
            ]
        }
    }
}
