pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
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
    Component.onDestruction: {
        BluetoothControl.stopDiscovery()
        BluetoothControl.cancelPairing()
    }

    Connections {
        target: BluetoothControl

        function onErrorOccurred(message) {
            page.pairing = ""
            errorBanner.show(message)
        }

        function onPairingFinished() { page.pairing = "" }

        function onPairingPromptChanged() {
            if (BluetoothControl.pairingPrompt.type) {
                pairingCode.text = ""
                pairingDialog.open()
            } else {
                pairingDialog.close()
            }
        }
    }

    NDialog {
        id: pairingDialog

        readonly property var prompt: BluetoothControl.pairingPrompt
        readonly property bool passkey: prompt.type === "passkey"
        readonly property bool needsInput: passkey || prompt.type === "pin"
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: parent ? Math.min(parent.width - 24, 410) : 410
        modal: true
        title: qsTr("Appairage Bluetooth")
        standardButtons: prompt.type === "display" ? Dialog.Cancel : Dialog.Ok | Dialog.Cancel
        onAccepted: BluetoothControl.answerPairing(pairingCode.text)
        onRejected: BluetoothControl.cancelPairing()
        onOpened: {
            if (needsInput)
                pairingCode.forceActiveFocus()
            const ok = standardButton(Dialog.Ok)
            if (ok)
                ok.enabled = Qt.binding(() => !needsInput || pairingCode.acceptableInput)
        }

        contentItem: ColumnLayout {
            spacing: 10

            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                textFormat: Text.PlainText
                color: Theme.textColor
                text: pairingDialog.prompt.type === "display"
                    ? qsTr("Saisissez ce code sur l’autre appareil, puis validez sur celui-ci.")
                    : pairingDialog.needsInput ? qsTr("Saisissez le code indiqué par l’autre appareil.")
                    : pairingDialog.prompt.code ? qsTr("Confirmez que ce code correspond sur les deux appareils.")
                    : qsTr("Autoriser l’appairage de l’appareil sélectionné ?")
            }
            Text {
                visible: !!pairingDialog.prompt.code
                text: pairingDialog.prompt.code || ""
                textFormat: Text.PlainText
                font.pixelSize: Theme.scaled(23)
                color: Theme.accentTextColor
            }
            NTextField {
                id: pairingCode
                visible: pairingDialog.needsInput
                Layout.fillWidth: true
                placeholderText: qsTr("Code d’appairage")
                Accessible.name: placeholderText
                maximumLength: pairingDialog.passkey ? 6 : 16
                inputMethodHints: pairingDialog.passkey ? Qt.ImhDigitsOnly : Qt.ImhNone
                validator: RegularExpressionValidator {
                    regularExpression: pairingDialog.passkey ? /^[0-9]{1,6}$/ : /^[ -~]{1,16}$/
                }
                onAccepted: pairingDialog.accept()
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
        title: qsTr("Bluetooth")
        subtitle: !BluetoothControl.bluetoothAvailable
            ? qsTr("Aucun adaptateur Bluetooth trouvé (ou le service bluetooth est arrêté).")
            : qsTr("Écouteurs, souris, claviers et téléphones.")
    }

    ErrorBanner {
        id: errorBanner
    }

    SettingRow {
        visible: BluetoothControl.bluetoothAvailable

        title: qsTr("Bluetooth")
        description: BluetoothControl.bluetoothEnabled
            ? qsTr("Activé · visible sous le nom « %1 »").arg(BluetoothControl.bluetoothControllerName)
            : qsTr("Désactivé")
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

        radius: Theme.radiusSmall
        color: deviceMouse.containsMouse ? Theme.veilColor : "transparent"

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
                    font.pixelSize: Theme.scaled(13)
                    font.weight: Font.Normal
                    elide: Text.ElideRight
                }

                Text {
                    text: page.pairing === row.modelData.address
                        ? qsTr("Appairage…")
                        : row.modelData.connected
                            ? (row.modelData.battery >= 0
                                ? qsTr("Connecté · batterie %1 %").arg(row.modelData.battery)
                                : qsTr("Connecté"))
                            : row.modelData.paired ? qsTr("Non connecté") : row.modelData.address
                    color: row.modelData.connected || page.pairing === row.modelData.address
                        ? Theme.accentColor
                        : Theme.mutedTextColor
                    font.pixelSize: Theme.scaled(12)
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
        text: qsTr("Mes appareils")
    }

    SettingsGroup {
        Layout.fillWidth: true

        visible: BluetoothControl.bluetoothEnabled
        spacing: 2

        Text {
            Layout.margins: 12

            visible: page.pairedDevices.length === 0
            text: qsTr("Aucun appareil appairé pour l'instant.")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.scaled(13)
        }

        Repeater {
            model: page.pairedDevices

            delegate: DeviceRow {
                id: paired

                NButton {
                    visible: !paired.modelData.connected
                    text: qsTr("Oublier")
                    onClicked: BluetoothControl.removeDevice(paired.modelData.address)
                }

                NButton {
                    primary: !paired.modelData.connected
                    text: paired.modelData.connected ? qsTr("Déconnecter") : "Connecter"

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

            text: qsTr("Appareils à proximité")
        }

        NButton {
            text: BluetoothControl.discovering ? qsTr("Arrêter la recherche") : qsTr("Rechercher")
            iconName: BluetoothControl.discovering
                ? "media-playback-pause-symbolic"
                : "view-refresh-symbolic"

            onClicked: BluetoothControl.discovering
                ? BluetoothControl.stopDiscovery()
                : BluetoothControl.startDiscovery()
        }
    }

    SettingsGroup {
        Layout.fillWidth: true

        visible: BluetoothControl.bluetoothEnabled
        spacing: 2

        Text {
            Layout.fillWidth: true
            Layout.margins: 12

            visible: page.nearbyDevices.length === 0
            text: BluetoothControl.discovering
                ? qsTr("Recherche… Mettez l'appareil en mode appairage.")
                : qsTr("Lancez une recherche, puis mettez l'appareil en mode appairage.")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.scaled(13)
            wrapMode: Text.WordWrap
        }

        Repeater {
            model: page.nearbyDevices

            delegate: DeviceRow {
                id: nearby

                NButton {
                    readonly property bool pending: page.pairing === nearby.modelData.address
                    enabled: pending || page.pairing === ""
                    primary: !pending
                    text: pending ? qsTr("Annuler") : qsTr("Appairer")

                    onClicked: {
                        if (pending) {
                            BluetoothControl.cancelPairing()
                            return
                        }
                        page.pairing = nearby.modelData.address
                        BluetoothControl.pairDevice(nearby.modelData.address)
                    }
                }
            }
        }
    }
}
