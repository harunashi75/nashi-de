import QtQuick
import QtQuick.Layouts
import NashiUI
import NashiKit

// « Paramètres rapides » (maquette Nashi DE 1.1 : #quick), ouvert par
// le bouton d'état de la barre du haut :
//   - quatre tuiles : Wi-Fi, Bluetooth, Apparence, Ne pas déranger
//   - Luminosité et Volume
//   - batterie et bouton ⚙ (Réglages Nashi)
// En plus de la maquette, l'alimentation (verrouiller, veille,
// éteindre…) est rangée tout en bas.
Rectangle {
    id: root

    // Masque les bulles de notification (géré par Main)
    property bool doNotDisturb: false

    property bool powerMenuOpen: false

    signal closeRequested()
    signal doNotDisturbToggled()

    width: 350
    implicitHeight: column.implicitHeight + 40

    radius: 28

    color: Theme.panelColor
    border.color: Theme.borderColor
    border.width: 1

    // Les clics dans le panneau ne le ferment pas
    MouseArea {
        anchors.fill: parent
    }

    ColumnLayout {
        id: column

        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            margins: 20
        }

        spacing: 0

        Text {
            Layout.bottomMargin: 12

            text: "Paramètres rapides"
            color: Theme.textColor
            font.pixelSize: 20
            font.weight: Font.Bold
        }

        // ========================================================
        // Tuiles
        // ========================================================

        GridLayout {
            Layout.fillWidth: true

            columns: 2
            columnSpacing: 10
            rowSpacing: 10

            PanelButton {
                Layout.fillWidth: true

                readonly property bool wifi:
                    NetworkControl && NetworkControl.wifiAvailable

                text: wifi ? "Wi-Fi" : "Réseau"
                iconName: wifi
                    ? "network-wireless-symbolic"
                    : "network-wired-symbolic"

                detail: {
                    if (!NetworkControl || !NetworkControl.networkConnected)
                        return wifi && !NetworkControl.wifiEnabled
                            ? "Désactivé"
                            : "Hors ligne"

                    if (NetworkControl.networkType === "Wired")
                        return "Filaire"

                    return NetworkControl.ssid !== ""
                        ? NetworkControl.ssid
                        : "Connecté"
                }

                active: wifi
                    ? NetworkControl.wifiEnabled
                    : NetworkControl && NetworkControl.networkConnected

                onClicked: {
                    if (wifi)
                        NetworkControl.toggleWifi()
                    else
                        AppLauncher.openSettings("network")
                }
            }

            PanelButton {
                Layout.fillWidth: true

                readonly property bool available:
                    BluetoothControl && BluetoothControl.bluetoothAvailable

                text: "Bluetooth"
                iconName: "preferences-system-bluetooth-symbolic"
                detail: !available
                    ? "Indisponible"
                    : BluetoothControl.bluetoothEnabled ? "Activé" : "Désactivé"

                enabled: available
                active: available && BluetoothControl.bluetoothEnabled

                onClicked: BluetoothControl.toggleBluetooth()
            }

            // Comme la maquette : allumée en mode clair
            PanelButton {
                Layout.fillWidth: true

                text: "Apparence"
                iconName: Theme.darkMode
                    ? "weather-clear-night-symbolic"
                    : "weather-clear-symbolic"
                detail: Theme.darkMode ? "Sombre" : "Clair"

                active: !Theme.darkMode

                onClicked: {
                    if (Theme.darkMode)
                        ThemeManager.setLightMode()
                    else
                        ThemeManager.setDarkMode()
                }
            }

            PanelButton {
                Layout.fillWidth: true

                text: "Ne pas déranger"
                iconName: "notifications-disabled-symbolic"
                detail: root.doNotDisturb ? "Activé" : "Désactivé"

                active: root.doNotDisturb

                onClicked: root.doNotDisturbToggled()
            }
        }

        // ========================================================
        // Luminosité et volume (maquette : .group)
        // ========================================================

        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: 10
            Layout.bottomMargin: 10

            implicitHeight: sliders.implicitHeight + 30

            radius: Theme.radiusMedium
            color: Theme.surfaceColor

            ColumnLayout {
                id: sliders

                anchors {
                    left: parent.left
                    right: parent.right
                    top: parent.top
                    margins: 15
                }

                spacing: 4

                SliderRow {
                    visible: DisplayControl && DisplayControl.brightnessAvailable

                    label: "Luminosité"
                    iconName: "display-brightness-symbolic"

                    from: 5
                    value: DisplayControl ? DisplayControl.brightness : 100

                    onMoved: (v) => DisplayControl.setBrightness(v)
                }

                SliderRow {
                    label: "Volume"
                    iconName: AudioControl && AudioControl.muted
                        ? "audio-volume-muted-symbolic"
                        : "audio-volume-high-symbolic"

                    value: AudioControl ? AudioControl.volume : 0

                    onMoved: (v) => {
                        if (AudioControl.muted && v > 0)
                            AudioControl.setMuted(false)

                        AudioControl.setVolume(v)
                    }
                }
            }
        }

        // ========================================================
        // Batterie et Réglages (maquette : .row)
        // ========================================================

        RowLayout {
            Layout.fillWidth: true

            Text {
                Layout.fillWidth: true

                text: PowerControl && PowerControl.batteryAvailable
                    ? "Batterie · " + PowerControl.batteryPercent + " %"
                        + (PowerControl.batteryCharging ? " · en charge" : "")
                    : "Sur secteur"

                color: Theme.mutedTextColor
                font.pixelSize: 13
            }

            PanelButton {
                iconName: "preferences-system-symbolic"
                implicitWidth: 44

                onClicked: {
                    root.closeRequested()
                    AppLauncher.openSettings("")
                }
            }
        }

        // ========================================================
        // Alimentation (hors maquette, rangée en bas)
        // ========================================================

        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: 14
            Layout.bottomMargin: 14

            height: 1
            color: Theme.hairlineColor
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            PanelButton {
                Layout.fillWidth: true

                iconName: "system-lock-screen-symbolic"
                text: "Verrouiller"
                enabled: PowerControl ? PowerControl.canLock : false

                onClicked: {
                    root.closeRequested()
                    PowerControl.lock()
                }
            }

            PanelButton {
                Layout.fillWidth: true

                iconName: "system-shutdown-symbolic"
                text: "Éteindre…"
                active: root.powerMenuOpen

                onClicked: root.powerMenuOpen = !root.powerMenuOpen
            }
        }

        // Second geste volontaire avant d'éteindre
        GridLayout {
            Layout.fillWidth: true
            Layout.topMargin: 8

            visible: root.powerMenuOpen

            columns: 2
            columnSpacing: 8
            rowSpacing: 8

            PanelButton {
                Layout.fillWidth: true

                text: "Veille"
                iconName: "system-suspend-symbolic"
                enabled: PowerControl ? PowerControl.canSuspend : false

                onClicked: {
                    root.closeRequested()
                    PowerControl.suspend()
                }
            }

            PanelButton {
                Layout.fillWidth: true

                text: "Redémarrer"
                iconName: "system-reboot-symbolic"
                enabled: PowerControl ? PowerControl.canReboot : false

                onClicked: {
                    root.closeRequested()
                    PowerControl.reboot()
                }
            }

            PanelButton {
                Layout.fillWidth: true

                text: "Éteindre"
                iconName: "system-shutdown-symbolic"
                enabled: PowerControl ? PowerControl.canPowerOff : false

                onClicked: {
                    root.closeRequested()
                    PowerControl.powerOff()
                }
            }

            PanelButton {
                Layout.fillWidth: true

                text: "Déconnexion"
                iconName: "system-log-out-symbolic"

                onClicked: Qt.quit()
            }
        }
    }

    // Ligne « ☀ Luminosité » + curseur
    component SliderRow: ColumnLayout {
        id: sliderRow

        property string label: ""
        property string iconName: ""
        property real from: 0
        property real value: 0

        signal moved(int value)

        Layout.fillWidth: true
        spacing: 2

        Row {
            spacing: 8

            NIcon {
                anchors.verticalCenter: parent.verticalCenter
                name: sliderRow.iconName
                tint: Theme.textColor
                size: 15
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: sliderRow.label
                color: Theme.textColor
                font.pixelSize: 14
            }
        }

        NSlider {
            Layout.fillWidth: true

            from: sliderRow.from
            to: 100
            stepSize: 1
            value: sliderRow.value

            trackColor: Theme.panelColor

            onMoved: sliderRow.moved(Math.round(value))
        }
    }
}
