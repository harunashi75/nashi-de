import QtQuick
import QtQuick.Layouts

import NashiKit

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
            title: qsTr("Interface calme")
            description: qsTr("Masque les widgets du bureau (l'horloge) pour un écran épuré.")
            iconName: "preferences-desktop-accessibility-symbolic"

            OrbitSwitch {
                checked: ThemeManager.calmInterface
                onToggled: (value) => ThemeManager.calmInterface = value
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Réduire la transparence")
            description: qsTr("Dock, panneaux et fenêtres deviennent opaques : le texte se lit mieux sur un fond chargé.")
            iconName: "preferences-desktop-accessibility-symbolic"

            OrbitSwitch {
                checked: ThemeManager.reduceTransparency
                onToggled: (value) => ThemeManager.reduceTransparency = value
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Réduire les animations")
            description: qsTr("Supprime les fondus, glissements et rebonds du bureau et des apps.")
            iconName: "preferences-desktop-accessibility-symbolic"

            OrbitSwitch {
                checked: ThemeManager.reduceMotion
                onToggled: (value) => ThemeManager.reduceMotion = value
            }
        }
    }
}
