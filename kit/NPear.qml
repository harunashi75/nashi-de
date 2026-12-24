import QtQuick
import QtQuick.Shapes

// La poire de Nashi (un nashi, rond) : le logo, et le corps d'Airi. Le fruit
// prend la couleur d'accent, éclairé de l'intérieur. Mêmes tracés, sur 100,
// que data/logo/generate.py (fastfetch, icônes) et data/plymouth/generate.py.
//
// Ne dépend que de QtQuick : l'écran de connexion et le verrouillage l'utilisent.
Item {
    id: pear

    property real size: 32
    property color fruit: "#e3c27e"
    // Fond clair : la tige et la feuille plus foncées
    property bool onLight: false
    // Les yeux du logo ; Airi dessine les siens, qui bougent
    property bool eyes: true

    // Le milieu du fruit, sans la tige ni la feuille
    readonly property real middle: size * 0.575

    function lit(t) {
        return Qt.rgba(1 * t + fruit.r * (1 - t), 0.973 * t + fruit.g * (1 - t), 0.91 * t + fruit.b * (1 - t), 1)
    }

    implicitWidth: size
    implicitHeight: size
    width: size
    height: size

    Item {
        width: 100
        height: 100
        transformOrigin: Item.TopLeft
        scale: pear.size / 100

        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeWidth: -1
                fillGradient: RadialGradient {
                    centerX: 43.5
                    centerY: 46
                    centerRadius: 57
                    focalX: 43.5
                    focalY: 46
                    GradientStop { position: 0; color: pear.lit(1) }
                    GradientStop { position: 0.55; color: pear.lit(0.45) }
                    GradientStop { position: 1; color: pear.fruit }
                }
                PathSvg { path: "M50 27C54 23.5 62 21.5 69 23.5C84 28 92 42 91 58C90 79 72 93 50 93C28 93 10 79 9 58C8 42 16 28 31 23.5C38 21.5 46 23.5 50 27Z" }
            }
            ShapePath {
                strokeWidth: 5
                strokeColor: pear.onLight ? "#7a5a30" : "#b08a55"
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                PathSvg { path: "M50 30C49.5 21 51 13 57 6" }
            }
            ShapePath {
                strokeWidth: -1
                fillColor: pear.onLight ? "#6f9143" : "#9dbb6f"
                PathSvg { path: "M55 17C60 6 74 3 84 8C79 19 66 23 55 17Z" }
            }
        }

        Repeater {
            model: pear.eyes ? 2 : 0

            Rectangle {
                required property int index

                x: index === 0 ? 35 : 56.5
                y: 48
                width: 8.5
                height: 17
                radius: 4.2
                color: "#1b1a1d"
            }
        }
    }
}
