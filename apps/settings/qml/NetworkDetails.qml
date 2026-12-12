pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import NashiKit
import NashiSettings

ColumnLayout {
    id: section

    readonly property var details: NetworkSettings.details
    property string editingId: ""
    readonly property bool editingDns: editingId !== "" && editingId === NetworkSettings.selected
    readonly property bool ipv4Enabled: details["ipv4.method"] !== "disabled"
    readonly property bool ipv6Enabled: !["disabled", "ignore"].includes(details["ipv6.method"])

    spacing: 8
    Layout.fillWidth: true
    Component.onCompleted: NetworkSettings.refresh()

    Timer {
        interval: 5000
        running: true
        repeat: true
        onTriggered: NetworkSettings.refresh()
    }

    Connections {
        target: NetworkSettings
        function onFailed(text) {
            if (section.editingDns)
                dnsError.show(text)
            else
                vpnError.show(text)
        }
        function onNotice(text) {
            section.editingId = ""
            statusText.text = text
            statusTimer.restart()
        }
    }

    NFileDialog {
        id: vpnFile
        title: qsTr("Importer un profil VPN")
        patterns: ["*.ovpn", "*.conf"]
        onChosenUrls: urls => NetworkSettings.importVpn(urls[0])
    }

    SectionLabel { text: qsTr("Connexion") }

    SettingsGroup {
        SettingRow {
            title: NetworkSettings.connections.length > 0 ? qsTr("Connexion active") : qsTr("Aucune connexion active")
            description: section.details.device
                ? section.details.type + " · " + section.details.device : ""

            SettingCombo {
                visible: NetworkSettings.connections.length > 0
                enabled: !NetworkSettings.busy
                Accessible.name: qsTr("Connexion active")
                model: NetworkSettings.connections
                selectedId: NetworkSettings.selected
                onChosen: id => NetworkSettings.select(id)
            }
        }

        Repeater {
            model: [
                { key: "ipv4", title: qsTr("Adresse IPv4") },
                { key: "ipv6", title: qsTr("Adresse IPv6") },
                { key: "IP4.GATEWAY", title: qsTr("Passerelle IPv4") },
                { key: "IP6.GATEWAY", title: qsTr("Passerelle IPv6") },
                { key: "dns", title: qsTr("Serveurs DNS utilisés") }
            ]

            SettingRow {
                required property var modelData
                visible: !!section.details[modelData.key]
                divider: true
                title: modelData.title
                description: section.details[modelData.key] ?? ""
            }
        }

        SettingRow {
            visible: !!section.details.id && section.details.dnsEditable && (section.ipv4Enabled || section.ipv6Enabled)
            divider: true
            title: qsTr("DNS du profil")
            description: qsTr("Les serveurs manuels peuvent compléter ou remplacer ceux du réseau.")

            NButton {
                text: section.editingDns ? qsTr("Annuler") : qsTr("Modifier")
                enabled: !NetworkSettings.busy
                onClicked: {
                    if (section.editingDns) {
                        section.editingId = ""
                    } else {
                        dns4.text = section.details["ipv4.dns"] ?? ""
                        dns6.text = section.details["ipv6.dns"] ?? ""
                        auto4.checked = section.details["ipv4.ignore-auto-dns"] !== "yes"
                        auto6.checked = section.details["ipv6.ignore-auto-dns"] !== "yes"
                        section.editingId = NetworkSettings.selected
                    }
                }
            }
        }

        SettingRow {
            visible: section.editingDns && section.ipv4Enabled
            divider: true
            title: qsTr("Accepter les DNS IPv4 du réseau")

            OrbitSwitch {
                id: auto4
                enabled: !NetworkSettings.busy
                Accessible.name: qsTr("Accepter les DNS IPv4 du réseau")
                onToggled: value => checked = value
            }
        }

        SettingRow {
            visible: section.editingDns && section.ipv4Enabled
            divider: true
            title: qsTr("Serveurs DNS IPv4 manuels")

            NTextField {
                id: dns4
                enabled: !NetworkSettings.busy
                width: 240
                placeholderText: qsTr("Ex. 1.1.1.1, 9.9.9.9")
                Accessible.name: qsTr("Serveurs DNS IPv4 manuels")
            }
        }

        SettingRow {
            visible: section.editingDns && section.ipv6Enabled
            divider: true
            title: qsTr("Accepter les DNS IPv6 du réseau")

            OrbitSwitch {
                id: auto6
                enabled: !NetworkSettings.busy
                Accessible.name: qsTr("Accepter les DNS IPv6 du réseau")
                onToggled: value => checked = value
            }
        }

        SettingRow {
            visible: section.editingDns && section.ipv6Enabled
            divider: true
            title: qsTr("Serveurs DNS IPv6 manuels")

            NTextField {
                id: dns6
                enabled: !NetworkSettings.busy
                width: 240
                placeholderText: qsTr("Ex. 2606:4700:4700::1111")
                Accessible.name: qsTr("Serveurs DNS IPv6 manuels")
            }
        }

        ErrorBanner {
            id: dnsError
            visible: section.editingDns && message !== ""
        }

        SettingRow {
            visible: section.editingDns
            divider: true
            title: qsTr("Appliquer les DNS au profil")

            NButton {
                text: NetworkSettings.busy ? qsTr("Application…") : qsTr("Enregistrer")
                primary: true
                enabled: !NetworkSettings.busy
                onClicked: NetworkSettings.saveDns(section.editingId, auto4.checked, dns4.text, auto6.checked, dns6.text)
            }
        }

        SettingRow {
            id: statusText
            property string text: ""
            visible: text !== ""
            divider: true
            title: text
            Timer { id: statusTimer; interval: 8000; onTriggered: statusText.text = "" }
        }
    }

    SectionLabel { text: qsTr("VPN") }
    ErrorBanner { id: vpnError }

    SettingsGroup {
        SettingRow {
            title: qsTr("Profils VPN")
            description: !NetworkSettings.available ? qsTr("Configuration NetworkManager indisponible.")
                : NetworkSettings.vpns.length === 0 ? qsTr("Aucun profil VPN enregistré.") : ""

            NButton {
                text: qsTr("Importer")
                enabled: NetworkSettings.available && !NetworkSettings.busy
                onClicked: vpnFile.openFor("open", "")
            }
        }

        Repeater {
            model: NetworkSettings.vpns

            SettingRow {
                id: vpn
                required property var modelData
                divider: true
                title: modelData.label
                description: modelData.type + " · " + (modelData.transition ? qsTr("Transition en cours")
                    : modelData.active ? qsTr("Connecté") : qsTr("Déconnecté"))

                NButton {
                    text: vpn.modelData.active ? qsTr("Déconnecter") : "Connecter"
                    enabled: !NetworkSettings.busy && !vpn.modelData.transition
                    onClicked: NetworkSettings.changeVpn(vpn.modelData.id, !vpn.modelData.active)
                }
            }
        }
    }
}
