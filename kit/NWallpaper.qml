import QtQuick
import QtQuick.Shapes

// Fond fixe Nashi : Nashi Flow arrêté sur une image (mêmes rubans et même
// aura que ui/wallpaper/flow.frag), dessiné en QML. Utilisé par le
// bureau, sous Flow ou à sa place, et par les aperçus de Réglages (à
// n'importe quelle taille).
//
// Les préréglages Océan, Crépuscule et Forêt ont leurs propres teintes. Une
// autre couleur donne les siennes. « light » : la version claire de Flow.
Item {
    id: wallpaper

    property color presetColor: "transparent"
    property bool light: false

    readonly property var presets: ({
        "#235b62": { top: "#050b0f", bottom: "#08161b", aura: "#70c8cc",
                     ribbons: ["#2f7880", "#3b98a6", "#70c8cc", "#4a8fb0"] },
        "#784b58": { top: "#0d070b", bottom: "#170d14", aura: "#e5a6bc",
                     ribbons: ["#945c70", "#c0708f", "#e5a6bc", "#a870a0"] },
        "#426953": { top: "#060b08", bottom: "#0b1510", aura: "#a4c9a2",
                     ribbons: ["#4f8064", "#6aa67a", "#a4c9a2", "#5f9a86"] }
    })
    readonly property var colors: {
        if (presetColor.a > 0) {
            const bright = Qt.lighter(presetColor, 1.7)
            return presets[presetColor.toString()] ?? {
                top: Qt.darker(presetColor, 7), bottom: Qt.darker(presetColor, 4), aura: bright,
                ribbons: [presetColor, Qt.lighter(presetColor, 1.3), bright, presetColor]
            }
        }
        if (light)
            return { top: "#f8f7ff", bottom: "#ece8fb", aura: "#8c74ff",
                     ribbons: ["#b7a8ff", "#a08cf0", "#c5b5f5", "#8c74ff"] }
        return { top: "#08070d", bottom: "#0d0b16", aura: "#c5b5ff",
                 ribbons: ["#6e58c8", "#8c74ff", "#c5b5ff", "#9678e1"] }
    }

    function tint(color, alpha) {
        const value = Qt.color(color)
        return Qt.rgba(value.r, value.g, value.b, alpha)
    }

    implicitWidth: 1280
    implicitHeight: 720
    clip: true

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: wallpaper.colors.top }
            GradientStop { position: 1; color: wallpaper.colors.bottom }
        }
    }

    // Un ruban : une crête floue puis une traîne qui s'efface vers le bas
    component Ribbon: Shape {
        id: ribbon

        required property int index
        readonly property color hue: wallpaper.colors.ribbons[index]
        readonly property real base: height * (0.50 + index * 0.125)
        // Épaisseurs prévues pour 1600 de large
        readonly property real unit: width / 1600
        readonly property var crest: {
            const phase = index * 1.15
            const points = []
            for (let j = 0; j <= 80; ++j) {
                const x = -40 + (width + 80) * j / 80
                const turn = x / Math.max(1, width) * Math.PI
                points.push(Qt.point(x, base + height * (0.095 * Math.sin(turn * 2 + phase)
                    + 0.04 * Math.sin(turn * 3.2 - phase * 0.7 + index * 0.4))))
            }
            return points
        }

        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeWidth: -1
            fillGradient: LinearGradient {
                x1: 0
                x2: 0
                y1: ribbon.base - ribbon.height * 0.13
                y2: ribbon.base + ribbon.height * 0.30
                GradientStop { position: 0; color: wallpaper.tint(ribbon.hue, 0.17) }
                GradientStop { position: 0.45; color: wallpaper.tint(ribbon.hue, 0.07) }
                GradientStop { position: 1; color: wallpaper.tint(ribbon.hue, 0) }
            }
            PathPolyline {
                path: ribbon.crest.concat([Qt.point(ribbon.width + 40, ribbon.height + 40),
                    Qt.point(-40, ribbon.height + 40), ribbon.crest[0]])
            }
        }
        ShapePath {
            fillColor: "transparent"
            strokeColor: wallpaper.tint(ribbon.hue, 0.04)
            strokeWidth: 20 * ribbon.unit
            PathPolyline { path: ribbon.crest }
        }
        ShapePath {
            fillColor: "transparent"
            strokeColor: wallpaper.tint(ribbon.hue, 0.28)
            strokeWidth: Math.max(0.8, 1.5 * ribbon.unit)
            PathPolyline { path: ribbon.crest }
        }
    }

    Ribbon { index: 0 }
    Ribbon { index: 1 }
    Ribbon { index: 2 }
    Ribbon { index: 3 }

    // Aura en bas : un disque dégradé, étiré en largeur
    Shape {
        id: aura

        readonly property real reach: wallpaper.height * 0.333

        x: wallpaper.width / 2 - reach
        y: wallpaper.height * 1.06 - reach
        width: 2 * reach
        height: 2 * reach
        transform: Scale {
            origin.x: aura.reach
            xScale: Math.min(1100, wallpaper.width * 1.2) * 0.52 / Math.max(1, aura.reach)
        }

        ShapePath {
            strokeWidth: -1
            fillGradient: RadialGradient {
                centerX: aura.reach
                centerY: aura.reach
                focalX: centerX
                focalY: centerY
                centerRadius: Math.max(1, aura.reach)
                GradientStop { position: 0; color: wallpaper.tint(wallpaper.colors.aura, 0.31) }
                GradientStop { position: 0.55; color: wallpaper.tint(wallpaper.colors.aura, 0.08) }
                GradientStop { position: 1; color: wallpaper.tint(wallpaper.colors.aura, 0) }
            }
            PathRectangle { width: aura.width; height: aura.height }
        }
    }
}
