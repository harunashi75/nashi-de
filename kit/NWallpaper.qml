import QtQuick
import QtQuick.Shapes

// Fond par défaut de Nashi DE 1.3 (maquette : #wall) : un dégradé
// nuit / prune, deux halos radiaux et une grande vague inclinée. Il
// est le même en clair et en sombre. Utilisé par le bureau et par
// les aperçus de Réglages (à n'importe quelle taille).
//
// Les préréglages Océan, Crépuscule et Forêt ont leur propre halo.
// Une autre teinte conserve le dégradé personnalisé.
Item {
    id: wallpaper

    property color presetColor: "transparent"
    readonly property bool hasPreset: presetColor.a > 0
    readonly property var presets: ({
        "#235b62": { start: "#183a51", end: "#142438", halo: "#70c8cc" },
        "#784b58": { start: "#51364e", end: "#28233e", halo: "#e5a6bc" },
        "#426953": { start: "#263e42", end: "#172b32", halo: "#a4c9a2" }
    })
    readonly property var preset: presets[presetColor.toString()]

    clip: true

    Rectangle {
        anchors.fill: parent
        color: "#151727"
    }

    // linear-gradient(145deg, #202b50, #514269 60%, #171e39)
    Shape {
        id: baseGradient

        anchors.fill: parent

        // Direction CSS 145° : vers le bas et la droite
        readonly property real dirX: Math.sin(145 * Math.PI / 180)
        readonly property real dirY: -Math.cos(145 * Math.PI / 180)
        readonly property real halfLength:
            (Math.abs(width * dirX) + Math.abs(height * dirY)) / 2

        ShapePath {
            strokeWidth: -1
            strokeColor: "transparent"

            fillGradient: LinearGradient {
                x1: baseGradient.width / 2 - baseGradient.dirX * baseGradient.halfLength
                y1: baseGradient.height / 2 - baseGradient.dirY * baseGradient.halfLength
                x2: baseGradient.width / 2 + baseGradient.dirX * baseGradient.halfLength
                y2: baseGradient.height / 2 + baseGradient.dirY * baseGradient.halfLength

                GradientStop {
                    position: 0
                    color: wallpaper.preset ? wallpaper.preset.start
                        : wallpaper.hasPreset ? wallpaper.presetColor : "#202b50"
                }
                GradientStop {
                    position: wallpaper.preset ? 0.5 : 0.6
                    color: wallpaper.preset ? wallpaper.presetColor
                        : wallpaper.hasPreset
                        ? Qt.tint(wallpaper.presetColor, "#99171e39")
                        : "#514269"
                }
                GradientStop { position: 1; color: wallpaper.preset ? wallpaper.preset.end : "#171e39" }
            }

            startX: 0
            startY: 0

            PathLine { x: baseGradient.width; y: 0 }
            PathLine { x: baseGradient.width; y: baseGradient.height }
            PathLine { x: 0; y: baseGradient.height }
            PathLine { x: 0; y: 0 }
        }
    }

    // Halo radial qui s'éteint en transparence
    component Wash: Shape {
        id: wash

        property real cx: 0.5
        property real cy: 0.5
        property real reach: 0.5
        property color tint: "#ffffff"

        anchors.fill: parent

        ShapePath {
            strokeWidth: -1
            strokeColor: "transparent"

            fillGradient: RadialGradient {
                centerX: wash.width * wash.cx
                centerY: wash.height * wash.cy
                focalX: centerX
                focalY: centerY
                centerRadius: Math.max(wash.width, wash.height) * wash.reach

                GradientStop {
                    position: 0
                    color: wash.tint
                }

                GradientStop {
                    position: 1
                    color: Qt.rgba(wash.tint.r, wash.tint.g, wash.tint.b, 0)
                }
            }

            startX: 0
            startY: 0

            PathLine { x: wash.width; y: 0 }
            PathLine { x: wash.width; y: wash.height }
            PathLine { x: 0; y: wash.height }
            PathLine { x: 0; y: 0 }
        }
    }

    // Lilas, en haut à droite
    Wash {
        visible: !wallpaper.hasPreset || !!wallpaper.preset
        cx: 0.75
        cy: 0.15
        reach: wallpaper.preset ? 0.48 : 0.45
        tint: wallpaper.preset ? wallpaper.preset.halo : "#b9a2d9"
    }

    // Bleu, en bas à gauche
    Wash {
        visible: !wallpaper.hasPreset
        cx: 0.2
        cy: 0.8
        reach: 0.5
        tint: "#556caa"
    }

    // La vague : grande ellipse inclinée, lumineuse sur son bord
    Rectangle {
        // inset: 20% -15% -45% 20%
        x: parent.width * 0.20
        y: parent.height * 0.20
        width: parent.width * 0.95
        height: parent.height * 1.25

        radius: Math.min(width, height) * 0.48
        rotation: -25

        gradient: Gradient {
            GradientStop { position: 0; color: "#66a9a0d9" }
            GradientStop { position: 1; color: "#77171e47" }
        }

        // Lueur (box-shadow 0 0 100px #a5a4e655), proportionnelle
        // pour rester juste dans les aperçus
        Rectangle {
            readonly property real glow: wallpaper.width * 0.016

            anchors.fill: parent
            anchors.margins: -glow

            z: -1
            radius: parent.radius + glow

            color: "transparent"
            border.width: 2 * glow
            border.color: "#0ca5a4e6"
        }
    }

}
