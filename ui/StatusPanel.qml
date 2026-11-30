import QtQuick
import QtQuick.Layouts
import NashiUI
import NashiKit

// Panneau d'état (s'ouvre depuis la pastille en haut à droite), comme
// le panneau « Nova Desktop » de la maquette : profil, quatre tuiles
// d'état, et les actions d'alimentation.
Rectangle {
    id: root

    // Demande de fermeture du panneau (après une action)
    signal closeRequested()

    property bool powerMenuOpen: false

    implicitWidth: 360
    implicitHeight: column.implicitHeight + 36

    radius: 30
    color: Theme.strongGlassColor

    border.color: Theme.borderColor
    border.width: 1

    // Les clics sur le panneau ne le ferment pas
    MouseArea {
        anchors.fill: parent
    }

    ColumnLayout {
        id: column

        anchors.fill: parent
        anchors.margins: 18

        spacing: 14

        // ========================================================
        // Profil
        // ========================================================

        RowLayout {
            Layout.fillWidth: true
            spacing: 14

            Rectangle {
                Layout.preferredWidth: 52
                Layout.preferredHeight: 52

                radius: 19

                gradient: Gradient {
                    orientation: Gradient.Horizontal

                    GradientStop {
                        position: 0
                        color: Theme.accentSecondaryColor
                    }

                    GradientStop {
                        position: 1
                        color: Theme.accentColor
                    }
                }

                Rectangle {
                    anchors.centerIn: parent
                    width: 16
                    height: 16
                    radius: 8
                    color: Qt.rgba(1, 1, 1, 0.92)
                }
            }

            ColumnLayout {
                spacing: 2

                Text {
                    text: "Nashi Desktop"

                    color: Theme.textColor
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                }

                Text {
                    text: "Nashi Design Language 1.0"

                    color: Theme.mutedTextColor
                    font.pixelSize: 11
                }
            }
        }

        // ========================================================
        // Tuiles d'état (toutes de la même taille)
        // ========================================================

        GridLayout {
            Layout.fillWidth: true

            columns: 2
            uniformCellWidths: true

            columnSpacing: 10
            rowSpacing: 10

            // Réseau
            StatusTile {
                title: !NetworkControl || !NetworkControl.networkConnected
                    ? "Hors ligne"
                    : NetworkControl.networkType === "Wired"
                        ? "Filaire"
                        : (NetworkControl.ssid !== ""
                            ? NetworkControl.ssid
                            : "Wi-Fi")

                subtitle: NetworkControl && NetworkControl.networkConnected
                    ? "Connecté"
                    : "Déconnecté"

                iconName: NetworkControl
                      && NetworkControl.networkType === "Wired"
                    ? "network-wired-symbolic"
                    : "network-wireless-symbolic"
            }

            // Batterie si elle existe, sinon le son
            StatusTile {
                title: PowerControl && PowerControl.batteryAvailable
                    ? (PowerControl.batteryPercent >= 0
                        ? PowerControl.batteryPercent + " %"
                        : "Batterie")
                    : (AudioControl ? AudioControl.volume + " %" : "—")

                subtitle: PowerControl && PowerControl.batteryAvailable
                    ? (PowerControl.batteryCharging
                        ? "En charge"
                        : "Sur batterie")
                    : "Volume"

                iconName: PowerControl && PowerControl.batteryAvailable
                    ? (PowerControl.batteryCharging
                        ? "battery-full-charging-symbolic"
                        : "battery-080-symbolic")
                    : "audio-volume-medium-symbolic"
            }

            // Apparence
            StatusTile {
                title: Theme.themeMode === "dark"
                    ? "Sombre"
                    : Theme.themeMode === "light" ? "Clair" : "Auto"

                subtitle: "Apparence"

                iconName: Theme.themeMode === "dark"
                    ? "weather-clear-night-symbolic"
                    : Theme.themeMode === "light"
                        ? "weather-clear-symbolic"
                        : "contrast-symbolic"
            }

            // Couleur d'accent
            StatusTile {
                title: Theme.nashiPalette === "mint"
                    ? "Menthe"
                    : Theme.nashiPalette === "sky" ? "Ciel" : "Sakura"

                subtitle: "Couleur"

                iconName: "preferences-desktop-color-symbolic"
                accent: true
            }
        }

        // ========================================================
        // Actions d'alimentation
        // ========================================================

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            StatusPowerButton {
                label: "Verrouiller"
                icon: "system-lock-screen-symbolic"
                enabled: PowerControl ? PowerControl.canLock : false

                onActivated: {
                    PowerControl.lock()
                    root.closeRequested()
                }
            }

            StatusPowerButton {
                label: "Veille"
                icon: "system-suspend-symbolic"
                enabled: PowerControl ? PowerControl.canSuspend : false

                onActivated: {
                    root.closeRequested()
                    PowerControl.suspend()
                }
            }

            StatusPowerButton {
                label: "Alimentation"
                icon: "system-shutdown-symbolic"
                highlighted: root.powerMenuOpen

                onActivated: root.powerMenuOpen = !root.powerMenuOpen
            }
        }

        // ========================================================
        // Menu d'alimentation (second geste volontaire)
        // ========================================================

        ColumnLayout {
            Layout.fillWidth: true

            visible: root.powerMenuOpen
            spacing: 8

            StatusMenuRow {
                label: "Éteindre"
                icon: "system-shutdown-symbolic"
                enabled: PowerControl ? PowerControl.canPowerOff : false

                onActivated: {
                    root.closeRequested()
                    PowerControl.powerOff()
                }
            }

            StatusMenuRow {
                label: "Redémarrer"
                icon: "system-reboot-symbolic"
                enabled: PowerControl ? PowerControl.canReboot : false

                onActivated: {
                    root.closeRequested()
                    PowerControl.reboot()
                }
            }

            StatusMenuRow {
                label: "Quitter la session"
                icon: "system-log-out-symbolic"

                onActivated: Qt.quit()
            }
        }
    }
}
