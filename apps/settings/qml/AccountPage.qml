import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiSettings

ColumnLayout {
    spacing: 10

    PageHeader {
        title: "Compte"
        subtitle: "Session locale, verrouillage"
    }

    ErrorBanner { id: errorBanner }

    SettingsGroup {
        SettingRow {
            title: SystemInfo.userName
            description: "Session locale"
            iconName: "user-identity-symbolic"

            NButton {
                text: "Gérer les comptes"
                onClicked: {
                    if (!StartupSettings.openUsers())
                        errorBanner.show("Impossible d’ouvrir le module des comptes de KDE.")
                }
            }
        }

        SettingRow {
            title: "Verrouiller la session"
            description: "Revenir à l’écran de verrouillage."
            divider: true

            NButton {
                text: "Verrouiller"
                enabled: PowerControl.canLock
                onClicked: PowerControl.lock()
            }
        }
    }
}
