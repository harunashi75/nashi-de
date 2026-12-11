import QtQuick
import QtQuick.Layouts
import NashiKit

ColumnLayout {
    spacing: 10

    PageHeader {
        title: qsTr("Bureau et dock")
        subtitle: qsTr("Accueil, panneau du haut, barre « Demande » ou dock")
    }

    SettingsGroup {
        SettingRow {
            title: qsTr("En haut de l’écran")
            description: qsTr("Meta+Maj+T pour passer de l’un à l’autre.")

            SettingCombo {
                width: 220
                Accessible.name: qsTr("En haut de l’écran")
                model: [
                    { id: "vision", label: qsTr("Panneau Vision") },
                    { id: "classic", label: qsTr("Barre classique") }
                ]
                selectedId: ThemeManager.topStyle
                onChosen: id => ThemeManager.topStyle = id
            }
        }

        SettingRow {
            divider: true
            title: qsTr("En bas de l’écran")
            description: qsTr("Meta+Maj+D pour passer de l’un à l’autre.")

            SettingCombo {
                width: 220
                Accessible.name: qsTr("En bas de l’écran")
                model: [
                    { id: "bar", label: qsTr("Barre « Demande »") },
                    { id: "dock", label: qsTr("Dock") }
                ]
                selectedId: ThemeManager.bottomStyle
                onChosen: id => ThemeManager.bottomStyle = id
            }
        }

        SettingRow {
            visible: ThemeManager.bottomStyle === "bar" || ThemeManager.topStyle === "vision"
            divider: true
            title: qsTr("Plein écran pour les fenêtres")
            description: qsTr("Une fenêtre maximisée cache les barres ; pointez au milieu du bord.")

            NSwitch {
                Accessible.name: qsTr("Plein écran pour les fenêtres")
                checked: ThemeManager.autoHideBars
                onToggled: value => ThemeManager.autoHideBars = value
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Espaces automatiques")
            description: qsTr("Terminal et éditeurs dans « Travail », navigateur dans « Web »… Un espace créé ainsi disparaît une fois vide et quitté.")

            NSwitch {
                Accessible.name: qsTr("Espaces automatiques")
                checked: ThemeManager.autoSpaces
                onToggled: value => ThemeManager.autoSpaces = value
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Accueil du bureau")
            description: qsTr("L’heure, le salut et « En ce moment » sur le fond d’écran.")

            NSwitch {
                Accessible.name: qsTr("Accueil du bureau")
                checked: ThemeManager.desktopClock
                onToggled: value => ThemeManager.desktopClock = value
            }
        }

        SettingRow {
            title: qsTr("Moniteur système dans la barre du haut")
            description: qsTr("Afficher l’usage du processeur et de la mémoire.")
            divider: true

            NSwitch {
                Accessible.name: qsTr("Moniteur système dans la barre du haut")
                checked: ThemeManager.monitorTray
                onToggled: value => ThemeManager.monitorTray = value
            }
        }

        SettingRow {
            visible: ThemeManager.bottomStyle === "dock"
            title: qsTr("Taille du dock")
            description: qsTr("Dimensions des boutons du dock.")
            divider: true

            RowLayout {
                NSlider {
                    Layout.preferredWidth: 150
                    from: 36
                    to: 64
                    stepSize: 1
                    value: ThemeManager.dockSize
                    trackColor: Theme.panelColor
                    Accessible.name: qsTr("Taille du dock")
                    onMoved: ThemeManager.dockSize = Math.round(value)
                }

                Text {
                    Layout.preferredWidth: 36
                    text: qsTr("%1 px").arg(ThemeManager.dockSize)
                    color: Theme.textColor
                    font.pixelSize: 12
                    horizontalAlignment: Text.AlignRight
                }
            }
        }

        SettingRow {
            visible: ThemeManager.bottomStyle === "dock"
            title: qsTr("Visibilité du dock")
            description: qsTr("Masquage automatique : approchez le pointeur du bord.")
            divider: true

            SettingCombo {
                width: 220
                Accessible.name: qsTr("Visibilité du dock")
                model: [
                    { id: "always", label: qsTr("Toujours visible") },
                    { id: "autohide", label: qsTr("Masquage automatique") },
                    { id: "dodge", label: qsTr("Éviter les fenêtres") },
                    { id: "hidden", label: qsTr("Masqué") }
                ]
                selectedId: ThemeManager.dockMode
                onChosen: id => ThemeManager.dockMode = id
            }
        }

        SettingRow {
            visible: ThemeManager.bottomStyle === "dock"
            title: qsTr("Position à l’écran")
            divider: true

            SettingCombo {
                width: 220
                Accessible.name: qsTr("Position du dock")
                model: [
                    { id: "bottom", label: qsTr("En bas") },
                    { id: "left", label: qsTr("À gauche") },
                    { id: "right", label: qsTr("À droite") }
                ]
                selectedId: ThemeManager.dockPosition
                onChosen: id => ThemeManager.dockPosition = id
            }
        }

        SettingRow {
            visible: ThemeManager.bottomStyle === "dock"
            title: qsTr("Mode panneau")
            description: qsTr("Étendre le dock sur tout le bord de l’écran.")
            divider: true

            NSwitch {
                Accessible.name: qsTr("Mode panneau")
                checked: ThemeManager.dockExtend
                onToggled: value => ThemeManager.dockExtend = value
            }
        }

        SettingRow {
            visible: ThemeManager.bottomStyle === "dock"
            title: qsTr("Applications ouvertes")
            description: qsTr("Afficher aussi les applications non épinglées.")
            divider: true

            NSwitch {
                Accessible.name: qsTr("Applications ouvertes")
                checked: ThemeManager.dockShowRunning
                onToggled: value => ThemeManager.dockShowRunning = value
            }
        }
    }
}
