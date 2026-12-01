import QtQuick
import NashiUI
import NashiKit

// Fond du bureau. Par défaut (Theme.wallpaper vide) : NWallpaper, le
// fond de la maquette Nashi DE 1.1. Sinon, la couleur unie
// ("color:#rrggbb") ou l'image choisie dans Réglages > Fond d'écran,
// posée par-dessus en fondu.
Item {
    id: desktopAtmosphere

    readonly property bool solidWallpaper:
        Theme.wallpaper.startsWith("color:")

    readonly property bool imageWallpaper:
        Theme.wallpaper !== "" && !solidWallpaper

    // Fond par défaut, partagé avec l'aperçu de Réglages
    NWallpaper {
        anchors.fill: parent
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
