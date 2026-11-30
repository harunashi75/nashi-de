import QtQuick
import QtQuick.Layouts

import NashiKit

// Apparence : palette, mode clair / sombre, apps KDE. Les changements
// s'appliquent aussitôt au shell (ThemeManager partage son état).
ColumnLayout {
    spacing: 10

    PageHeader {
        title: "Apparence"
        subtitle: "Choisissez l'ambiance visuelle de votre environnement Nashi. "
            + "Le bureau et les apps Nashi changent en même temps."
    }

    SectionLabel {
        text: "Palette"
    }

    // Couleurs : les mêmes que Theme.qml
    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        PaletteCard {
            paletteId: "bubblegum"
            emoji: "🌸"
            name: "Bubblegum"
            accent: "#d66fa2"
            accentSecondary: "#f6b9d1"
        }

        PaletteCard {
            paletteId: "mint"
            emoji: "🌿"
            name: "Mint"
            accent: "#4fb99c"
            accentSecondary: "#bfe9dc"
        }

        PaletteCard {
            paletteId: "sky"
            emoji: "🩵"
            name: "Sky"
            accent: "#6a9fe8"
            accentSecondary: "#bfd8f7"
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
