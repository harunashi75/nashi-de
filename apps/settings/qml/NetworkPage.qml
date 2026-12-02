pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Réseau : Wi-Fi (interrupteur, réseaux à proximité, connexion avec
// mot de passe) et état de la connexion filaire.
ColumnLayout {
    id: page

    spacing: 10

    // Réseau dont le champ mot de passe est ouvert
    property string passwordFor: ""

    Component.onCompleted: WifiNetworks.scan()

    Connections {
        target: WifiNetworks

        function onErrorOccurred(message) {
            errorBanner.show(message)
        }
    }

    PageHeader {
        title: "Réseau"
        subtitle: !NetworkControl.networkAvailable
            ? (NetworkSettings.available ? "" : "Le service NetworkManager est indisponible.")
            : NetworkControl.networkConnected
                ? (NetworkControl.ssid !== ""
                    ? "Connecté au Wi-Fi « " + NetworkControl.ssid + " »."
                    : "Connecté par câble.")
                : "Aucune connexion."
    }

    ErrorBanner {
        id: errorBanner
    }

    SettingsGroup {
        visible: NetworkControl.networkAvailable

        SettingRow {
            visible: NetworkControl.networkAvailable && NetworkControl.wifiAvailable

            title: "Wi-Fi"
            description: NetworkControl.wifiEnabled
                ? "Activé"
                : "Désactivé : aucun réseau sans fil ne sera utilisé."
            iconName: "network-wireless-symbolic"

            NSwitch {
                checked: NetworkControl.wifiEnabled
                onToggled: (value) => NetworkControl.setWifiEnabled(value)
            }
        }

        SettingRow {
            divider: true
            visible: NetworkControl.networkAvailable && !NetworkControl.wifiAvailable

            title: "Pas de carte Wi-Fi"
            description: "Cet ordinateur n'a pas d'interface sans fil (ou elle est désactivée)."
            iconName: "network-wireless-symbolic"
        }

        SettingRow {
            divider: true
            visible: NetworkControl.networkConnected && NetworkControl.ssid === ""

            title: "Connexion filaire"
            description: "Connecté"
            iconName: "network-wired-symbolic"
        }
    }

    NetworkDetails {}

    // ============================================================
    // Réseaux à proximité
    // ============================================================

    RowLayout {
        Layout.fillWidth: true
        Layout.topMargin: 14

        visible: WifiNetworks.available && NetworkControl.wifiEnabled

        SectionLabel {
            Layout.topMargin: 0
            Layout.fillWidth: true

            text: "Réseaux à proximité"
        }

        NButton {
            text: WifiNetworks.scanning ? "Recherche…" : "Actualiser"
            iconName: "view-refresh-symbolic"
            opacity: WifiNetworks.scanning ? 0.6 : 1

            onClicked: WifiNetworks.scan()
        }
    }

    NCard {
        Layout.fillWidth: true

        visible: WifiNetworks.available && NetworkControl.wifiEnabled
        padding: 8
        spacing: 2

        Text {
            Layout.fillWidth: true
            Layout.margins: 12

            visible: WifiNetworks.networks.length === 0
            text: WifiNetworks.scanning
                ? "Recherche des réseaux…"
                : "Aucun réseau trouvé."
            color: Theme.mutedTextColor
            font.pixelSize: 13
        }

        Repeater {
            model: WifiNetworks.networks

            delegate: ColumnLayout {
                id: network

                required property var modelData

                readonly property string ssid: modelData.ssid
                readonly property bool connecting: WifiNetworks.connectingSsid === ssid
                readonly property bool askingPassword: page.passwordFor === ssid

                Layout.fillWidth: true
                spacing: 0

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 54

                    radius: 13
                    color: rowMouse.containsMouse || network.askingPassword
                        ? Theme.panelCardHoverColor
                        : "transparent"

                    MouseArea {
                        id: rowMouse

                        anchors.fill: parent
                        hoverEnabled: true
                    }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 10

                        spacing: 12

                        NIcon {
                            name: network.modelData.strength > 75
                                ? "network-wireless-signal-excellent-symbolic"
                                : network.modelData.strength > 50
                                    ? "network-wireless-signal-good-symbolic"
                                    : network.modelData.strength > 25
                                        ? "network-wireless-signal-ok-symbolic"
                                        : "network-wireless-signal-weak-symbolic"
                            tint: network.modelData.active
                                ? Theme.accentColor
                                : Theme.mutedTextColor
                            size: 18
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 1

                            Text {
                                Layout.fillWidth: true

                                text: network.ssid
                                color: Theme.textColor
                                font.pixelSize: 13
                                font.weight: network.modelData.active
                                    ? Font.Bold
                                    : Font.DemiBold
                                elide: Text.ElideRight
                            }

                            Text {
                                text: network.connecting
                                    ? "Connexion…"
                                    : network.modelData.active
                                        ? "Connecté"
                                        : network.modelData.known
                                            ? "Enregistré"
                                            : network.modelData.secured
                                                ? "Protégé"
                                                : "Ouvert"
                                color: network.modelData.active || network.connecting
                                    ? Theme.accentColor
                                    : Theme.mutedTextColor
                                font.pixelSize: 11
                            }
                        }

                        NIcon {
                            visible: network.modelData.secured
                            name: "object-locked-symbolic"
                            tint: Theme.subtleTextColor
                            size: 14
                        }

                        NButton {
                            visible: network.modelData.known && !network.modelData.active
                                && rowMouse.containsMouse
                            text: "Oublier"
                            onClicked: WifiNetworks.forget(network.ssid)
                        }

                        NButton {
                            visible: !network.connecting
                            primary: !network.modelData.active

                            text: network.modelData.active ? "Déconnecter" : "Se connecter"

                            onClicked: {
                                if (network.modelData.active) {
                                    WifiNetworks.disconnectWifi()
                                } else if (network.modelData.secured
                                           && !network.modelData.known) {
                                    page.passwordFor = network.askingPassword ? "" : network.ssid
                                } else {
                                    WifiNetworks.connectTo(network.ssid)
                                }
                            }
                        }
                    }
                }

                // Mot de passe d'un nouveau réseau protégé
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 42
                    Layout.rightMargin: 10
                    Layout.topMargin: 6
                    Layout.bottomMargin: 10

                    visible: network.askingPassword
                    spacing: 8

                    onVisibleChanged: {
                        if (visible) {
                            passwordField.text = ""
                            passwordField.forceActiveFocus()
                        }
                    }

                    function join() {
                        if (passwordField.text === "")
                            return

                        WifiNetworks.connectTo(network.ssid, passwordField.text)
                        page.passwordFor = ""
                    }

                    NTextField {
                        id: passwordField

                        Layout.fillWidth: true

                        placeholderText: "Mot de passe de « " + network.ssid + " »"
                        echoMode: TextInput.Password

                        onAccepted: parent.join()
                        Keys.onEscapePressed: page.passwordFor = ""
                    }

                    NButton {
                        text: "Rejoindre"
                        primary: true
                        opacity: passwordField.text === "" ? 0.5 : 1

                        onClicked: parent.join()
                    }
                }
            }
        }
    }
}
