pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Bluetooth : interrupteur, appareils appairés (connexion, oubli) et
// recherche de nouveaux appareils à appairer.
ColumnLayout {
    id: page

    spacing: 10

    readonly property var pairedDevices:
        BluetoothControl.bluetoothDevices.filter(d => d.paired)

    readonly property var nearbyDevices:
        BluetoothControl.bluetoothDevices.filter(d => !d.paired)

    // Adresse de l'appareil en cours d'appairage
    property string pairing: ""

    // La recherche consomme de l'énergie : on l'arrête en quittant
    Component.onDestruction: BluetoothControl.stopDiscovery()

    Connections {
        target: BluetoothControl

        function onErrorOccurred(message) {
            page.pairing = ""
            errorBanner.show(message)
        }

        function onBluetoothDevicesChanged() {
            if (page.pairing !== ""
                && page.pairedDevices.some(d => d.address === page.pairing)) {
                page.pairing = ""
            }
        }
    }

    // Icône symbolique d'après l'icône BlueZ de l'appareil
    function deviceIcon(icon) {
        if (icon.startsWith("audio"))
            return "audio-headphones-symbolic"
        if (icon === "input-mouse")
            return "input-mouse-symbolic"
        if (icon.startsWith("input"))
            return "input-keyboard-symbolic"
        if (icon === "phone")
            return "phone-symbolic"
        return "preferences-system-bluetooth-symbolic"
    }

    PageHeader {
        title: "Bluetooth"
        subtitle: !BluetoothControl.bluetoothAvailable
            ? "Aucun adaptateur Bluetooth trouvé (ou le service bluetooth est arrêté)."
            : "Écouteurs, souris, claviers et téléphones."
    }

    ErrorBanner {
        id: errorBanner
    }

    SettingRow {
        visible: BluetoothControl.bluetoothAvailable

        title: "Bluetooth"
        description: BluetoothControl.bluetoothEnabled
            ? "Activé · visible sous le nom « " + BluetoothControl.bluetoothControllerName + " »"
            : "Désactivé"
        iconName: "preferences-system-bluetooth-symbolic"

        NSwitch {
            checked: BluetoothControl.bluetoothEnabled
            onToggled: (value) => BluetoothControl.setBluetoothEnabled(value)
        }
    }

    // Ligne d'appareil (appairé ou à proximité)
    component DeviceRow: Rectangle {
        id: row

        required property var modelData

        Layout.fillWidth: true
        implicitHeight: 54

        radius: 13
        color: deviceMouse.containsMouse ? Theme.panelCardHoverColor : "transparent"

        default property alias actions: actionRow.data

        MouseArea {
            id: deviceMouse

            anchors.fill: parent
            hoverEnabled: true
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 10

            spacing: 12

            NIcon {
                name: page.deviceIcon(row.modelData.icon || "")
                tint: row.modelData.connected ? Theme.accentColor : Theme.mutedTextColor
                size: 18
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1

                Text {
                    Layout.fillWidth: true

                    text: row.modelData.name
                    color: Theme.textColor
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }

                Text {
                    text: page.pairing === row.modelData.address
                        ? "Appairage…"
                        : row.modelData.connected
                            ? "Connecté" + (row.modelData.battery >= 0
                                ? " · batterie " + row.modelData.battery + " %"
                                : "")
                            : row.modelData.paired ? "Non connecté" : row.modelData.address
                    color: row.modelData.connected || page.pairing === row.modelData.address
                        ? Theme.accentColor
                        : Theme.mutedTextColor
                    font.pixelSize: 11
                }
            }

            Row {
                id: actionRow

                spacing: 6
            }
        }
    }

    // ============================================================
    // Mes appareils
    // ============================================================

    SectionLabel {
        visible: BluetoothControl.bluetoothEnabled
        text: "Mes appareils"
    }

    NCard {
        Layout.fillWidth: true

        visible: BluetoothControl.bluetoothEnabled
        padding: 8
        spacing: 2

        Text {
            Layout.margins: 12

            visible: page.pairedDevices.length === 0
            text: "Aucun appareil appairé pour l'instant."
            color: Theme.mutedTextColor
            font.pixelSize: 13
        }

        Repeater {
            model: page.pairedDevices

            delegate: DeviceRow {
                id: paired

                NButton {
                    visible: !paired.modelData.connected
                    text: "Oublier"
                    onClicked: BluetoothControl.removeDevice(paired.modelData.address)
                }

                NButton {
                    primary: !paired.modelData.connected
                    text: paired.modelData.connected ? "Déconnecter" : "Connecter"

                    onClicked: paired.modelData.connected
                        ? BluetoothControl.disconnectBluetoothDevice(paired.modelData.address)
                        : BluetoothControl.connectBluetoothDevice(paired.modelData.address)
                }
            }
        }
    }

    // ============================================================
    // Appareils à proximité
    // ============================================================

    RowLayout {
        Layout.fillWidth: true
        Layout.topMargin: 14

        visible: BluetoothControl.bluetoothEnabled

        SectionLabel {
            Layout.topMargin: 0
            Layout.fillWidth: true

            text: "Appareils à proximité"
        }

        NButton {
            text: BluetoothControl.discovering ? "Arrêter la recherche" : "Rechercher"
            iconName: BluetoothControl.discovering
                ? "media-playback-pause-symbolic"
                : "view-refresh-symbolic"

            onClicked: BluetoothControl.discovering
                ? BluetoothControl.stopDiscovery()
                : BluetoothControl.startDiscovery()
        }
    }

    NCard {
        Layout.fillWidth: true

        visible: BluetoothControl.bluetoothEnabled
        padding: 8
        spacing: 2

        Text {
            Layout.fillWidth: true
            Layout.margins: 12

            visible: page.nearbyDevices.length === 0
            text: BluetoothControl.discovering
                ? "Recherche… Mettez l'appareil en mode appairage."
                : "Lancez une recherche, puis mettez l'appareil en mode appairage."
            color: Theme.mutedTextColor
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }

        Repeater {
            model: page.nearbyDevices

            delegate: DeviceRow {
                id: nearby

                NButton {
                    visible: page.pairing !== nearby.modelData.address
                    primary: true
                    text: "Appairer"

                    onClicked: {
                        page.pairing = nearby.modelData.address
                        BluetoothControl.pairDevice(nearby.modelData.address)
                    }
                }
            }
        }
    }
}
