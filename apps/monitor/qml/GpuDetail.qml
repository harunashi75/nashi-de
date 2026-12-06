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
        title: qsTr("Utilisation du GPU")
        scale: Fmt.percent(100)
        span: page.span
        graphHeight: 170
        graph.values: page.resource.history
    }

    GraphCard {
        Layout.fillWidth: true
        visible: page.resource.vramTotal > 0
        title: qsTr("Mémoire vidéo")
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
                { label: qsTr("Utilisation"), value: Fmt.percent(page.resource.value), large: true },
                { label: qsTr("Mémoire vidéo"), value: page.resource.vramTotal > 0
                    ? qsTr("%1 sur %2").arg(Fmt.size(page.resource.vramUsed)).arg(Fmt.size(page.resource.vramTotal)) : "", large: true },
                { label: qsTr("Température"), value: page.resource.temperature > 0
                    ? Fmt.temperature(page.resource.temperature) : "", large: true },
                { label: qsTr("Consommation"), value: page.resource.power > 0
                    ? Fmt.number(page.resource.power, 0) + " W"
                        + (page.resource.powerCap > 0 ? " " + qsTr("sur %1").arg(Fmt.number(page.resource.powerCap, 0) + " W") : "") : "" },
                { label: qsTr("Fréquence du GPU"), value: page.resource.coreClock > 0 ? Fmt.frequency(page.resource.coreClock) : "" },
                { label: qsTr("Fréquence de la mémoire"), value: page.resource.memoryClock > 0 ? Fmt.frequency(page.resource.memoryClock) : "" },
                { label: qsTr("Ventilateur"), value: page.resource.fan > 0 ? qsTr("%1 tr/min").arg(page.resource.fan) : "" },
                { label: qsTr("Mémoire partagée (GTT)"), value: page.resource.gttTotal > 0
                    ? qsTr("%1 sur %2").arg(Fmt.size(page.resource.gttUsed)).arg(Fmt.size(page.resource.gttTotal)) : "" },
                { label: qsTr("Pilote"), value: page.resource.driver }
            ]
        }
    }
}
