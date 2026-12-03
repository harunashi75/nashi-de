import QtQuick
import QtQuick.Controls

// Menu Nashi (maquette : .app-menu)
Menu {
    padding: 8
    delegate: NMenuItem {}

    background: Rectangle {
        implicitWidth: 240
        radius: Theme.radiusMenu
        color: Theme.panelColor
        border.color: Theme.borderColor
    }
}
