pragma Singleton

import QtQuick

// Nashi Design Language : jetons de thème partagés par toute
// l'interface (couleurs, typographie, rayons, animations, mise en
// page du bureau). Dérivés du mode et de la palette de ThemeManager.
//
// Utilisation : Theme.accentColor, Theme.radiusLarge…

QtObject {
    // ============================================================
    // Mode et palette
    // ============================================================

    readonly property string themeMode:
        ThemeManager.mode

    readonly property bool darkMode:
        ThemeManager.dark

    readonly property string nashiPalette:
        ThemeManager.palette

    readonly property string wallpaper:
        ThemeManager.wallpaper

    // Confort & accessibilité (Réglages > Accessibilité)
    readonly property bool calmInterface:
        ThemeManager.calmInterface

    readonly property bool reduceTransparency:
        ThemeManager.reduceTransparency

    readonly property bool reduceMotion:
        ThemeManager.reduceMotion

    // Multiplie toutes les durées d'animation : 0 = aucune animation
    readonly property real motionScale:
        reduceMotion ? 0 : 1

    // Surface en verre : rendue opaque si « Réduire la transparence »
    function glass(c) {
        return reduceTransparency
            ? Qt.rgba(c.r, c.g, c.b, Math.max(c.a, 0.98))
            : c
    }

    function setTheme(mode) {
        ThemeManager.mode = mode
    }

    function cycleTheme() {
        ThemeManager.cycleMode()
    }

    // ============================================================
    // Nashi Design Language 1.0
    // ============================================================

    // ------------------------------------------------------------
    // NDL Accent Palette
    //
    // Palette douce et chaleureuse (prune / lilas / sakura),
    // dans l'esprit d'Airi Mini : jamais de couleur criarde,
    // un accent lisible et un second ton pastel pour les dégradés.
    // ------------------------------------------------------------

    readonly property color accentColor:
        nashiPalette === "mint"
            ? "#4fb99c"
            : nashiPalette === "sky"
                ? "#6a9fe8"
                : "#d66fa2"

    readonly property color accentSecondaryColor:
        nashiPalette === "mint"
            ? "#bfe9dc"
            : nashiPalette === "sky"
                ? "#bfd8f7"
                : "#f6b9d1"

    readonly property color accentSoftColor:
        nashiPalette === "mint"
            ? Qt.rgba(79 / 255, 185 / 255, 156 / 255, 0.18)
            : nashiPalette === "sky"
                ? Qt.rgba(106 / 255, 159 / 255, 232 / 255, 0.18)
                : Qt.rgba(214 / 255, 111 / 255, 162 / 255, 0.16)

    readonly property color accentSofterColor:
        nashiPalette === "mint"
            ? Qt.rgba(79 / 255, 185 / 255, 156 / 255, 0.08)
            : nashiPalette === "sky"
                ? Qt.rgba(106 / 255, 159 / 255, 232 / 255, 0.08)
                : Qt.rgba(214 / 255, 111 / 255, 162 / 255, 0.08)

    readonly property color glowColor:
        nashiPalette === "mint"
            ? Qt.rgba(79 / 255, 185 / 255, 156 / 255, 0.25)
            : nashiPalette === "sky"
                ? Qt.rgba(106 / 255, 159 / 255, 232 / 255, 0.25)
                : Qt.rgba(214 / 255, 111 / 255, 162 / 255, 0.25)

    // ------------------------------------------------------------
    // NDL Typography
    //
    // Encre prune plutôt que noir ou gris-bleu : plus doux à l'oeil.
    // ------------------------------------------------------------

    readonly property color textColor:
        darkMode ? "#f7eefa" : "#33253c"

    readonly property color mutedTextColor:
        darkMode ? "#bcaac6" : "#705e76"

    readonly property color subtleTextColor:
        darkMode ? "#917f9c" : "#9a8aa3"

    readonly property string serifFamily:
        "Georgia, Noto Serif, Times New Roman, serif"

    // ------------------------------------------------------------
    // NDL Glass Surfaces
    // ------------------------------------------------------------

    readonly property color glassColor:
        glass(
            darkMode
                ? Qt.rgba(38 / 255, 29 / 255, 48 / 255, 0.72)
                : Qt.rgba(255 / 255, 250 / 255, 253 / 255, 0.74)
        )

    readonly property color strongGlassColor:
        glass(
            darkMode
                ? Qt.rgba(40 / 255, 31 / 255, 51 / 255, 0.93)
                : Qt.rgba(255 / 255, 252 / 255, 254 / 255, 0.94)
        )

    readonly property color cardColor:
        darkMode
            ? Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.06)
            : Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.64)

    readonly property color borderColor:
        darkMode
            ? Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.14)
            : Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.90)

    readonly property color hairlineColor:
        darkMode
            ? Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.09)
            : Qt.rgba(121 / 255, 85 / 255, 139 / 255, 0.14)

    // ------------------------------------------------------------
    // NDL Tinted Surfaces
    // ------------------------------------------------------------

    readonly property color surfaceTintColor:
        nashiPalette === "mint"
            ? Qt.rgba(215 / 255, 250 / 255, 238 / 255,
                    darkMode ? 0.08 : 0.30)
            : nashiPalette === "sky"
                ? Qt.rgba(215 / 255, 232 / 255, 255 / 255,
                        darkMode ? 0.08 : 0.30)
                : Qt.rgba(255 / 255, 226 / 255, 238 / 255,
                        darkMode ? 0.08 : 0.32)

    readonly property color dockColor:
        glass(
            nashiPalette === "mint"
                ? (darkMode
                    ? Qt.rgba(24 / 255, 44 / 255, 40 / 255, 0.78)
                    : Qt.rgba(240 / 255, 252 / 255, 247 / 255, 0.76))
                : nashiPalette === "sky"
                    ? (darkMode
                        ? Qt.rgba(26 / 255, 36 / 255, 58 / 255, 0.78)
                        : Qt.rgba(241 / 255, 247 / 255, 255 / 255, 0.76))
                    : (darkMode
                        ? Qt.rgba(46 / 255, 31 / 255, 50 / 255, 0.78)
                        : Qt.rgba(255 / 255, 245 / 255, 250 / 255, 0.76))
        )

    readonly property color panelColor:
        surfaceTintColor

    readonly property color controlColor:
        strongGlassColor

    // Fond des fenêtres d'apps Nashi (NWindow) : presque opaque, le
    // shell ne demande pas de flou à KWin.
    readonly property color windowColor:
        glass(
            darkMode
                ? Qt.rgba(36 / 255, 28 / 255, 46 / 255, 0.97)
                : Qt.rgba(255 / 255, 250 / 255, 253 / 255, 0.97)
        )

    // Rouge doux (fermer, actions destructives)
    readonly property color dangerColor: "#ff647c"

    // Cartes et boutons posés sur un panneau (panneau d'état…)
    readonly property color panelCardColor:
        darkMode ? Qt.rgba(1, 1, 1, 0.07) : Qt.rgba(1, 1, 1, 0.72)

    readonly property color panelCardHoverColor:
        darkMode ? Qt.rgba(1, 1, 1, 0.13) : Qt.rgba(1, 1, 1, 0.98)

    // ------------------------------------------------------------
    // NDL Geometry
    //
    // Grands rayons : tout est arrondi, rien n'a d'angle vif.
    // ------------------------------------------------------------

    readonly property int radiusSmall: 14
    readonly property int radiusMedium: 20
    readonly property int radiusLarge: 28
    readonly property int radiusXLarge: 36

    // ------------------------------------------------------------
    // NDL Motion
    // ------------------------------------------------------------

    readonly property int motionFast: 160 * motionScale
    readonly property int motionNormal: 260 * motionScale
    readonly property int motionSlow: 420 * motionScale

    // ------------------------------------------------------------
    // NDL Desktop Layout
    // ------------------------------------------------------------

    readonly property int desktopTopInset: 14
    readonly property int desktopSideInset: 18
    readonly property int desktopBottomInset: 18

    readonly property int islandHeight: 44
    readonly property int islandCollapsedWidth: 196
    readonly property int islandExpandedWidth: 365
    readonly property int islandExpandedHeight: 78

    readonly property int flowShelfWidth: 58
    readonly property int flowShelfButtonSize: 44

    readonly property int dockHeight: 74
    readonly property int dockRadius: 27
    readonly property int dockButtonSize: 55

    readonly property int systemStatusHeight: 38

    readonly property int desktopContentTop:
        desktopTopInset + islandHeight + 18

    readonly property int desktopContentBottom:
        desktopBottomInset + dockHeight + 20
}
