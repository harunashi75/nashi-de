import QtQuick
import QtQuick.Layouts
import NashiUI
import NashiKit

Rectangle {
    id: root

    readonly property bool dark: textColor.hslLightness > 0.6
    readonly property color cardBase:
        Theme.surfaceColor
    readonly property color cardHover:
        Theme.surfaceHoverColor

    Layout.fillWidth: true
    Layout.preferredHeight: 84

    property color textColor: "#f5f7fa"
    property color mutedColor: "#aab2bf"
    property color accentColor: "#007aff"
    property color hairlineColor: Theme.hairlineColor

    readonly property bool active:
        NetworkControl ? NetworkControl.networkConnected : false

    radius: Theme.radiusMedium

    color:
        root.active
            ? root.accentColor
            : networkMouse.containsMouse
            ? root.cardHover
            : root.cardBase

    border.width: 0

    Column {
        anchors.left: parent.left
        anchors.leftMargin: 16

        anchors.verticalCenter: parent.verticalCenter

        spacing: 5

        Text {
            text: {
                if (!NetworkControl)
                    return "Réseau"

                if (!NetworkControl.networkAvailable)
                    return "Réseau"

                if (
                    NetworkControl.networkConnected
                    && NetworkControl.networkType === "Wired"
                ) {
                    return "Filaire"
                }

                if (
                    NetworkControl.networkConnected
                    && NetworkControl.networkType === "Wi-Fi"
                ) {
                    if (NetworkControl.ssid !== "")
                        return NetworkControl.ssid

                    return "Wi-Fi"
                }

                if (NetworkControl.wifiAvailable)
                    return "Wi-Fi"

                return "Réseau"
            }

            color: root.active ? Theme.inkColor : root.textColor

            font.pixelSize: 14
            font.weight: Font.DemiBold
        }

        Text {
            text: {
                if (!NetworkControl)
                    return "Indisponible"

                if (!NetworkControl.networkAvailable)
                    return "NetworkManager indisponible"

                if (NetworkControl.networkConnected)
                    return "Connecté"

                if (
                    NetworkControl.wifiAvailable
                    && !NetworkControl.wifiEnabled
                ) {
                    return "Wi-Fi désactivé"
                }

                return "Déconnecté"
            }

            color: root.active
                ? Qt.rgba(33 / 255, 24 / 255, 61 / 255, 0.72)
                : root.mutedColor

            font.pixelSize: 11
        }
    }

    MouseArea {
        id: networkMouse

        anchors.fill: parent

        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
    }
}