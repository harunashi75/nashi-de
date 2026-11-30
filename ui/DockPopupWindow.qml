import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Bulles ancrées au-dessus du dock (Contrôles, Calculatrice), avec la
// petite pointe vers le bouton, comme dans la maquette.
//
// Calque plein écran sur la couche "Overlay", affiché seulement quand
// une bulle est ouverte ; un clic en dehors la ferme.
Window {
    id: popupWindow

    // "" (fermé) | "control" | "calc"
    property string mode: ""

    // Abscisse (écran) du centre du bouton qui a ouvert la bulle
    property real anchorX: 0

    // Distance entre le bas de l'écran et le bas de la bulle
    property int bottomOffset: 108

    function openAt(newMode, x) {
        if (mode === newMode) {
            mode = ""
            return
        }

        anchorX = x
        mode = newMode
    }

    function close() {
        mode = ""
    }

    visible: mode !== ""
    title: "Nashi Dock Popup"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    LayerShell.Window.scope: "nashi-dock-popup"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors:
        LayerShell.Window.AnchorTop
        | LayerShell.Window.AnchorBottom
        | LayerShell.Window.AnchorLeft
        | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityNone

    // Clic en dehors : ferme
    MouseArea {
        anchors.fill: parent

        onClicked: popupWindow.close()
    }

    // Bulle active (taille connue pour placer la pointe)
    readonly property Item bubble:
        mode === "calc" ? calculator : controlCenter

    readonly property real bubbleX: Math.max(
        12,
        Math.min(
            width - bubble.width - 12,
            anchorX - bubble.width / 2
        )
    )

    // Pointe vers le bouton
    Rectangle {
        id: arrow

        visible: popupWindow.mode !== ""

        width: 18
        height: 18

        rotation: 45

        x: popupWindow.anchorX - width / 2
        y: popupWindow.height - popupWindow.bottomOffset - 9

        color: Theme.strongGlassColor

        border.color: Theme.borderColor
        border.width: 1
    }

    QuickSettings {
        id: controlCenter

        visible: popupWindow.mode === "control"

        x: popupWindow.bubbleX
        y: popupWindow.height - popupWindow.bottomOffset - height

        // Les clics dans la bulle ne ferment pas
        MouseArea {
            anchors.fill: parent
            z: -1
        }
    }

    CalculatorPopup {
        id: calculator

        visible: popupWindow.mode === "calc"

        x: popupWindow.bubbleX
        y: popupWindow.height - popupWindow.bottomOffset - height

        textColor: Theme.textColor
        mutedColor: Theme.mutedTextColor
        accentColor: Theme.accentColor
        glassColor: Theme.strongGlassColor
        borderColor: Theme.borderColor
        hairlineColor: Theme.hairlineColor
        dark: Theme.darkMode

        MouseArea {
            anchors.fill: parent
            z: -1
        }
    }
}
