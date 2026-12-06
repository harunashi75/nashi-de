import QtQuick
import QtQuick.Layouts
import NashiKit

DetailFrame {
    id: page

    required property var resource
    required property string span

    title: resource.type
    subtitle: resource.name

    GraphCard {
        id: card

        Layout.fillWidth: true
        title: "Débit · réception et envoi"
        scale: Fmt.bitRate(graph.maximum)
        span: page.span
        graphHeight: 190
        graph.fixedScale: false
        graph.minimumScale: 12500
        graph.values: page.resource.history
        graph.values2: page.resource.history2
    }

    NCard {
        Layout.fillWidth: true

        StatFlow {
            Layout.fillWidth: true
            model: [
                { label: "Réception", value: Fmt.bitRate(page.resource.receiveRate), large: true },
                { label: "Envoi", value: Fmt.bitRate(page.resource.sendRate), large: true },
                { label: "Total reçu", value: Fmt.size(page.resource.received) },
                { label: "Total envoyé", value: Fmt.size(page.resource.sent) },
                { label: "État", value: page.resource.state === "up" ? "Connecté"
                    : page.resource.state === "down" ? "Déconnecté" : page.resource.state },
                { label: "Débit de la liaison", value: page.resource.speed > 0
                    ? Fmt.number(page.resource.speed, 0) + " Mb/s" : "" },
                { label: "Adresse IPv4", value: page.resource.ipv4 },
                { label: "Adresse IPv6", value: page.resource.ipv6 },
                { label: "Adresse MAC", value: page.resource.mac },
                { label: "MTU", value: page.resource.mtu > 0 ? page.resource.mtu : "" }
            ]
        }
    }
}
