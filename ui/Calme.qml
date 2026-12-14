pragma Singleton

import QtQuick
import NashiKit

// Calme : le langage du shell. Presque rien, du texte, une seule lumière
// (Airi). Le fond, l'encre et les traits suivent le mode clair ou sombre ;
// la lumière suit la couleur d'accent. Voir design/calme/index.html.
QtObject {
    readonly property bool dark: Theme.darkMode

    readonly property color bg: dark ? "#0c0c0d" : "#f3f2ef"
    // Ce qui se pose sur les fenêtres (réponses, contrôle éphémère)
    readonly property color paper: dark ? "#131314" : "#fbfbf9"
    readonly property color ink: dark ? "#ecebe8" : "#1c1c1b"
    readonly property color soft: dark ? "#9d9b95" : "#5c5a55"
    readonly property color faint: dark ? "#807e79" : "#6c6a65"
    // Ce qui ne se lit pas (points de séparation) : plus pâle que « faint »
    readonly property color trace: dark ? "#4a4946" : "#b9b7b1"
    readonly property color line: dark ? "#2a2a2b" : "#dddbd6"
    // Airi
    readonly property color light: dark ? Theme.accentColor : Theme.accentTextColor
    // Airi a quelque chose pour toi
    readonly property color warm: dark ? "#e6b980" : "#b8752a"

    readonly property string font: "Ubuntu"

    // Des fondus, jamais de rebonds ; rien si les animations sont coupées
    readonly property int slow: Theme.reduceMotion ? 0 : 700
    readonly property int normal: Theme.reduceMotion ? 0 : 400
    readonly property int fast: Theme.reduceMotion ? 0 : 220

    // La ligne d'intention : largeur et écart au bas de l'écran
    readonly property int lineWidth: 560
    readonly property int lineBottom: 30
}
