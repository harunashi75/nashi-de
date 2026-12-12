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
        lilac: "#c5b5ff",
        mint: "#a8e6c4",
        rose: "#ffb5c7",
        sky: "#a9d4ff",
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

    // Couleurs de Nashi Flow (animé et fixe) : les lilas d'origine, tournés
    // vers la teinte de l'accent choisi. En lilas, rien ne change.
    function flowColors(light, accent) {
        const lilac = Qt.color(accents.lilac)
        const target = Qt.color(accent)
        const tone = hex => {
            const color = Qt.color(hex)
            if (String(target) === String(lilac))
                return color
            const saturation = color.hslSaturation * target.hslSaturation / lilac.hslSaturation
            // Sur fond clair, le jaune et le vert paraissent bien plus pâles
            // que le lilas à clarté égale : leurs rubans sont un peu foncés
            const luma = c => 0.299 * c.r + 0.587 * c.g + 0.114 * c.b
            const shade = light && color.hslLightness < 0.9
                ? Math.max(0, luma(target) - luma(lilac)) * 1.4 : 0
            return Qt.hsla(target.hslHue, Math.min(1, saturation), color.hslLightness - shade, 1)
        }
        const base = light
            ? { top: "#f8f7ff", bottom: "#ece8fb", aura: "#8c74ff",
                ribbons: ["#b7a8ff", "#a08cf0", "#c5b5f5", "#8c74ff"] }
            : { top: "#08070d", bottom: "#0d0b16", aura: "#c5b5ff",
                ribbons: ["#6e58c8", "#8c74ff", "#c5b5ff", "#9678e1"] }
        return { top: tone(base.top), bottom: tone(base.bottom), aura: tone(base.aura),
                 ribbons: base.ribbons.map(tone) }
    }

    function withAlpha(c, a) {
        return Qt.rgba(c.r, c.g, c.b, a)
    }

    // Couleur dérivée de l'accent : décalage de teinte (en tours) et opacité
    function hue(alpha, shift) {
        const c = accentColor
        return Qt.hsla((Math.max(0, c.hslHue) + (shift || 0) + 1) % 1, 0.9, darkMode ? 0.74 : 0.55, alpha)
    }

    // Voile et liseré d'accent, posés sur le ciel : panneaux, cartes, bulles
    readonly property color veilColor: withAlpha(accentColor, darkMode ? 0.06 : 0.12)
    readonly property color veilHoverColor: withAlpha(accentColor, darkMode ? 0.24 : 0.32)
    readonly property color lineColor: withAlpha(accentColor, darkMode ? 0.18 : 0.5)
    readonly property color outlineColor: withAlpha(accentColor, darkMode ? 0.4 : 0.85)

    readonly property color accentSoftColor: withAlpha(accentColor, darkMode ? 0.22 : 0.50)
    readonly property color accentSofterColor: withAlpha(accentColor, darkMode ? 0.10 : 0.24)
    readonly property color glowColor: withAlpha(accentColor, 0.30)

    // Accent utilisé comme couleur de texte ou d'icône : le pastel
    // est assombri en mode clair pour rester lisible
    readonly property color accentTextColor:
        darkMode ? accentColor : Qt.darker(accentColor, 2.0)

    // Encre posée sur l'accent (texte, icônes, coches)
    readonly property color inkColor: "#1a1530"

    // ------------------------------------------------------------
    // Texte
    // ------------------------------------------------------------

    readonly property color textColor:
        darkMode ? "#f3f0ff" : "#1a1530"

    readonly property color mutedTextColor:
        darkMode ? "#b7b2cc" : "#625e78"

    readonly property color subtleTextColor:
        darkMode ? "#8a86a0" : "#8a86a0"

    // ------------------------------------------------------------
    // Surfaces
    //
    // panel : barre, dock, panneaux, fenêtres
    // surface : boutons, tuiles, groupes posés sur un panneau
    // ------------------------------------------------------------

    readonly property color basePanelColor:
        darkMode ? "#110f19" : "#f8f7ff"

    readonly property color surfaceColor:
        darkMode ? "#1e1b2c" : "#ece8fb"

    readonly property color surfaceHoverColor:
        darkMode ? "#2a2638" : "#e0daf6"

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
