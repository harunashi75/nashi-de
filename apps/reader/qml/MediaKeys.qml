pragma ComponentBehavior: Bound

import QtQml
import QtQuick
import QtQuick.Window

// Le clavier du lecteur
Item {
    id: keys

    // La fenêtre (FilmWindow.qml) : l'état et les actions du lecteur
    required property var host
    // Un choix de fichier ou d'adresse est ouvert, ou le menu : tout se tait
    property bool dialogOpen: false
    property bool menuOpen: false
    // On écrit dans un champ : les lettres se taisent
    property bool typing: false
    readonly property bool quiet: menuOpen || typing

    component Key: Shortcut {
        enabled: !keys.dialogOpen && !keys.quiet
    }

    Shortcut { sequences: [StandardKey.Open]; enabled: !keys.dialogOpen; onActivated: keys.host.openDialog() }
    Shortcut { sequence: "Ctrl+U"; enabled: !keys.dialogOpen; onActivated: keys.host.openAddressDialog() }
    Shortcut { sequences: [StandardKey.Quit, StandardKey.Close]; onActivated: keys.host.close() }
    Key { sequence: "Space"; onActivated: keys.host.togglePlay() }
    Key { sequence: "S"; onActivated: keys.host.stopPlayback() }
    Key { sequence: "Left"; onActivated: keys.host.jump(-5000) }
    Key { sequence: "Right"; onActivated: keys.host.jump(5000) }
    Key { sequence: "Shift+Left"; onActivated: keys.host.jump(-1000) }
    Key { sequence: "Shift+Right"; onActivated: keys.host.jump(1000) }
    Key { sequence: "Ctrl+Left"; onActivated: keys.host.jump(-30000) }
    Key { sequence: "Ctrl+Right"; onActivated: keys.host.jump(30000) }
    Key { sequence: "Up"; onActivated: keys.host.setVolume(keys.host.volume + 0.05) }
    Key { sequence: "Down"; onActivated: keys.host.setVolume(keys.host.volume - 0.05) }
    Key { sequence: "M"; onActivated: keys.host.toggleMute() }
    Key { sequence: "N"; onActivated: keys.host.skip(1) }
    Key { sequence: "P"; onActivated: keys.host.skip(-1) }
    Key { sequence: "]"; onActivated: keys.host.stepSpeed(1) }
    Key { sequence: "["; onActivated: keys.host.stepSpeed(-1) }
    Key { sequence: "="; onActivated: keys.host.setSpeed(1) }
    Key { sequence: "V"; onActivated: keys.host.tracks.cycleSubtitles() }
    Key { sequence: "B"; onActivated: keys.host.tracks.cycleAudio() }
    Key { sequence: "G"; onActivated: keys.host.tracks.shiftSubtitles(-100) }
    Key { sequence: "H"; onActivated: keys.host.tracks.shiftSubtitles(100) }
    Key { sequence: "A"; onActivated: keys.host.cycleFit() }
    Key { sequence: "L"; onActivated: keys.host.cycleLoop() }
    Key { sequence: "R"; onActivated: keys.host.cycleRepeat() }
    Key { sequence: "Ctrl+R"; onActivated: keys.host.setRotation((keys.host.videoRotation + 90) % 360) }
    Key { sequence: "Ctrl+L"; onActivated: keys.host.togglePanel("playlist") }
    Key { sequence: "I"; onActivated: keys.host.togglePanel("video") }
    Key { sequences: ["F", "F11"]; onActivated: keys.host.toggleFullScreen() }
    Key {
        sequence: "Escape"
        enabled: !keys.dialogOpen && !keys.menuOpen && (keys.host.fullScreen || keys.host.panelOpen)
        onActivated: {
            if (keys.host.panelOpen)
                keys.host.panelOpen = false
            else
                keys.host.showNormal()
        }
    }
    // Chiffres : saut à 0 %, 10 % … 90 % de la durée
    Instantiator {
        model: 10

        delegate: Key {
            required property int index

            sequence: String(index)
            onActivated: keys.host.seekTo(keys.host.duration * index / 10)
        }
    }
}
