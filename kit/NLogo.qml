import QtQuick

// Le logo de Nashi : la poire aux yeux d'Airi, puis « nashi os » en lettres
// fines (design/Nashi_logo_poire.html, « La lumière »). En petit (compact),
// la poire seule.
Item {
    id: logo

    // Hauteur du logo, celle de la poire
    property int size: 32
    property bool compact: false
    property color ink: Theme.textColor

    implicitWidth: compact ? size : word.x + word.implicitWidth
    implicitHeight: size
    Accessible.role: Accessible.Graphic
    Accessible.name: "Nashi OS"

    NPear {
        id: pear

        size: logo.size
        fruit: Theme.accentColor
        onLight: !Theme.darkMode
    }

    Text {
        id: word

        visible: !logo.compact
        x: logo.size * 1.3
        // Les lettres sans jambage se centrent sur le fruit
        y: pear.middle + font.pixelSize * 0.27 - baselineOffset
        text: "nashi os"
        color: logo.ink
        font { family: "Ubuntu"; weight: Font.Light; pixelSize: Math.round(logo.size * 0.74) }
    }
}
