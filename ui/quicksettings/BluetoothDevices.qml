import QtQuick
import QtQuick.Layouts

import NashiUI
import NashiKit

// Liste des appareils Bluetooth connus (sous la grille de tuiles).
Rectangle {
    id: root

    readonly property bool dark: textColor.hslLightness > 0.6
    readonly property color cardBase:
        dark ? Qt.rgba(1, 1, 1, 0.07) : Qt.rgba(1, 1, 1, 0.74)
    readonly property color cardHover:
        dark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(1, 1, 1, 0.96)

    property color textColor: "#f5f7fa"
    property color mutedColor: "#aab2bf"
    property color controlColor: Qt.rgba(0.11, 0.12, 0.14, 0.82)
    property color accentColor: "#007aff"
    property color hairlineColor: Qt.rgba(1, 1, 1, 0.08)

    Layout.fillWidth: true
    Layout.preferredHeight:
        BluetoothControl
            ? BluetoothControl.bluetoothDevices.length * 58
            : 0

    visible:
        BluetoothControl
        && BluetoothControl.bluetoothAvailable
        && BluetoothControl.bluetoothEnabled
        && BluetoothControl.bluetoothDevices.length > 0

    radius: 22
    color: root.cardBase

    border.color: root.hairlineColor
    border.width: 1

    Column {
        id: bluetoothDeviceList

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top

        Repeater {
            model:
                BluetoothControl
                    ? BluetoothControl.bluetoothDevices
                    : []

            delegate: Item {
                width: bluetoothDeviceList.width
                height: 58

                // ====================================================
                // Séparateur
                // ====================================================

                Rectangle {
                    visible: index > 0

                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top

                    anchors.leftMargin: 16
                    anchors.rightMargin: 16

                    height: 1

                    color: root.hairlineColor
                }

                // ====================================================
                // Icône
                // ====================================================

                NIcon {
                    id: deviceIcon

                    anchors.left: parent.left
                    anchors.leftMargin: 14

                    anchors.verticalCenter: parent.verticalCenter

                    name: {
                        if (modelData.icon === "audio-headset"
                            || modelData.icon === "audio-headphones")
                            return "audio-headphones-symbolic"

                        if (modelData.icon === "input-mouse"
                            || modelData.icon === "mouse")
                            return "input-mouse-symbolic"

                        if (modelData.icon === "input-keyboard"
                            || modelData.icon === "keyboard")
                            return "input-keyboard-symbolic"

                        return "bluetooth-symbolic"
                    }

                    tint: root.mutedColor
                    size: 22
                }

                // ====================================================
                // Informations appareil
                // ====================================================

                Column {
                    anchors.left: deviceIcon.right
                    anchors.leftMargin: 10

                    anchors.right: deviceAction.left
                    anchors.rightMargin: 10

                    anchors.verticalCenter: parent.verticalCenter

                    spacing: 4

                    Text {
                        width: parent.width

                        text: modelData.name

                        color: root.textColor

                        font.pixelSize: 13
                        font.weight: Font.DemiBold

                        elide: Text.ElideRight
                    }

                    Text {
                        width: parent.width

                        text: {
                            var parts = []

                            if (modelData.connected)
                                parts.push("Connecté")
                            else if (modelData.paired)
                                parts.push("Associé")
                            else
                                parts.push("Disponible")

                            if (modelData.battery >= 0) {
                                parts.push(
                                    modelData.battery + " %"
                                )
                            }

                            return parts.join(" · ")
                        }

                        color:
                            modelData.connected
                                ? root.accentColor
                                : root.mutedColor

                        font.pixelSize: 11

                        elide: Text.ElideRight
                    }
                }

                // ====================================================
                // Connect / Disconnect
                // ====================================================

                Rectangle {
                    id: deviceAction

                    width: 100
                    height: 30

                    anchors.right: parent.right
                    anchors.rightMargin: 13

                    anchors.verticalCenter: parent.verticalCenter

                    radius: height / 2

                    color:
                        deviceMouse.containsMouse
                            ? root.cardHover
                            : root.controlColor

                    border.color:
                        modelData.connected
                            ? root.accentColor
                            : root.hairlineColor

                    border.width: 1

                    Text {
                        anchors.centerIn: parent

                        text:
                            modelData.connected
                                ? "Déconnecter"
                                : "Connecter"

                        color:
                            modelData.connected
                                ? root.accentColor
                                : root.textColor

                        font.pixelSize: 11
                        font.weight: Font.Medium
                    }

                    MouseArea {
                        id: deviceMouse

                        anchors.fill: parent

                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor

                        onClicked: {
                            if (!BluetoothControl)
                                return

                            if (modelData.connected) {
                                BluetoothControl
                                    .disconnectBluetoothDevice(
                                        modelData.address
                                    )
                            } else {
                                BluetoothControl
                                    .connectBluetoothDevice(
                                        modelData.address
                                    )
                            }
                        }
                    }
                }
            }
        }
    }
}
