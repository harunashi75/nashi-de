import QtQuick
import QtQuick.Layouts
import NashiKit

ColumnLayout {
    spacing: 10

    PageHeader {
        title: "Notifications"
        subtitle: "Ne pas déranger, alertes"
    }

    SettingsGroup {
        SettingRow {
            title: "Ne pas déranger"
            description: "Suspendre temporairement les notifications à l’écran."

            NSwitch {
                Accessible.name: "Ne pas déranger"
                checked: ThemeManager.doNotDisturb
                onToggled: value => ThemeManager.doNotDisturb = value
            }
        }

        SettingRow {
            title: "Bannières de notification"
            description: "Afficher les nouvelles notifications à l’écran."
            divider: true

            NSwitch {
                Accessible.name: "Bannières de notification"
                checked: ThemeManager.notificationBanners
                onToggled: value => ThemeManager.notificationBanners = value
            }
        }
    }
}
