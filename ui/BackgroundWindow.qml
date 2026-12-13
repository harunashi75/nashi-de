import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Calme, sur un écran secondaire : le même fond, sans rien dessus. L'heure
// et la ligne d'intention restent sur l'écran principal.
Window {
    id: background

    required property var screenInfo

    visible: true
    title: "Nashi Background"
    color: Calme.bg
    flags: Qt.Window | Qt.FramelessWindowHint
    width: screenInfo ? screenInfo.width : 800
    height: screenInfo ? screenInfo.height : 600

    LayerShell.Window.scope: "desktop"
    LayerShell.Window.layer: LayerShell.Window.LayerBackground
    LayerShell.Window.anchors:
        LayerShell.Window.AnchorTop
        | LayerShell.Window.AnchorBottom
        | LayerShell.Window.AnchorLeft
        | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone

    RestScreen {
        anchors.fill: parent
        showContent: false
        screenName: background.screenInfo ? background.screenInfo.name : ""
    }
}
