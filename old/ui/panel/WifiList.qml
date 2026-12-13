pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiUI
import NashiKit

// Réseaux Wi-Fi à proximité, dans les réglages rapides : un clic sur
// un réseau s'y connecte, mot de passe demandé pour un nouveau réseau
// protégé. Comme le sélecteur de réseau de GNOME.
Rectangle {
    id: list

    // Réseau dont le champ mot de passe est ouvert
    property string passwordFor: ""
    property string error: ""

    implicitHeight: content.implicitHeight + 16
    radius: Theme.radiusMedium
    color: Theme.surfaceColor

    Component.onCompleted: WifiNetworks.scan()

    Connections {
        target: WifiNetworks

        function onErrorOccurred(message) {
            list.error = message
        }
    }

    ColumnLayout {
        id: content

        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            margins: 8
        }

        spacing: 2

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 8
            Layout.rightMargin: 4

            Text {
                Layout.fillWidth: true

                text: qsTr("Réseaux Wi-Fi")
                color: Theme.textColor
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }

            ShellButton {
                quiet: true
                implicitHeight: 28
                text: WifiNetworks.scanning ? qsTr("Recherche…") : qsTr("Actualiser")
                enabled: !WifiNetworks.scanning
                onClicked: WifiNetworks.scan()
            }
        }

        Text {
            Layout.fillWidth: true
            Layout.margins: 8

            visible: list.error !== ""
            text: list.error
            color: Theme.dangerColor
            font.pixelSize: 12
            wrapMode: Text.Wrap
        }

        Text {
            Layout.fillWidth: true
            Layout.margins: 8

            visible: WifiNetworks.networks.length === 0
            text: !NetworkControl.wifiEnabled
                ? qsTr("Le Wi-Fi est désactivé.")
                : WifiNetworks.scanning
                    ? qsTr("Recherche des réseaux…")
                    : qsTr("Aucun réseau trouvé.")
            color: Theme.mutedTextColor
            font.pixelSize: 12
        }

        Flickable {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(rows.implicitHeight, 230)

            visible: WifiNetworks.networks.length > 0
            contentWidth: width
            contentHeight: rows.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ColumnLayout {
                id: rows

                width: parent.width
                spacing: 2

                Repeater {
                    model: WifiNetworks.networks

                    delegate: ColumnLayout {
                        id: network

                        required property var modelData

                        readonly property string ssid: modelData.ssid
                        readonly property bool connecting: WifiNetworks.connectingSsid === ssid
                        readonly property bool askingPassword: list.passwordFor === ssid

                        Layout.fillWidth: true
                        spacing: 0

                        function activate() {
                            list.error = ""

                            if (modelData.active)
                                WifiNetworks.disconnectWifi()
                            else if (modelData.secured && !modelData.known)
                                list.passwordFor = askingPassword ? "" : ssid
                            else
                                WifiNetworks.connectTo(ssid)
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 44

                            radius: 12
                            color: rowMouse.containsMouse || activeFocus || network.askingPassword
                                ? Theme.surfaceHoverColor : "transparent"
                            border.width: activeFocus ? 2 : 0
                            border.color: Theme.accentTextColor

                            activeFocusOnTab: true
                            Accessible.role: Accessible.Button
                            Accessible.name: network.ssid
                            Accessible.description: network.connecting ? qsTr("Connexion…")
                                : network.modelData.active ? qsTr("Connecté")
                                : network.modelData.secured ? qsTr("Protégé") : qsTr("Ouvert")
                            Accessible.onPressAction: network.activate()
                            Keys.onReturnPressed: network.activate()
                            Keys.onSpacePressed: network.activate()

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                spacing: 10

                                NIcon {
                                    name: network.modelData.strength > 75
                                        ? "network-wireless-signal-excellent-symbolic"
                                        : network.modelData.strength > 50
                                            ? "network-wireless-signal-good-symbolic"
                                            : network.modelData.strength > 25
                                                ? "network-wireless-signal-ok-symbolic"
                                                : "network-wireless-signal-weak-symbolic"
                                    tint: network.modelData.active
                                        ? Theme.accentTextColor : Theme.mutedTextColor
                                    size: 18
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 0

                                    Text {
                                        Layout.fillWidth: true

                                        text: network.ssid
                                        textFormat: Text.PlainText
                                        color: Theme.textColor
                                        font.pixelSize: 13
                                        font.weight: network.modelData.active
                                            ? Font.Bold : Font.Medium
                                        elide: Text.ElideRight
                                    }

                                    Text {
                                        visible: network.connecting || network.modelData.active
                                            || network.modelData.known
                                        text: network.connecting ? qsTr("Connexion…")
                                            : network.modelData.active ? qsTr("Connecté")
                                            : qsTr("Enregistré")
                                        color: network.modelData.active || network.connecting
                                            ? Theme.accentTextColor : Theme.mutedTextColor
                                        font.pixelSize: 11
                                    }
                                }

                                NIcon {
                                    visible: network.modelData.secured
                                    name: "object-locked-symbolic"
                                    tint: Theme.subtleTextColor
                                    size: 14
                                }
                            }

                            MouseArea {
                                id: rowMouse

                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                enabled: !network.connecting

                                onClicked: network.activate()
                            }
                        }

                        // Mot de passe d'un nouveau réseau protégé
                        RowLayout {
                            Layout.fillWidth: true
                            Layout.margins: 6

                            visible: network.askingPassword
                            spacing: 6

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
                                list.passwordFor = ""
                            }

                            NTextField {
                                id: passwordField

                                Layout.fillWidth: true
                                implicitHeight: 36

                                inCard: true
                                placeholderText: qsTr("Mot de passe")
                                echoMode: TextInput.Password

                                onAccepted: parent.join()
                                Keys.onEscapePressed: list.passwordFor = ""
                            }

                            ShellButton {
                                text: qsTr("Rejoindre")
                                selected: true
                                implicitHeight: 36
                                enabled: passwordField.text !== ""
                                onClicked: parent.join()
                            }
                        }
                    }
                }
            }
        }
    }
}
