import QtQuick
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Confort & accessibilité (maquette : .access-card). Appliqué tout de
// suite au bureau et aux apps Nashi.
ColumnLayout {
    spacing: 10

    PageHeader {
        title: qsTr("Accessibilité")
        subtitle: qsTr("Un bureau plus calme, plus lisible ou plus sobre en mouvements.")
    }

    SettingsGroup {
        SettingRow {
            title: qsTr("Taille du texte")
            description: qsTr("Dans le bureau et toutes les applications Nashi.")
            iconName: "preferences-desktop-accessibility-symbolic"

            SettingCombo {
                Accessible.name: qsTr("Taille du texte")
                model: [
                    { id: "100", label: qsTr("Normale") },
                    { id: "115", label: qsTr("Grande") },
                    { id: "130", label: qsTr("Très grande") }
                ]
                selectedId: String(ThemeManager.textSize)
                onChosen: id => ThemeManager.textSize = Number(id)
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Réduire la transparence")
            description: qsTr("Les fenêtres deviennent opaques : le texte se lit mieux sur un fond chargé.")
            iconName: "preferences-desktop-accessibility-symbolic"

            NSwitch {
                checked: ThemeManager.reduceTransparency
                onToggled: (value) => ThemeManager.reduceTransparency = value
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Réduire les animations")
            description: qsTr("Supprime les fondus, glissements et rebonds du bureau et des apps.")
            iconName: "preferences-desktop-accessibility-symbolic"

            NSwitch {
                checked: ThemeManager.reduceMotion
                onToggled: (value) => ThemeManager.reduceMotion = value
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Contraste renforcé")
            description: qsTr("Des traits et des textes secondaires plus marqués.")
            iconName: "preferences-desktop-accessibility-symbolic"

            NSwitch {
                checked: ThemeManager.highContrast
                onToggled: (value) => ThemeManager.highContrast = value
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Temps d’affichage")
            description: qsTr("Combien de temps restent les contrôles et les réponses qui s’effacent seuls.")
            iconName: "preferences-desktop-accessibility-symbolic"

            SettingCombo {
                Accessible.name: qsTr("Temps d’affichage")
                model: [
                    { id: "1", label: qsTr("Normal") },
                    { id: "2", label: qsTr("Long") },
                    { id: "4", label: qsTr("Très long") }
                ]
                selectedId: String(ThemeManager.displayTime)
                onChosen: id => ThemeManager.displayTime = Number(id)
            }
        }
    }
}
