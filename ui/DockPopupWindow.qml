import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

// Bulles ancrées au-dessus du dock (Contrôles, Calculatrice), avec la
// petite pointe vers le bouton, comme dans la maquette.
//
// Calque plein écran sur la couche "Overlay", affiché seulement quand
// une bulle est ouverte ; un clic en dehors la ferme.
Window {
    id: popupWindow

    required property var shell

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

    // Thème relayé (QuickSettings et ses cartes lisent Window.window)
    readonly property color accentColor: shell.accentColor
    readonly property color accentSecondaryColor: shell.accentSecondaryColor
    readonly property color borderColor: shell.borderColor
    readonly property color controlColor: shell.controlColor
    readonly property color hairlineColor: shell.hairlineColor
    readonly property color textColor: shell.textColor
    readonly property color mutedTextColor: shell.mutedTextColor
    readonly property color subtleTextColor: shell.subtleTextColor
    readonly property color strongGlassColor: shell.strongGlassColor
    readonly property string nashiPalette: shell.nashiPalette
    readonly property string themeMode: shell.themeMode
    readonly property string serifFamily: shell.serifFamily
    readonly property bool darkMode: shell.darkMode

    function cycleTheme() {
        shell.cycleTheme()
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

        color: shell.strongGlassColor

        border.color: shell.borderColor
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

        textColor: shell.textColor
        mutedColor: shell.mutedTextColor
        accentColor: shell.accentColor
        glassColor: shell.strongGlassColor
        borderColor: shell.borderColor
        hairlineColor: shell.hairlineColor
        dark: shell.darkMode

        MouseArea {
            anchors.fill: parent
            z: -1
        }
    }
}
