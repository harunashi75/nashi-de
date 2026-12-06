import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit

ColumnLayout {
    spacing: 10

    PageHeader {
        title: qsTr("Apparence")
        subtitle: qsTr("Personnalisez votre espace de travail.")
    }

    SectionLabel { text: qsTr("Mode") }

    SettingsGroup {
        padding: 15

        ModeChooser {
            Layout.fillWidth: true
        }
    }

    SettingRow {
        visible: ThemeManager.mode === "auto"
        title: qsTr("Clair à partir de")

        SettingCombo {
            Accessible.name: qsTr("Heure du thème clair")
            model: hours.list
            selectedId: String(ThemeManager.lightHour)
            onChosen: id => ThemeManager.lightHour = Number(id)
        }
    }

    SettingRow {
        visible: ThemeManager.mode === "auto"
        title: qsTr("Sombre à partir de")

        SettingCombo {
            Accessible.name: qsTr("Heure du thème sombre")
            model: hours.list
            selectedId: String(ThemeManager.darkHour)
            onChosen: id => ThemeManager.darkHour = Number(id)
        }
    }

    QtObject {
        id: hours

        readonly property var list: Array.from({ length: 24 },
            (_, hour) => ({ id: String(hour), label: String(hour).padStart(2, "0") + " h" }))
    }

    SectionLabel { text: qsTr("Couleur d’accent") }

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
        title: qsTr("Couleurs Nashi dans les apps KDE")
        description: qsTr("Dolphin, Konsole, Kate… prennent le schéma NashiLight ou NashiDark à chaque changement de thème ; ce bouton le réapplique.")

        NButton {
            text: qsTr("Réappliquer")
            onClicked: ThemeManager.applyNashiThemeToApps()
        }
    }
}
