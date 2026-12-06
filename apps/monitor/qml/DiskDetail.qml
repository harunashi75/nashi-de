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
        title: qsTr("Temps d’activité")
        scale: Fmt.percent(100)
        span: page.span
        graphHeight: 140
        graph.values: page.resource.history
    }

    GraphCard {
        Layout.fillWidth: true
        title: qsTr("Débit de transfert · lecture et écriture")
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
                { label: qsTr("Activité"), value: Fmt.percent(page.resource.value), large: true },
                { label: qsTr("Temps de réponse"), value: Fmt.number(page.resource.response, 1) + " ms", large: true },
                { label: qsTr("Lecture"), value: Fmt.rate(page.resource.readRate), large: true },
                { label: qsTr("Écriture"), value: Fmt.rate(page.resource.writeRate), large: true },
                { label: qsTr("Capacité"), value: Fmt.size(page.resource.capacity) },
                { label: qsTr("Occupé"), value: page.resource.mountedTotal > 0
                    ? qsTr("%1 sur %2").arg(Fmt.size(page.resource.used)).arg(Fmt.size(page.resource.mountedTotal)) : "" },
                { label: qsTr("Type"), value: page.resource.type },
                { label: qsTr("Périphérique"), value: "/dev/" + page.resource.device },
                { label: qsTr("Disque système"), value: page.resource.system ? qsTr("Oui") : qsTr("Non") }
            ]
        }
    }
}
