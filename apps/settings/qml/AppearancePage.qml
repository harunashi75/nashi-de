import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit

ColumnLayout {
    spacing: 10

    PageHeader {
        title: "Apparence"
        subtitle: "Personnalisez votre espace de travail."
    }

    SectionLabel { text: "Mode" }

    SettingsGroup {
        padding: 15

        ModeChooser {
            Layout.fillWidth: true
        }
    }

    SectionLabel { text: "Couleur d’accent" }

    SettingsGroup {
        padding: 15

        AccentChooser {}
    }

    WallpaperSection {
        Layout.fillWidth: true
    }

    // ============================================================
    // Hors maquette : apps KDE
    // ============================================================

    SettingRow {
        title: "Couleurs Nashi dans les apps KDE"
        description: "Dolphin, Konsole, Kate… prennent le schéma NashiLight "
            + "ou NashiDark à chaque changement de thème ; ce bouton le "
            + "réapplique."

        NButton {
            text: "Réappliquer"
            onClicked: ThemeManager.applyNashiThemeToApps()
        }
    }
}
