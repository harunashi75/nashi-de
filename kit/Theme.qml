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
    // "flow:light". Sinon le chemin d'une image.
    readonly property bool flowWallpaper:
        wallpaper === "" || wallpaper.startsWith("flow:")

    readonly property bool flowLight:
        // Quand le ciel suit l'heure, il reste assez sombre pour l'encre claire
        !(flowWallpaper && ThemeManager.skyFollowsHour)
        && (wallpaper === "flow:light" || (wallpaper === "" && !darkMode))

    // Confort & accessibilité (Réglages > Accessibilité)
    readonly property bool calmInterface:
        ThemeManager.calmInterface

    readonly property bool reduceTransparency:
        ThemeManager.reduceTransparency

    readonly property bool highContrast:
        ThemeManager.highContrast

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
    // Accent (Réglages > Apparence) : poire, sakura, yuzu, azur, prune.
    // Les couleurs sont dans kit/accents.h
    // ------------------------------------------------------------

    readonly property var accents: ThemeManager.accentColors(true)
    readonly property var accentTexts: ThemeManager.accentColors(false)

    readonly property var accentNames: ({
        pear: qsTr("Poire"),
        sakura: qsTr("Sakura"),
        yuzu: qsTr("Yuzu"),
        azure: qsTr("Azur"),
        plum: qsTr("Prune")
    })

    readonly property color accentColor:
        accents[nashiPalette] || accents.pear

    // Second ton pour les dégradés : l'accent tiré vers le bleu nuit
    // du fond d'écran
    readonly property color accentSecondaryColor:
        Qt.tint(accentColor, Qt.rgba(85 / 255, 108 / 255, 170 / 255, 0.45))

    // Le ciel de Nashi Flow (animé et fixe) : la nuit, le jour sur fond clair,
    // ou, si on lui donne une heure (de 0 à 24), les couleurs de ce moment.
    // Les nébuleuses prennent la teinte de l'accent.
    function skyColors(light, accent, hour) {
        const target = Qt.color(accent)
        const base = Math.max(0, target.hslHue)
        const clouds = [0, 0.125, -0.11].map(shift =>
            Qt.hsla((base + shift + 1) % 1, light ? 0.75 : 0.8, light ? 0.68 : 0.62, 1))
        if (light)
            return { top: Qt.color("#f8f7ff"), bottom: Qt.color("#e6e3fa"), brightness: 0.8, day: false, clouds: clouds }

        // Heure, haut du ciel, horizon, éclat des étoiles
        const moments = [[0, "#07060c", "#0e0c18", 1], [5, "#07060c", "#0e0c18", 1], [7, "#1b1740", "#b4607a", 0.55],
                         [10, "#24366e", "#5f79b8", 0.3], [17, "#242f66", "#6c63a6", 0.35], [20, "#160f33", "#9a4a64", 0.7],
                         [22, "#07060c", "#0e0c18", 1], [24, "#07060c", "#0e0c18", 1]]
        const h = hour < 0 ? 0 : hour
        const next = moments.findIndex(m => m[0] > h)
        const from = moments[next - 1], to = moments[next]
        const t = (h - from[0]) / (to[0] - from[0])
        const mix = (a, b) => {
            const x = Qt.color(a), y = Qt.color(b)
            return Qt.rgba(x.r + (y.r - x.r) * t, x.g + (y.g - x.g) * t, x.b + (y.b - x.b) * t, 1)
        }
        const brightness = from[3] + (to[3] - from[3]) * t
        return { top: mix(from[1], to[1]), bottom: mix(from[2], to[2]), brightness: brightness,
                 day: brightness < 0.5, clouds: clouds }
    }

    // « item » est-il dans « root » ? Avec Window.activeFocusItem : montrer au
    // clavier ce que la rangée ne montre qu'au survol
    function within(item, root) {
        while (item && item !== root)
            item = item.parent
        return item !== null && item !== undefined
    }

    function withAlpha(c, a) {
        return Qt.rgba(c.r, c.g, c.b, a)
    }

    // Couleur dérivée de l'accent : décalage de teinte (en tours) et opacité
    function hue(alpha, shift) {
        const c = accentColor
        return Qt.hsla((Math.max(0, c.hslHue) + (shift || 0) + 1) % 1, 0.45, darkMode ? 0.72 : 0.5, alpha)
    }

    // Calme : papier et encre. Le voile est à peine une teinte, le trait
    // est celui qui sépare les lignes ; l'accent reste la lumière d'Airi.
    readonly property color veilColor: darkMode ? Qt.rgba(1, 1, 1, 0.025) : Qt.rgba(0, 0, 0, 0.025)
    readonly property color veilHoverColor: darkMode ? Qt.rgba(1, 1, 1, 0.06) : Qt.rgba(0, 0, 0, 0.05)
    readonly property color lineColor: highContrast ? (darkMode ? "#656461" : "#8a8882")
        : (darkMode ? "#2a2a2b" : "#dddbd6")
    readonly property color outlineColor: highContrast ? trackColor
        : (darkMode ? "#3d3d3e" : "#c9c7c1")
    // Le trait qu'on manipule (interrupteur, niveau, champ, la ligne) : au
    // moins 3:1 sur le fond. lineColor, lui, ne fait que séparer
    readonly property color trackColor: highContrast ? (darkMode ? "#9d9b95" : "#5c5a55")
        : (darkMode ? "#696865" : "#868480")

    readonly property color accentSoftColor: withAlpha(accentColor, darkMode ? 0.22 : 0.50)
    readonly property color accentSofterColor: withAlpha(accentColor, darkMode ? 0.10 : 0.24)
    readonly property color glowColor: withAlpha(accentColor, 0.30)

    // Accent utilisé comme couleur de texte ou d'icône : sa version
    // assombrie en mode clair, pour rester lisible
    readonly property color accentTextColor:
        darkMode ? accentColor : (accentTexts[nashiPalette] || accentTexts.pear)

    // Encre posée sur l'accent (texte, icônes, coches)
    readonly property color inkColor: "#151417"

    // ------------------------------------------------------------
    // Texte
    // ------------------------------------------------------------

    readonly property color textColor:
        darkMode ? "#ecebe8" : "#1c1c1b"

    readonly property color mutedTextColor:
        highContrast ? (darkMode ? "#b4b2ac" : "#4a4844")
            : (darkMode ? "#9d9b95" : "#5c5a55")

    readonly property color subtleTextColor:
        highContrast ? (darkMode ? "#a3a19b" : "#52504b")
            : (darkMode ? "#807e79" : "#6c6a65")

    // Ce qui ne se lit pas (points de séparation) : plus pâle que subtle
    readonly property color traceColor:
        highContrast ? (darkMode ? "#73716c" : "#94928c")
            : (darkMode ? "#4a4946" : "#b9b7b1")

    // Une alerte, ou Airi a quelque chose pour toi : corail, hors accent
    readonly property color warmColor:
        darkMode ? "#ff8a6b" : "#b0521a"

    // ------------------------------------------------------------
    // Surfaces
    //
    // panel : barre, dock, panneaux, fenêtres
    // surface : boutons, tuiles, groupes posés sur un panneau
    // ------------------------------------------------------------

    // Le fond : le bureau, l'écran de démarrage, le voile des dialogues
    readonly property color backgroundColor:
        darkMode ? "#0c0c0d" : "#f3f2ef"

    readonly property color basePanelColor:
        darkMode ? "#131314" : "#fbfbf9"

    readonly property color surfaceColor:
        darkMode ? "#1b1b1c" : "#f1f0ec"

    readonly property color surfaceHoverColor:
        darkMode ? "#232324" : "#e8e6e1"

    // Légère transparence seulement, jamais de verre dépoli
    readonly property color glassColor:
        glass(withAlpha(basePanelColor, 0.96))

    readonly property color strongGlassColor:
        basePanelColor

    readonly property color cardColor:
        surfaceColor

    readonly property color borderColor:
        lineColor

    readonly property color hairlineColor:
        lineColor

    readonly property color surfaceTintColor:
        withAlpha(accentColor, darkMode ? 0.05 : 0.08)

    readonly property color dockColor: glassColor

    readonly property color panelColor: basePanelColor

    readonly property color controlColor: basePanelColor

    // Fond des fenêtres d'apps Nashi (NWindow)
    readonly property color windowColor: basePanelColor

    // Rouge doux (fermer, actions destructives)
    readonly property color dangerColor: darkMode ? "#e8928d" : "#b84a43"

    // Cartes et boutons posés sur un panneau
    readonly property color panelCardColor: surfaceColor

    readonly property color panelCardHoverColor: surfaceHoverColor

    // Ombre portée des panneaux flottants
    readonly property color shadowColor: Qt.rgba(0, 0, 0, 0.30)

    // ------------------------------------------------------------
    // Géométrie (Calme) : des coins à peine adoucis, pas de pilules
    // ------------------------------------------------------------

    readonly property int radiusSmall: 6
    readonly property int radiusMedium: 8
    readonly property int radiusLarge: 10
    readonly property int radiusXLarge: 14
    readonly property int radiusPill: 8

    // Par usage : ce sont ceux à employer dans les composants
    readonly property int radiusCard: WindowMetrics.RadiusCard
    readonly property int radiusControl: WindowMetrics.RadiusControl
    readonly property int radiusMenu: WindowMetrics.RadiusMenu
    readonly property int radiusMenuItem: WindowMetrics.RadiusMenuItem
    readonly property int controlHeight: WindowMetrics.ControlHeight

    // Texte
    // Toute taille de texte passe par ici, pour suivre Réglages >
    // Accessibilité ; et les largeurs qui contiennent un mot. Rien sous 12
    function scaled(size) {
        return Math.round(size * ThemeManager.textSize / 100)
    }

    readonly property int fontTitle: scaled(30)
    readonly property int fontBody: scaled(14)
    readonly property int fontSmall: scaled(13)
    readonly property int fontCaption: scaled(12)

    // États
    readonly property real disabledOpacity: 0.45

    // ------------------------------------------------------------
    // Animations
    // ------------------------------------------------------------

    readonly property int motionFast: 160 * motionScale
    readonly property int motionNormal: 260 * motionScale
    readonly property int motionSlow: 420 * motionScale
}
