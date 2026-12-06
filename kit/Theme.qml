pragma Singleton

import QtQuick

// Nashi DE : jetons de thème partagés par toute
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

    // Fond animé Nashi Flow : "" (suit le thème), "flow:dark",
    // "flow:light". "nashi" = ancien fond fixe.
    readonly property bool flowWallpaper:
        wallpaper === "" || wallpaper.startsWith("flow:")

    readonly property bool flowLight:
        wallpaper === "flow:light" || (wallpaper === "" && !darkMode)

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
    // Nashi DE 1.3
    //
    // Surfaces ardoise unies et un accent pastel unique. Le texte
    // posé sur l'accent est toujours à l'encre (inkColor).
    // ============================================================

    // ------------------------------------------------------------
    // Accent (Réglages > Apparence) : lilas, menthe, rose, ciel, soleil
    // ------------------------------------------------------------

    readonly property var accents: ({
        lilac: "#b7a8ff",
        mint: "#9bd8c3",
        rose: "#ffb5c7",
        sky: "#a8d2ff",
        sun: "#f6d08b"
    })

    readonly property var accentNames: ({
        lilac: "Lilas",
        mint: "Menthe",
        rose: "Rose",
        sky: "Ciel",
        sun: "Soleil"
    })

    readonly property color accentColor:
        accents[nashiPalette] || accents.lilac

    // Second ton pour les dégradés : l'accent tiré vers le bleu nuit
    // du fond d'écran
    readonly property color accentSecondaryColor:
        Qt.tint(accentColor, Qt.rgba(85 / 255, 108 / 255, 170 / 255, 0.45))

    function withAlpha(c, a) {
        return Qt.rgba(c.r, c.g, c.b, a)
    }

    readonly property color accentSoftColor: withAlpha(accentColor, darkMode ? 0.22 : 0.50)
    readonly property color accentSofterColor: withAlpha(accentColor, darkMode ? 0.10 : 0.24)
    readonly property color glowColor: withAlpha(accentColor, 0.30)

    // Accent utilisé comme couleur de texte ou d'icône : le pastel
    // est assombri en mode clair pour rester lisible
    readonly property color accentTextColor:
        darkMode ? accentColor : Qt.darker(accentColor, 2.0)

    // Encre posée sur l'accent (texte, icônes, coches)
    readonly property color inkColor: "#21183d"

    // ------------------------------------------------------------
    // Texte
    // ------------------------------------------------------------

    readonly property color textColor:
        darkMode ? "#e9e9f0" : "#25243a"

    readonly property color mutedTextColor:
        darkMode ? "#a6a8b9" : "#68677a"

    readonly property color subtleTextColor:
        darkMode ? "#7d7f91" : "#9796a8"

    // ------------------------------------------------------------
    // Surfaces
    //
    // panel : barre, dock, panneaux, fenêtres
    // surface : boutons, tuiles, groupes posés sur un panneau
    // ------------------------------------------------------------

    readonly property color basePanelColor:
        darkMode ? "#20212b" : "#f9f8ff"

    readonly property color surfaceColor:
        darkMode ? "#2c2e3b" : "#eae8f4"

    readonly property color surfaceHoverColor:
        darkMode ? "#363848" : "#dfdcee"

    // Légère transparence seulement, jamais de verre dépoli
    readonly property color glassColor:
        glass(withAlpha(basePanelColor, 0.96))

    readonly property color strongGlassColor:
        basePanelColor

    readonly property color cardColor:
        surfaceColor

    readonly property color borderColor:
        darkMode
            ? Qt.rgba(1, 1, 1, 0.08)
            : Qt.rgba(37 / 255, 36 / 255, 58 / 255, 0.08)

    readonly property color hairlineColor:
        darkMode
            ? Qt.rgba(1, 1, 1, 0.07)
            : Qt.rgba(37 / 255, 36 / 255, 58 / 255, 0.10)

    readonly property color surfaceTintColor:
        withAlpha(accentColor, darkMode ? 0.05 : 0.08)

    readonly property color dockColor: glassColor

    readonly property color panelColor: basePanelColor

    readonly property color controlColor: basePanelColor

    // Fond des fenêtres d'apps Nashi (NWindow)
    readonly property color windowColor: basePanelColor

    // Rouge doux (fermer, actions destructives)
    readonly property color dangerColor: "#ff7b8e"

    // Cartes et boutons posés sur un panneau
    readonly property color panelCardColor: surfaceColor

    readonly property color panelCardHoverColor: surfaceHoverColor

    // Ombre portée des panneaux flottants
    readonly property color shadowColor: Qt.rgba(0, 0, 0, 0.30)

    // ------------------------------------------------------------
    // Géométrie : tout est arrondi, boutons en pilule
    // ------------------------------------------------------------

    readonly property int radiusSmall: 14
    readonly property int radiusMedium: 20
    readonly property int radiusLarge: 26
    readonly property int radiusXLarge: 32
    readonly property int radiusPill: 24

    // Par usage : ce sont ceux à employer dans les composants
    readonly property int radiusCard: WindowMetrics.RadiusCard
    readonly property int radiusControl: WindowMetrics.RadiusControl
    readonly property int radiusMenu: WindowMetrics.RadiusMenu
    readonly property int radiusMenuItem: WindowMetrics.RadiusMenuItem
    readonly property int controlHeight: WindowMetrics.ControlHeight

    // Texte
    readonly property int fontTitle: 27
    readonly property int fontBody: 14
    readonly property int fontSmall: 12
    readonly property int fontCaption: 11

    // États
    readonly property real disabledOpacity: 0.45

    // ------------------------------------------------------------
    // Animations
    // ------------------------------------------------------------

    readonly property int motionFast: 160 * motionScale
    readonly property int motionNormal: 260 * motionScale
    readonly property int motionSlow: 420 * motionScale

    // ------------------------------------------------------------
    // Bureau
    // ------------------------------------------------------------

    readonly property int desktopTopInset: 14
    readonly property int desktopSideInset: 18
    readonly property int desktopBottomInset: 16

    // Barre du haut : pilule pleine largeur
    readonly property int topBarHeight: 50
    readonly property int topBarRadius: 32

    readonly property int dockHeight: dockButtonSize + 18
    readonly property int dockRadius: 30
    readonly property int dockButtonSize: ThemeManager.dockSize
    readonly property int dockButtonRadius: 18

    readonly property int desktopContentTop:
        desktopTopInset + topBarHeight + 14

    readonly property int desktopContentBottom:
        desktopBottomInset + dockHeight + 20
}
