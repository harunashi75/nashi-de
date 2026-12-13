import QtQuick
import QtQuick.Controls

// Menu, en Calme (design/calme/apps.html, clic droit) : du papier posé
// près du pointeur, quelques mots, pas de séparateurs ni d'icônes.
Menu {
    id: menu

    padding: WindowMetrics.MenuPadding
    leftPadding: 16
    rightPadding: 16
    delegate: NMenuItem {}

    enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.motionFast } }
    exit: Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Theme.motionFast } }

    background: Rectangle {
        implicitWidth: WindowMetrics.MenuWidth
        radius: Theme.radiusMenu
        color: Theme.panelColor
        border.color: Theme.lineColor
    }
}
