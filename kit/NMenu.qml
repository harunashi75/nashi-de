import QtQuick
import QtQuick.Controls

// Menu Nashi (maquette : .app-menu)
Menu {
    padding: WindowMetrics.MenuPadding
    delegate: NMenuItem {}

    background: Rectangle {
        implicitWidth: WindowMetrics.MenuWidth
        radius: Theme.radiusMenu
        color: Theme.panelColor
        border.color: Theme.withAlpha(Theme.textColor, 0.12)
    }
}
