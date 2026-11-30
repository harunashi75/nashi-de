import QtQuick
import QtQuick.Shapes
import NashiUI
import NashiKit

// Fond du bureau. Par défaut (Theme.wallpaper vide) : un fond uni très
// doux et quatre lavis radiaux (sakura, lilas, pêche, halo central),
// qui suivent le mode clair / sombre du thème. Sinon, la couleur unie
// ("color:#rrggbb") ou l'image choisie dans Réglages > Fond d'écran,
// posée par-dessus en fondu.
Item {
    id: desktopAtmosphere

    readonly property bool solidWallpaper:
        Theme.wallpaper.startsWith("color:")

    readonly property bool imageWallpaper:
        Theme.wallpaper !== "" && !solidWallpaper

    // Base : un fond uni très doux, sur lequel on pose des lavis.
    Rectangle {
        anchors.fill: parent

        color: Theme.darkMode ? "#1a1421" : "#f6eaf3"

        Behavior on color {
            ColorAnimation {
                duration: Theme.motionSlow
            }
        }
    }

    // Lavis radiaux (même recette que le fond d'Airi Mini).
    component Wash: Shape {
        id: wash

        property real cx: 0.5
        property real cy: 0.5
        property real reach: 0.6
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
                centerRadius: wash.width * wash.reach

                GradientStop {
                    position: 0
                    color: wash.tint
                }

                GradientStop {
                    position: 1
                    color: Qt.rgba(
                        wash.tint.r, wash.tint.g, wash.tint.b, 0
                    )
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

    // Rose sakura, en haut à gauche
    Wash {
        cx: 0.06
        cy: 0.05
        reach: 0.62
        tint: Theme.darkMode
            ? Qt.rgba(120 / 255, 52 / 255, 96 / 255, 0.55)
            : Qt.rgba(247 / 255, 205 / 255, 226 / 255, 0.95)
    }

    // Lilas, en bas à droite
    Wash {
        cx: 0.95
        cy: 0.95
        reach: 0.58
        tint: Theme.darkMode
            ? Qt.rgba(70 / 255, 56 / 255, 130 / 255, 0.55)
            : Qt.rgba(214 / 255, 204 / 255, 244 / 255, 0.95)
    }

    // Pêche, très léger, en haut à droite
    Wash {
        cx: 0.88
        cy: 0.1
        reach: 0.36
        tint: Theme.darkMode
            ? Qt.rgba(140 / 255, 70 / 255, 80 / 255, 0.22)
            : Qt.rgba(253 / 255, 224 / 255, 214 / 255, 0.75)
    }

    // Halo central, pour que le milieu respire
    Wash {
        cx: 0.5
        cy: 0.42
        reach: 0.42
        tint: Theme.darkMode
            ? Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.03)
            : Qt.rgba(255 / 255, 255 / 255, 255 / 255, 0.45)
    }

    // ------------------------------------------------------------
    // Fond choisi par l'utilisateur
    // ------------------------------------------------------------

    Rectangle {
        anchors.fill: parent

        visible: opacity > 0
        opacity: desktopAtmosphere.solidWallpaper ? 1 : 0
        color: desktopAtmosphere.solidWallpaper
            ? Theme.wallpaper.substring(6)
            : "transparent"

        Behavior on opacity {
            NumberAnimation {
                duration: Theme.motionSlow
            }
        }
    }

    Image {
        id: wallpaperImage

        anchors.fill: parent

        // Image absente ou illisible : le fond Nashi reste visible
        visible: opacity > 0
        opacity: desktopAtmosphere.imageWallpaper && status === Image.Ready ? 1 : 0

        source: desktopAtmosphere.imageWallpaper
            ? "file://" + Theme.wallpaper
            : ""

        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        cache: false

        // Décode à la taille de l'écran, pas à celle du fichier
        sourceSize.width: width
        sourceSize.height: height

        Behavior on opacity {
            NumberAnimation {
                duration: Theme.motionSlow
            }
        }
    }
}
