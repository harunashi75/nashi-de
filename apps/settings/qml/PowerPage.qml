import QtQuick
import QtQuick.Layouts

import NashiKit
import NashiSettings

ColumnLayout {
    spacing: 10

    PageHeader {
        title: "Énergie"
    }

    ErrorBanner {
        id: errorBanner
    }

    SettingsGroup {
        SettingRow {
            visible: PowerControl.batteryAvailable

            title: "Batterie"
            description: PowerControl.batteryPercent >= 0
                ? PowerControl.batteryPercent + " %"
                    + (PowerControl.batteryCharging && PowerControl.batteryPercent < 100 ? " · en charge" : "")
                : "Niveau indisponible"
            iconName: "battery-symbolic"
        }

        SettingRow {
            divider: true
            title: "Mise en veille de l’écran"
            description: PowerControl.powerManagementAvailable
                ? "Régler l’extinction de l’écran, la veille du système et l’action à la fermeture du capot."
                : "Le service de gestion d’énergie PowerDevil est indisponible."
            iconName: "video-display-symbolic"

            NButton {
                text: "Configurer"
                enabled: PowerControl.powerManagementAvailable
                onClicked: {
                    if (!PowerControl.openPowerSettings())
                        errorBanner.show("Impossible d’ouvrir les réglages d’énergie de KDE.")
                }
            }
        }

        SettingRow {
            divider: true
            title: "Verrouillage automatique"
            description: PowerControl.canLock
                ? "Régler le verrouillage après inactivité et avant la veille du système."
                : "Le service de verrouillage de l’écran est indisponible."
            iconName: "preferences-desktop-screensaver-symbolic"

            NButton {
                text: "Configurer"
                enabled: PowerControl.canLock
                onClicked: {
                    if (!PowerControl.openLockSettings())
                        errorBanner.show("Impossible d’ouvrir les réglages de verrouillage de KDE.")
                }
            }
        }

        SettingRow {
            divider: true
            title: "Verrouiller la session"
            iconName: "system-lock-screen-symbolic"

            NButton {
                text: "Verrouiller"
                enabled: PowerControl.canLock
                onClicked: PowerControl.lock()
            }
        }
    }
}
