import QtQuick
import QtQuick.Layouts

import NashiKit
import NashiSettings

ColumnLayout {
    spacing: 10

    PageHeader {
        title: "Démarrage"
        subtitle: "Applications et écran de connexion"
    }

    ErrorBanner {
        id: errorBanner
    }

    SettingsGroup {
        SettingRow {
            title: "Applications au démarrage"
            description: "Choisir les applications et les scripts à ouvrir à la prochaine connexion."
            iconName: "system-run-symbolic"

            NButton {
                text: "Gérer"
                onClicked: {
                    if (!StartupSettings.openAutostart())
                        errorBanner.show("Impossible d’ouvrir le module de démarrage automatique de KDE.")
                }
            }
        }

        SettingRow {
            divider: true
            title: "Écran de connexion"
            description: "Dans Plasma Login Manager, choisir le type Image puis ajouter le fond Nashi."
            iconName: "preferences-system-login-symbolic"

            RowLayout {
                NButton {
                    id: copyPath
                    text: "Copier le chemin"
                    onClicked: {
                        if (StartupSettings.copyLoginBackgroundPath()) {
                            text = "Chemin copié"
                            resetCopyText.restart()
                        } else {
                            errorBanner.show("Le fond Nashi n’est pas installé.")
                        }
                    }

                    Timer {
                        id: resetCopyText
                        interval: 2200
                        onTriggered: copyPath.text = "Copier le chemin"
                    }
                }

                NButton {
                    text: "Configurer"
                    onClicked: {
                        if (!StartupSettings.openLogin())
                            errorBanner.show("Impossible d’ouvrir les réglages de Plasma Login Manager.")
                    }
                }
            }
        }
    }
}
