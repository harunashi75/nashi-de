import QtQuick
import QtQuick.Layouts
import NashiKit

ColumnLayout {
    spacing: 10

    PageHeader {
        title: "Bureau et dock"
        subtitle: "Horloge, taille du dock"
    }

    SettingsGroup {
        SettingRow {
            title: "Horloge du bureau"
            description: "Afficher la date et l’heure sur le fond d’écran."

            NSwitch {
                Accessible.name: "Horloge du bureau"
                checked: ThemeManager.desktopClock
                onToggled: value => ThemeManager.desktopClock = value
            }
        }

        SettingRow {
            title: "Taille du dock"
            description: "Dimensions des boutons du dock."
            divider: true

            RowLayout {
                NSlider {
                    Layout.preferredWidth: 150
                    from: 36
                    to: 64
                    stepSize: 1
                    value: ThemeManager.dockSize
                    trackColor: Theme.panelColor
                    Accessible.name: "Taille du dock"
                    onMoved: ThemeManager.dockSize = Math.round(value)
                }

                Text {
                    Layout.preferredWidth: 36
                    text: ThemeManager.dockSize + " px"
                    color: Theme.textColor
                    font.pixelSize: 12
                    horizontalAlignment: Text.AlignRight
                }
            }
        }
    }
}
