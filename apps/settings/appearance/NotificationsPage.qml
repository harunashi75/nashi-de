import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiSettings

ColumnLayout {
    spacing: 10

    PageHeader {
        title: qsTr("Notifications")
        subtitle: qsTr("Ne pas déranger")
    }

    SettingsGroup {
        SettingRow {
            title: qsTr("Ne pas déranger")
            description: qsTr("Suspendre temporairement les notifications à l’écran.")

            NSwitch {
                Accessible.name: qsTr("Ne pas déranger")
                checked: ThemeManager.doNotDisturb
                onToggled: value => ThemeManager.doNotDisturb = value
            }
        }
    }
}
