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
        title: "Utilisation du GPU"
        scale: "100 %"
        span: page.span
        graphHeight: 170
        graph.values: page.resource.history
    }

    GraphCard {
        Layout.fillWidth: true
        visible: page.resource.vramTotal > 0
        title: "Mémoire vidéo"
        scale: Fmt.size(page.resource.vramTotal)
        span: page.span
        graphHeight: 90
        graph.values: page.resource.memoryHistory
    }

    NCard {
        Layout.fillWidth: true

        StatFlow {
            Layout.fillWidth: true
            model: [
                { label: "Utilisation", value: Fmt.percent(page.resource.value), large: true },
                { label: "Mémoire vidéo", value: page.resource.vramTotal > 0
                    ? Fmt.size(page.resource.vramUsed) + " sur " + Fmt.size(page.resource.vramTotal) : "", large: true },
                { label: "Température", value: page.resource.temperature > 0
                    ? Fmt.temperature(page.resource.temperature) : "", large: true },
                { label: "Consommation", value: page.resource.power > 0
                    ? Fmt.number(page.resource.power, 0) + " W"
                        + (page.resource.powerCap > 0 ? " sur " + Fmt.number(page.resource.powerCap, 0) + " W" : "") : "" },
                { label: "Fréquence du GPU", value: page.resource.coreClock > 0 ? Fmt.frequency(page.resource.coreClock) : "" },
                { label: "Fréquence de la mémoire", value: page.resource.memoryClock > 0 ? Fmt.frequency(page.resource.memoryClock) : "" },
                { label: "Ventilateur", value: page.resource.fan > 0 ? page.resource.fan + " tr/min" : "" },
                { label: "Mémoire partagée (GTT)", value: page.resource.gttTotal > 0
                    ? Fmt.size(page.resource.gttUsed) + " sur " + Fmt.size(page.resource.gttTotal) : "" },
                { label: "Pilote", value: page.resource.driver }
            ]
        }
    }
}
