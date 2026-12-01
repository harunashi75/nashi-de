import QtQuick
import QtQuick.Layouts

import NashiKit

// Apparence : couleur d'accent, mode clair / sombre, apps KDE. Les changements
// s'appliquent aussitôt au shell (ThemeManager partage son état).
ColumnLayout {
    spacing: 10

    PageHeader {
        title: "Apparence"
        subtitle: "Choisissez l'ambiance visuelle de votre environnement Nashi. "
            + "Le bureau et les apps Nashi changent en même temps."
    }

    SectionLabel {
        text: "Couleur d'accent"
    }

    // Les accents de Theme.accents, dans l'ordre de la maquette
    RowLayout {
        Layout.fillWidth: true
        spacing: 10

        Repeater {
            model: ThemeManager.palettes()

            PaletteCard {
                required property string modelData

                paletteId: modelData
                name: Theme.accentNames[modelData]
                accent: Theme.accents[modelData]
            }
        }
    }

    SectionLabel {
        text: "Mode"
    }

    NSegmented {
        Layout.preferredWidth: 380

        options: [
            { value: "auto", text: "Auto", icon: "contrast-symbolic" },
            { value: "light", text: "Clair", icon: "weather-clear-symbolic" },
            { value: "dark", text: "Sombre", icon: "weather-clear-night-symbolic" }
        ]

        current: ThemeManager.mode
        onActivated: (value) => ThemeManager.mode = value
    }

    Text {
        Layout.fillWidth: true

        text: ThemeManager.mode === "auto"
            ? "Auto suit le réglage clair / sombre du système."
            : ThemeManager.mode === "dark"
                ? "Toujours sombre, quelle que soit l'heure."
                : "Toujours clair."
        color: Theme.subtleTextColor
        font.pixelSize: 11
        wrapMode: Text.WordWrap
    }

    SectionLabel {
        text: "Applications KDE"
    }

    SettingRow {
        title: "Couleurs Nashi dans les apps KDE"
        description: "Dolphin, Konsole, Kate… prennent le schéma NashiLight "
            + "ou NashiDark. C'est fait automatiquement quand vous changez "
            + "de mode ; ce bouton le réapplique."
        iconName: "applications-graphics-symbolic"

        NButton {
            text: "Réappliquer"
            onClicked: ThemeManager.applyNashiThemeToApps()
        }
    }
}
