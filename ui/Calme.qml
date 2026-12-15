pragma Singleton

import QtQuick
import NashiKit

// Calme : le langage du shell. Presque rien, du texte, une seule lumière
// (Airi). Les couleurs sont celles du kit (Theme), sous les noms courts du
// shell : une seule palette pour le bureau et les applications. Ici ne vit
// que ce qui est propre au shell : la police, les durées, la ligne.
QtObject {
    readonly property bool dark: Theme.darkMode

    readonly property color bg: Theme.backgroundColor
    // Ce qui se pose sur les fenêtres (réponses, contrôle éphémère)
    readonly property color paper: Theme.basePanelColor
    readonly property color ink: Theme.textColor
    readonly property color soft: Theme.mutedTextColor
    readonly property color faint: Theme.subtleTextColor
    // Ce qui ne se lit pas (points de séparation) : plus pâle que « faint »
    readonly property color trace: Theme.traceColor
    readonly property color line: Theme.lineColor
    // Airi
    readonly property color light: dark ? Theme.accentColor : Theme.accentTextColor
    // Airi a quelque chose pour toi
    readonly property color warm: Theme.warmColor

    readonly property string font: "Ubuntu"

    // Des fondus, jamais de rebonds ; rien si les animations sont coupées
    readonly property int slow: Theme.reduceMotion ? 0 : 700
    readonly property int normal: Theme.reduceMotion ? 0 : 400
    readonly property int fast: Theme.reduceMotion ? 0 : 220

    // La ligne d'intention : largeur et écart au bas de l'écran
    readonly property int lineWidth: 560
    readonly property int lineBottom: 30
}
