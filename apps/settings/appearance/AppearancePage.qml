import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiSettings

ColumnLayout {
    spacing: 10

    PageHeader {
        title: qsTr("Apparence")
        subtitle: qsTr("Personnalisez votre espace de travail.")
    }

    SectionLabel { text: qsTr("Mode") }

    SettingsGroup {
        padding: 6

        ModeChooser {
            Layout.fillWidth: true
        }
    }

    SettingRow {
        visible: ThemeManager.mode === "auto" && ThemeManager.city !== ""
        title: qsTr("Clair du lever au coucher du soleil")
        description: qsTr("Suit le soleil à %1.").arg(ThemeManager.city)
    }

    SettingRow {
        visible: ThemeManager.mode === "auto" && ThemeManager.city === ""
        title: qsTr("Clair à partir de")
        description: qsTr("Avec une ville choisie plus bas, le thème suit le soleil.")

        SettingCombo {
            Accessible.name: qsTr("Heure du thème clair")
            model: hours.list
            selectedId: String(ThemeManager.lightHour)
            onChosen: id => ThemeManager.lightHour = Number(id)
        }
    }

    SettingRow {
        visible: ThemeManager.mode === "auto" && ThemeManager.city === ""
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
        padding: 6

        AccentChooser {}
    }

    SectionLabel { text: qsTr("Fond du bureau") }

    SettingsGroup {
        padding: 6

        BackgroundChooser {}
    }

    SettingRow {
        visible: ThemeManager.background === "sky"
        title: qsTr("Effets du ciel")
        description: qsTr("La pluie, la neige et les nuages. Les couleurs suivent toujours l’heure et le temps.")

        SettingCombo {
            Accessible.name: qsTr("Effets du ciel")
            model: [
                { id: "discreet", label: qsTr("discrets") },
                { id: "faint", label: qsTr("très discrets") },
                { id: "none", label: qsTr("aucun") }
            ]
            selectedId: ThemeManager.skyEffects
            onChosen: id => ThemeManager.skyEffects = id
        }
    }

    SectionLabel { text: qsTr("Météo") }

    CityChooser { Layout.fillWidth: true }

    SettingRow {
        visible: ThemeManager.city !== ""
        title: qsTr("Température")

        SettingCombo {
            Accessible.name: qsTr("Unité de la température")
            model: [
                { id: "celsius", label: qsTr("Celsius (°C)") },
                { id: "fahrenheit", label: qsTr("Fahrenheit (°F)") }
            ]
            selectedId: ThemeManager.temperatureUnit
            onChosen: id => ThemeManager.temperatureUnit = id
        }
    }

    // ============================================================
    // Hors maquette : apps KDE
    // ============================================================

    SettingRow {
        title: qsTr("Couleurs Nashi dans les apps KDE")
        description: qsTr("Dolphin, Konsole, Kate… prennent le schéma NashiLight ou NashiDark à chaque changement de thème ; ce bouton le réapplique.")

        NButton {
            text: qsTr("réapplique")
            onClicked: ThemeManager.applyNashiThemeToApps()
        }
    }
}
