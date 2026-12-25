import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// La bande du bas de l'écran, de chaque côté des points : l'heure et ce qui
// mérite d'être dit (CornerNotes). Une fenêtre maximisée laisse déjà cette
// bande libre. Le pointeur la traverse. Au repos elle est vide : l'écran de
// repos dit déjà tout cela.
Window {
    id: window

    required property var screenInfo
    // La ligne (AskWindow) : elle sait où sont les fenêtres
    required property var line
    property alias offline: notes.offline

    readonly property int strip: line.dotsStrip

    function tell(text) {
        notes.tell(text)
    }

    function under(left, wide) {
        return screenInfo !== null && line.windowOver(screenInfo.virtualX + left,
            screenInfo.virtualY + screenInfo.height - strip, wide, strip)
    }

    visible: true
    title: "Nashi Corners"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowTransparentForInput
    // Un peu plus haute que la bande : un grand texte n'est pas coupé
    height: strip + 8

    // Pas « dock » : le script KWin donne le clavier au seul « dock », la ligne
    LayerShell.Window.scope: "nashi-corners"
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.anchors: LayerShell.Window.AnchorBottom
        | LayerShell.Window.AnchorLeft | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone

    // Jusqu'à la minute suivante ; dix secondes au plus, pour un réveil après
    // une veille ou une heure changée à la main
    Timer {
        id: clock
        interval: 1000
        running: window.line.windowed
        repeat: true
        triggeredOnStart: true
        onTriggered: {
            notes.now = new Date()
            interval = Math.min(10000, 60050 - Date.now() % 60000)
        }
    }

    CornerNotes {
        id: notes

        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: window.strip
        opacity: window.line.windowed ? 1 : 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: Calme.normal } }

        room: Math.max(160, (window.width - window.line.width) / 2 - 32)
        batteryAvailable: PowerControl.batteryAvailable
        batteryPercent: PowerControl.batteryPercent
        batteryCharging: PowerControl.batteryCharging
        memoryPaused: Memory.paused
        leftUnder: window.under(0, leftWidth)
        rightUnder: window.under(window.width - rightWidth, rightWidth)
    }
}
