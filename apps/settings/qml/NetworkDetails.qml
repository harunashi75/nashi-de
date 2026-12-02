pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Dialogs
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

    FileDialog {
        id: vpnFile
        title: "Importer un profil VPN"
        nameFilters: ["Profils VPN (*.ovpn *.conf)"]
        onAccepted: NetworkSettings.importVpn(selectedFile)
    }

    SectionLabel { text: "Connexion" }

    SettingsGroup {
        SettingRow {
            title: NetworkSettings.connections.length > 0 ? "Connexion active" : "Aucune connexion active"
            description: section.details.device
                ? section.details.type + " · " + section.details.device : ""

            SettingCombo {
                visible: NetworkSettings.connections.length > 0
                enabled: !NetworkSettings.busy
                Accessible.name: "Connexion active"
                model: NetworkSettings.connections
                selectedId: NetworkSettings.selected
                onChosen: id => NetworkSettings.select(id)
            }
        }

        Repeater {
            model: [
                { key: "ipv4", title: "Adresse IPv4" },
                { key: "ipv6", title: "Adresse IPv6" },
                { key: "IP4.GATEWAY", title: "Passerelle IPv4" },
                { key: "IP6.GATEWAY", title: "Passerelle IPv6" },
                { key: "dns", title: "Serveurs DNS utilisés" }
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
            title: "DNS du profil"
            description: "Les serveurs manuels peuvent compléter ou remplacer ceux du réseau."

            NButton {
                text: section.editingDns ? "Annuler" : "Modifier"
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
            title: "Accepter les DNS IPv4 du réseau"

            NSwitch {
                id: auto4
                enabled: !NetworkSettings.busy
                Accessible.name: "Accepter les DNS IPv4 du réseau"
                onToggled: value => checked = value
            }
        }

        SettingRow {
            visible: section.editingDns && section.ipv4Enabled
            divider: true
            title: "Serveurs DNS IPv4 manuels"

            NTextField {
                id: dns4
                enabled: !NetworkSettings.busy
                width: 240
                placeholderText: "Ex. 1.1.1.1, 9.9.9.9"
                Accessible.name: "Serveurs DNS IPv4 manuels"
            }
        }

        SettingRow {
            visible: section.editingDns && section.ipv6Enabled
            divider: true
            title: "Accepter les DNS IPv6 du réseau"

            NSwitch {
                id: auto6
                enabled: !NetworkSettings.busy
                Accessible.name: "Accepter les DNS IPv6 du réseau"
                onToggled: value => checked = value
            }
        }

        SettingRow {
            visible: section.editingDns && section.ipv6Enabled
            divider: true
            title: "Serveurs DNS IPv6 manuels"

            NTextField {
                id: dns6
                enabled: !NetworkSettings.busy
                width: 240
                placeholderText: "Ex. 2606:4700:4700::1111"
                Accessible.name: "Serveurs DNS IPv6 manuels"
            }
        }

        ErrorBanner {
            id: dnsError
            visible: section.editingDns && message !== ""
        }

        SettingRow {
            visible: section.editingDns
            divider: true
            title: "Appliquer les DNS au profil"

            NButton {
                text: NetworkSettings.busy ? "Application…" : "Enregistrer"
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

    SectionLabel { text: "VPN" }
    ErrorBanner { id: vpnError }

    SettingsGroup {
        SettingRow {
            title: "Profils VPN"
            description: !NetworkSettings.available ? "Configuration NetworkManager indisponible."
                : NetworkSettings.vpns.length === 0 ? "Aucun profil VPN enregistré." : ""

            NButton {
                text: "Importer"
                enabled: NetworkSettings.available && !NetworkSettings.busy
                onClicked: vpnFile.open()
            }
        }

        Repeater {
            model: NetworkSettings.vpns

            SettingRow {
                id: vpn
                required property var modelData
                divider: true
                title: modelData.label
                description: modelData.type + " · " + (modelData.transition ? "Transition en cours"
                    : modelData.active ? "Connecté" : "Déconnecté")

                NButton {
                    text: vpn.modelData.active ? "Déconnecter" : "Connecter"
                    enabled: !NetworkSettings.busy && !vpn.modelData.transition
                    onClicked: NetworkSettings.changeVpn(vpn.modelData.id, !vpn.modelData.active)
                }
            }
        }
    }
}
