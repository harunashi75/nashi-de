import QtQuick

// Le logo de Nashi, en Calme (design/calme/aura.html, « le mot ») : « nashi »
// en lettres fines, et le point du i est la lumière d'Airi, à la couleur
// d'accent. En petit (compact), le i seul sous sa lumière.
Item {
    id: logo

    // Hauteur du logo ; le mot fait environ 2,3 fois sa hauteur en largeur
    property int size: 32
    property bool compact: false
    property color ink: Theme.textColor
    property color light: Theme.darkMode ? Theme.accentColor : Theme.accentTextColor

    // Le corps du texte : la hauteur du logo, de la tête du i au pied du h
    readonly property real em: size * 0.9

    implicitWidth: compact ? size : word.implicitWidth
    implicitHeight: size
    Accessible.role: Accessible.Graphic
    Accessible.name: "Nashi"

    // « nash » puis le i sans point : la lumière se centre sur lui
    Row {
        id: word

        anchors.horizontalCenter: logo.compact ? parent.horizontalCenter : undefined
        // La ligne de base aux quatre cinquièmes de la hauteur
        y: logo.size * 0.86 - stem.baselineOffset

        Text {
            visible: !logo.compact
            text: "nash"
            color: logo.ink
            font: stem.font
        }

        Text {
            id: stem

            text: "ı"
            color: logo.ink
            font { family: "Ubuntu"; weight: Font.Light; pixelSize: logo.em }
        }
    }

    // La lumière, avec son halo
    Item {
        readonly property real radius: logo.em * (logo.compact ? 0.13 : 0.1)

        x: word.x + stem.x + (stem.width - width) / 2
        y: word.y + stem.baselineOffset - logo.em * 0.79 - height / 2
        width: radius * 2
        height: radius * 2

        // Un halo très doux autour du point
        Repeater {
            model: 3

            Rectangle {
                required property int index

                anchors.centerIn: parent
                width: parent.width * (1.8 + index * 0.9)
                height: width
                radius: width / 2
                color: logo.light
                opacity: 0.12 - index * 0.035
            }
        }

        Rectangle {
            anchors.fill: parent
            radius: width / 2
            color: logo.light
        }
    }
}
