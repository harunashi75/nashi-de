import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root

    Layout.fillWidth: true
    Layout.preferredHeight: 76

    property color textColor: "#f5f7fa"
    property color mutedColor: "#aab2bf"
    property color accentColor: "#007aff"
    property color hairlineColor: Qt.rgba(1, 1, 1, 0.08)

    radius: 13

    color:
        networkMouse.containsMouse
            ? Qt.rgba(0.5, 0.5, 0.5, 0.13)
            : Qt.rgba(0.5, 0.5, 0.5, 0.08)

    border.color: hairlineColor
    border.width: 1

    Column {
        anchors.left: parent.left
        anchors.leftMargin: 13

        anchors.verticalCenter: parent.verticalCenter

        spacing: 5

        Text {
            text: {
                if (!NetworkControl)
                    return "🌐  Network"

                if (!NetworkControl.networkAvailable)
                    return "🌐  Network"

                if (
                    NetworkControl.networkConnected
                    && NetworkControl.networkType === "Wired"
                ) {
                    return "🔌  Wired"
                }

                if (
                    NetworkControl.networkConnected
                    && NetworkControl.networkType === "Wi-Fi"
                ) {
                    if (NetworkControl.ssid !== "")
                        return "🛜  " + NetworkControl.ssid

                    return "🛜  Wi-Fi"
                }

                if (NetworkControl.wifiAvailable)
                    return "🛜  Wi-Fi"

                return "🌐  Network"
            }

            color: root.textColor

            font.pixelSize: 14
            font.bold: true
        }

        Text {
            text: {
                if (!NetworkControl)
                    return "Unavailable"

                if (!NetworkControl.networkAvailable)
                    return "NetworkManager unavailable"

                if (NetworkControl.networkConnected)
                    return "Connected"

                if (
                    NetworkControl.wifiAvailable
                    && !NetworkControl.wifiEnabled
                ) {
                    return "Wi-Fi off"
                }

                return "Disconnected"
            }

            color:
                NetworkControl
                && NetworkControl.networkConnected
                    ? root.accentColor
                    : root.mutedColor

            font.pixelSize: 10
        }
    }

    MouseArea {
        id: networkMouse

        anchors.fill: parent

        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
    }
}