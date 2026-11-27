import QtQuick
import QtQuick.Layouts

import ".."

Rectangle {
    id: root

    readonly property bool dark: textColor.hslLightness > 0.6
    readonly property color cardBase:
        dark ? Qt.rgba(1, 1, 1, 0.07) : Qt.rgba(1, 1, 1, 0.74)
    readonly property color cardHover:
        dark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(1, 1, 1, 0.96)

    Layout.fillWidth: true
    Layout.columnSpan: 2

    property color textColor: "#f5f7fa"
    property color mutedColor: "#aab2bf"
    property color controlColor: Qt.rgba(0.11, 0.12, 0.14, 0.82)
    property color accentColor: "#007aff"
    property color hairlineColor: Qt.rgba(1, 1, 1, 0.08)

    Layout.preferredHeight: {
        if (
            !BluetoothControl
            || !BluetoothControl.bluetoothEnabled
            || BluetoothControl.bluetoothDevices.length === 0
        ) {
            return 76
        }

        return 76 + (BluetoothControl.bluetoothDevices.length * 58)
    }

    visible:
        BluetoothControl
            ? BluetoothControl.bluetoothAvailable
            : false

    radius: 22

    color:
        bluetoothHeaderMouse.containsMouse
            ? root.cardHover
            : root.cardBase

    border.color: root.hairlineColor
    border.width: 1

    // ============================================================
    // En-tête Bluetooth
    // ============================================================

    Item {
        id: bluetoothHeader

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top

        height: 76

        // ========================================================
        // Texte
        // ========================================================

        Column {
            anchors.left: parent.left
            anchors.leftMargin: 13

            anchors.verticalCenter: parent.verticalCenter

            spacing: 5

            Text {
                text: "Bluetooth"

                color: root.textColor

                font.pixelSize: 14
                font.weight: Font.DemiBold
            }

            Text {
                text: {
                    if (!BluetoothControl)
                        return "Indisponible"

                    if (!BluetoothControl.bluetoothEnabled)
                        return "Désactivé"

                    if (BluetoothControl.bluetoothDevices.length === 0)
                        return "Activé · Aucun appareil associé"

                    var connectedCount = 0

                    for (
                        var i = 0;
                        i < BluetoothControl.bluetoothDevices.length;
                        ++i
                    ) {
                        if (BluetoothControl.bluetoothDevices[i].connected)
                            ++connectedCount
                    }

                    if (connectedCount === 1)
                        return "Activé · 1 connecté"

                    if (connectedCount > 1)
                        return "Activé · " + connectedCount + (connectedCount > 1 ? " connectés" : " connecté")

                    return "Activé · "
                        + BluetoothControl.bluetoothDevices.length
                        + " paired"
                }

                color:
                    BluetoothControl
                    && BluetoothControl.bluetoothEnabled
                        ? root.accentColor
                        : root.mutedColor

                font.pixelSize: 10
            }
        }

        // ========================================================
        // Switch Bluetooth principal
        // ========================================================

        Rectangle {
            id: bluetoothSwitch

            width: 42
            height: 24

            anchors.right: parent.right
            anchors.rightMargin: 13

            anchors.verticalCenter: parent.verticalCenter

            radius: height / 2

            color:
                BluetoothControl
                && BluetoothControl.bluetoothEnabled
                    ? root.accentColor
                    : root.controlColor

            border.color: root.hairlineColor
            border.width: 1

            Rectangle {
                width: 18
                height: 18

                radius: 13

                anchors.verticalCenter: parent.verticalCenter

                x:
                    BluetoothControl
                    && BluetoothControl.bluetoothEnabled
                        ? parent.width - width - 3
                        : 3

                color: "white"

                Behavior on x {
                    NumberAnimation {
                        duration: 140
                    }
                }
            }
        }

        // ========================================================
        // Interaction Bluetooth principal
        // ========================================================

        MouseArea {
            id: bluetoothHeaderMouse

            anchors.fill: parent

            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor

            onClicked: {
                if (
                    BluetoothControl
                    && BluetoothControl.bluetoothAvailable
                ) {
                    BluetoothControl.toggleBluetooth()
                }
            }
        }
    }

    // ============================================================
    // Appareils Bluetooth connus
    // ============================================================

    Column {
        id: bluetoothDeviceList

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: bluetoothHeader.bottom

        visible:
            BluetoothControl
            && BluetoothControl.bluetoothEnabled
            && BluetoothControl.bluetoothDevices.length > 0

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
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top

                    anchors.leftMargin: 13
                    anchors.rightMargin: 13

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

                        font.pixelSize: 12
                        font.bold: true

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

                        font.pixelSize: 9

                        elide: Text.ElideRight
                    }
                }

                // ====================================================
                // Connect / Disconnect
                // ====================================================

                Rectangle {
                    id: deviceAction

                    width: 86
                    height: 28

                    anchors.right: parent.right
                    anchors.rightMargin: 13

                    anchors.verticalCenter: parent.verticalCenter

                    radius: 12

                    color:
                        deviceMouse.containsMouse
                            ? Qt.rgba(
                                0.5,
                                0.5,
                                0.5,
                                0.18
                            )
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

                        font.pixelSize: 9
                        font.bold: true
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