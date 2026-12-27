pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiInstall

// Le Wi-Fi, par NetworkManager : les réseaux autour, et leur mot de passe.
// Facultatif : l'installation copie la clé, sans Internet.
PageScroll {
    id: page

    required property InstallChoices choices

    readonly property var wifi: Installer.wifi
    readonly property var network: Installer.network
    // Le réseau dont on demande le mot de passe
    property string asking: ""
    property string problem: ""

    function choose(entry) {
        problem = ""
        if (entry.active)
            return
        if (entry.secured && !entry.known) {
            asking = asking === entry.ssid ? "" : entry.ssid
        } else {
            asking = ""
            wifi.connectTo(entry.ssid)
        }
    }

    function strengthLabel(entry) {
        if (wifi.connectingSsid === entry.ssid)
            return qsTr("connexion…")
        if (entry.active)
            return qsTr("connecté")
        const signal = entry.strength >= 65 ? qsTr("fort") : entry.strength >= 35 ? qsTr("moyen") : qsTr("faible")
        return entry.enterprise ? qsTr("%1 · entreprise, pas pris en charge").arg(signal)
            : entry.secured ? qsTr("%1 · protégé").arg(signal) : qsTr("%1 · ouvert").arg(signal)
    }

    spacing: 4
    onVisibleChanged: {
        asking = ""
        problem = ""
        choices.secretTyping = false
        if (visible)
            wifi.scan()
    }

    Connections {
        target: page.wifi
        function onNetworksChanged() {
            if (page.wifi.networks.some(entry => entry.active))
                page.problem = ""
        }
        function onErrorOccurred(message) { page.problem = message }
        // La carte Wi-Fi peut arriver après la page
        function onAvailableChanged() { if (page.visible) page.wifi.scan() }
    }

    Repeater {
        model: page.network.wifiEnabled ? page.wifi.networks : []

        delegate: ColumnLayout {
            id: entry

            required property var modelData

            Layout.alignment: Qt.AlignHCenter
            spacing: 0

            PlaceChoice {
                available: !entry.modelData.enterprise
                chosen: entry.modelData.active
                title: entry.modelData.ssid
                note: page.strengthLabel(entry.modelData)
                onPicked: page.choose(entry.modelData)
            }
            NTextField {
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: 300
                Layout.bottomMargin: 6
                visible: page.asking === entry.modelData.ssid
                horizontalAlignment: TextInput.AlignHCenter
                echoMode: TextInput.Password
                placeholderText: qsTr("mot de passe, puis Entrée")
                Accessible.name: qsTr("Mot de passe de %1").arg(entry.modelData.ssid)
                onVisibleChanged: {
                    clear()
                    if (visible)
                        forceActiveFocus()
                }
                onActiveFocusChanged: page.choices.secretTyping = activeFocus
                onAccepted: {
                    if (text === "")
                        return
                    page.problem = ""
                    page.wifi.connectTo(entry.modelData.ssid, text)
                    page.asking = ""
                }
            }
        }
    }

    Text {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        textFormat: Text.PlainText
        visible: text !== ""
        text: page.problem !== "" ? page.problem
            : !page.wifi.available ? (page.choices.online ? "" : qsTr("Je ne vois pas de carte Wi-Fi. Branche un câble, ou passe."))
            : !page.network.wifiEnabled ? qsTr("Le Wi-Fi est désactivé.")
            : page.wifi.networks.length > 0 ? ""
            : page.wifi.scanning ? qsTr("Je cherche les réseaux…") : qsTr("Aucun réseau autour.")
        color: page.problem !== "" ? Theme.dangerColor : Theme.subtleTextColor
        font.pixelSize: Theme.scaled(14)
    }

    NButton {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: 8
        visible: page.wifi.available
        enabled: !page.wifi.scanning
        text: page.network.wifiEnabled ? qsTr("cherche encore") : qsTr("active le Wi-Fi")
        onClicked: {
            if (page.network.wifiEnabled)
                page.wifi.scan()
            else
                page.network.setWifiEnabled(true)
        }
    }

    Text {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: 6
        visible: page.choices.online && page.wifi.networks.some(entry => entry.active)
        text: qsTr("Ce réseau sera gardé sur le système installé.")
        color: Theme.subtleTextColor
        font.pixelSize: Theme.scaled(13)
    }
}
