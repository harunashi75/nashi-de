pragma Singleton

import QtQuick
import NashiKit
import NashiUI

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
    // Le trait qu'on manipule : la ligne, un niveau, un interrupteur
    readonly property color track: Theme.trackColor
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
    // Au repos, la ligne monte pour laisser la place aux activités en dessous
    readonly property int restLineBottom: Activities.list.length > 0 ? 84 : lineBottom
    // On écrit dans la ligne : l'horizon et la lueur s'éclairent
    property bool typing: false

    // Où est le pointeur sur l'écran, quand le fond du bureau le voit : le
    // regard d'Airi le suit. Faux dès qu'une fenêtre le recouvre.
    property point pointer: Qt.point(0, 0)
    property bool pointerKnown: false

    // L'heure en chiffres : 12 h si la langue le veut, mais sans AM / PM
    function time(date) {
        return Qt.formatTime(date, Qt.locale().timeFormat(Locale.ShortFormat).toLowerCase().indexOf("a") >= 0
            ? "h:mm" : "HH:mm")
    }

    // Cette fenêtre (TaskManager.windows) est-elle dans l'espace où l'on est ?
    function inSpace(window) {
        const space = WorkspaceControl.desktopIds[WorkspaceControl.currentIndex]
        return !space || !window.desktops || window.desktops.length === 0 || window.desktops.includes(space)
    }
}
