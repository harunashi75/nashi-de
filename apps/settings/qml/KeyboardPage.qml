import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiSettings

ColumnLayout {
    id: page

    signal shortcutsRequested()
    spacing: 10

    PageHeader { title: "Clavier et souris" }

    ErrorBanner { id: errorBanner }

    SettingsGroup {
        SettingRow {
            title: "Clavier"
            description: "Disposition et options de saisie."

            NButton {
                text: "Configurer"
                onClicked: {
                    if (!StartupSettings.openKeyboard())
                        errorBanner.show("Impossible d’ouvrir le module clavier de KDE.")
                }
            }
        }

        SettingRow {
            title: "Souris"
            description: "Vitesse et comportement du pointeur."
            divider: true

            NButton {
                text: "Configurer"
                onClicked: {
                    if (!StartupSettings.openMouse())
                        errorBanner.show("Impossible d’ouvrir le module souris de KDE.")
                }
            }
        }

        SettingRow {
            title: "Pavé tactile"
            description: "Gestes et toucher pour cliquer."
            divider: true

            NButton {
                text: "Configurer"
                onClicked: {
                    if (!StartupSettings.openTouchpad())
                        errorBanner.show("Impossible d’ouvrir le module pavé tactile de KDE.")
                }
            }
        }

        SettingRow {
            title: "Raccourcis"
            description: "Raccourcis du lanceur et commandes de fenêtres."
            divider: true

            NButton {
                text: "Ouvrir"
                onClicked: page.shortcutsRequested()
            }
        }
    }
}
