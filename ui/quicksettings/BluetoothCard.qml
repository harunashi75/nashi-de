import QtQuick
import QtQuick.Layouts

import NashiUI
import NashiKit

Rectangle {
    id: root

    readonly property bool dark: textColor.hslLightness > 0.6
    readonly property color cardBase:
        dark ? Qt.rgba(1, 1, 1, 0.07) : Qt.rgba(1, 1, 1, 0.74)
    readonly property color cardHover:
        dark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(1, 1, 1, 0.96)

    Layout.fillWidth: true

    property color textColor: "#f5f7fa"
    property color mutedColor: "#aab2bf"
    property color controlColor: Qt.rgba(0.11, 0.12, 0.14, 0.82)
    property color accentColor: "#007aff"
    property color hairlineColor: Qt.rgba(1, 1, 1, 0.08)

    Layout.preferredHeight: 84

    visible:
        BluetoothControl
            ? BluetoothControl.bluetoothAvailable
            : false

    readonly property bool active:
        BluetoothControl ? BluetoothControl.bluetoothEnabled : false

    radius: 22

    color:
        bluetoothHeaderMouse.containsMouse
            ? root.cardHover
            : root.cardBase

    border.color: root.active
        ? Qt.rgba(1, 1, 1, 0.35)
        : root.hairlineColor
    border.width: 1

    // État actif : tuile en dégradé d'accent, texte blanc (maquette).
    Gradient {
        id: activeGradient

        orientation: Gradient.Horizontal

        GradientStop {
            position: 0
            color: root.accentColor
        }

        GradientStop {
            position: 1
            color: Qt.lighter(root.accentColor, 1.3)
        }
    }

    gradient: root.active ? activeGradient : null

    // ============================================================
    // En-tête Bluetooth
    // ============================================================

    Item {
        id: bluetoothHeader

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top

        height: 84

        // ========================================================
        // Texte
        // ========================================================

        Column {
            anchors.left: parent.left
            anchors.leftMargin: 16

            anchors.verticalCenter: parent.verticalCenter

            spacing: 5

            Text {
                text: "Bluetooth"

                color: root.active ? "white" : root.textColor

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
                        return "Aucun appareil"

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
                        return "1 connecté"

                    if (connectedCount > 1)
                        return connectedCount + " connectés"

                    return "Activé"
                        + BluetoothControl.bluetoothDevices.length
                        + " paired"
                }

                color:
                    root.active
                        ? Qt.rgba(1, 1, 1, 0.88)
                        : root.mutedColor

                font.pixelSize: 11
            }
        }

        // ========================================================
        // Switch Bluetooth principal
        // ========================================================

        Rectangle {
            id: bluetoothSwitch

            width: 38
            height: 22

            anchors.right: parent.right
            anchors.rightMargin: 14

            anchors.top: parent.top
            anchors.topMargin: 16

            radius: height / 2

            color:
                root.active
                    ? Qt.rgba(1, 1, 1, 0.38)
                    : root.controlColor

            border.color: root.hairlineColor
            border.width: 1

            Rectangle {
                width: 16
                height: 16

                radius: 8

                anchors.verticalCenter: parent.verticalCenter

                x:
                    BluetoothControl
                    && BluetoothControl.bluetoothEnabled
                        ? parent.width - width - 3
                        : 3

                color: "white"

                Behavior on x {
                    NumberAnimation {
                        duration: 140 * Theme.motionScale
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
}
