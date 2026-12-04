import QtQuick
import QtQuick.Layouts
import NashiKit

ColumnLayout {
    spacing: 10

    PageHeader {
        title: "Bureau et dock"
        subtitle: "Horloge, barre du haut, visibilité et position du dock"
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
            title: "Moniteur système dans la barre du haut"
            description: "Afficher l’usage du processeur et de la mémoire."
            divider: true

            NSwitch {
                Accessible.name: "Moniteur système dans la barre du haut"
                checked: ThemeManager.monitorTray
                onToggled: value => ThemeManager.monitorTray = value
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

        SettingRow {
            title: "Visibilité du dock"
            description: "Masquage automatique : approchez le pointeur du bord."
            divider: true

            SettingCombo {
                width: 220
                Accessible.name: "Visibilité du dock"
                model: [
                    { id: "always", label: "Toujours visible" },
                    { id: "autohide", label: "Masquage automatique" },
                    { id: "dodge", label: "Éviter les fenêtres" },
                    { id: "hidden", label: "Masqué" }
                ]
                selectedId: ThemeManager.dockMode
                onChosen: id => ThemeManager.dockMode = id
            }
        }

        SettingRow {
            title: "Position à l’écran"
            divider: true

            SettingCombo {
                width: 220
                Accessible.name: "Position du dock"
                model: [
                    { id: "bottom", label: "En bas" },
                    { id: "left", label: "À gauche" },
                    { id: "right", label: "À droite" }
                ]
                selectedId: ThemeManager.dockPosition
                onChosen: id => ThemeManager.dockPosition = id
            }
        }

        SettingRow {
            title: "Mode panneau"
            description: "Étendre le dock sur tout le bord de l’écran."
            divider: true

            NSwitch {
                Accessible.name: "Mode panneau"
                checked: ThemeManager.dockExtend
                onToggled: value => ThemeManager.dockExtend = value
            }
        }

        SettingRow {
            title: "Applications ouvertes"
            description: "Afficher aussi les applications non épinglées."
            divider: true

            NSwitch {
                Accessible.name: "Applications ouvertes"
                checked: ThemeManager.dockShowRunning
                onToggled: value => ThemeManager.dockShowRunning = value
            }
        }
    }
}
