import QtQuick
import NashiUI
import NashiKit

// Fond du bureau : Nashi Flow, l'univers animé, ou l'image choisie dans
// Réglages, posée par-dessus en fondu.
Item {
    id: desktopAtmosphere

    readonly property bool imageWallpaper: !Theme.flowWallpaper

    // Coin haut gauche de l'écran, en coordonnées globales
    property real originX: 0
    property real originY: 0

    // Une fenêtre du bureau courant occupe presque tout cet écran
    readonly property bool covered: {
        const desktop = WorkspaceControl.desktopIds[WorkspaceControl.currentIndex]
        return TaskManager.windows.some(window => {
            const centerX = window.x + window.width / 2 - originX
            const centerY = window.y + window.height / 2 - originY
            return !window.minimized
                && (!desktop || window.desktops.length === 0 || window.desktops.includes(desktop))
                && centerX >= 0 && centerX < width && centerY >= 0 && centerY < height
                && window.width >= width * 0.98 && window.height >= height * 0.8
        })
    }

    // Fond fixe : sous une image absente, et en rendu logiciel
    NWallpaper {
        anchors.fill: parent

        light: Theme.flowLight
    }

    // Nashi Flow, par-dessus le fond fixe qui sert de secours
    Loader {
        anchors.fill: parent

        active: Theme.flowWallpaper
        source: "wallpaper/FlowWallpaper.qml"

        onLoaded: item.covered = Qt.binding(() => desktopAtmosphere.covered)
    }

    // ------------------------------------------------------------
    // Fond choisi par l'utilisateur
    // ------------------------------------------------------------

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
