import QtQuick
import QtQuick.Layouts
import NashiKit

ColumnLayout {
    spacing: 10

    PageHeader {
        title: qsTr("Notifications")
        subtitle: qsTr("Ne pas déranger, alertes")
    }

    SettingsGroup {
        SettingRow {
            title: qsTr("Ne pas déranger")
            description: qsTr("Suspendre temporairement les notifications à l’écran.")

            OrbitSwitch {
                Accessible.name: qsTr("Ne pas déranger")
                checked: ThemeManager.doNotDisturb
                onToggled: value => ThemeManager.doNotDisturb = value
            }
        }

        SettingRow {
            title: qsTr("Bannières de notification")
            description: qsTr("Afficher les nouvelles notifications à l’écran.")
            divider: true

            OrbitSwitch {
                Accessible.name: qsTr("Bannières de notification")
                checked: ThemeManager.notificationBanners
                onToggled: value => ThemeManager.notificationBanners = value
            }
        }
    }
}
