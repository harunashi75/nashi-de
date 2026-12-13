import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Airi, le petit robot de la maquette Nashi Vision 4 : posé à droite de la
// barre « Demande », dont il suit la largeur et le retrait. Il écoute quand
// on écrit, réfléchit quand une demande est en cours, se réjouit d'une
// action réussie, hoche la tête en musique et regarde autour d'elle quand il
// ne se passe rien. Un clic ouvre sa bulle, un appui long la câline.
// La surface garde sa taille ; seul le robot reçoit le pointeur.
Window {
    id: airiWindow

    required property var screenInfo
    // La barre « Demande » de cet écran (AskWindow.qml)
    required property var bar
    property int bottomOffset: 28
    // Airi vient de réussir quelque chose (voir Main.qml)
    property bool pleased: false
    // Nashi Core n'a pas pu faire ce qui était demandé
    property bool failed: false
    // Un panneau passager (Pulse, notifications) couvre le bureau
    property bool overlaid: false

    signal clicked()
    signal petted()
    // La marge sous le robot, pour que la bulle se pose au-dessus
    readonly property int baseMargin: narrow ? 100 : Math.max(0, bottomOffset - 11)

    readonly property real screenWidth: screenInfo ? screenInfo.width : 1280
    // Pas la place à droite de la barre : le robot passe au-dessus, au bord
    readonly property bool narrow: (screenWidth - bar.barWidth) / 2 - 10 < 108 + 12
    // Petite quand des fenêtres sont ouvertes, comme la barre
    readonly property int idleSize: bar.windowed && !bar.opened ? 65 : 88
    readonly property int robotSize: trick !== "" ? 150 : hover.hovered || mood === "happy" ? 108 : idleSize
    // Plus haute le temps d'un tour : elle saute et lance des confettis
    readonly property int surface: trick !== "" ? 260 : 120

    // Le tour en cours (NAiri.trick)
    property string trick: ""

    function perform(name) {
        if (!shown)
            return
        trick = ""
        trick = name
        trickTimer.interval = name === "party" ? 7000 : name === "dance" ? 6000
            : name === "sleep" ? 5000 : name === "spin" ? 2100 : 3000
        trickTimer.restart()
    }

    Timer {
        id: trickTimer

        onTriggered: airiWindow.trick = ""
    }

    readonly property string mood: failed ? "error"
        : pleased ? "happy"
        : bar.searching ? "thinking"
        : bar.opened ? "listening" : "idle"

    readonly property bool shown: ThemeManager.airiAvatar && !Theme.calmInterface
        && !overlaid && bar.reveal > 0

    visible: shown
    // Pleine largeur, pour que le robot suive la barre par son propre x
    // (changer la marge d'une surface layer-shell à chaque image n'est pas fiable)
    width: screenWidth
    height: surface
    title: "Nashi Airi"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint

    LayerShell.Window.scope: "airi"
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.anchors: LayerShell.Window.AnchorBottom | LayerShell.Window.AnchorLeft
        | LayerShell.Window.AnchorRight
    // -1 : ignore la zone réservée par la barre (sinon Airi monte quand elle est active)
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone
    LayerShell.Window.margins.bottom: baseMargin

    // À droite de la barre (qui est centrée), ou au bord de l'écran si étroit
    readonly property real robotX: narrow
        ? Math.max(0, width - 12 - robotSize)
        : Math.min(Math.max(0, width - robotSize), Math.round((width + bar.barWidth) / 2) + 10)

    readonly property rect inputRect: Qt.rect(robotX, height - robotSize, robotSize, robotSize)
    onInputRectChanged: WindowMask.setInputRect(airiWindow, inputRect)
    onVisibleChanged: if (visible) WindowMask.setInputRect(airiWindow, inputRect)

    NAiri {
        id: robot

        x: airiWindow.robotX
        y: parent.height - height
        width: airiWindow.robotSize
        opacity: airiWindow.bar.reveal
        mood: airiWindow.mood
        animated: !Theme.reduceMotion
        dancing: !!MediaControl.player.playing
        loved: loveTimer.running
        trick: airiWindow.trick

        Behavior on width {
            enabled: !Theme.reduceMotion
            NumberAnimation { duration: 350; easing.type: Easing.OutCubic }
        }
    }

    // Les confettis de la fête
    Repeater {
        model: airiWindow.trick === "party" && !Theme.reduceMotion ? 46 : 0

        Rectangle {
            id: confetti

            required property int index
            readonly property real start: airiWindow.robotX + airiWindow.robotSize / 2 - 130 + Math.random() * 260
            property real fall: 0

            x: start + Math.sin(fall * 9 + index) * 14
            y: -20 + fall * (airiWindow.height + 20)
            width: 7
            height: 11
            radius: 2
            rotation: fall * 720 + index * 37
            color: ["#c5b5ff", "#a8e6c4", "#ffb5c7", "#a9d4ff", "#f6d08b"][index % 5]

            SequentialAnimation on fall {
                loops: Animation.Infinite
                PauseAnimation { duration: (confetti.index * 137) % 1500 }
                NumberAnimation { from: 0; to: 1; duration: 1400 + (confetti.index * 53) % 900 }
            }
        }
    }

    HoverHandler {
        id: hover

        cursorShape: Qt.PointingHandCursor
    }

    TapHandler {
        onTapped: airiWindow.clicked()
        onLongPressed: {
            loveTimer.restart()
            airiWindow.petted()
        }
    }

    Timer {
        id: loveTimer

        interval: 2000
    }

    // Désœuvrée, elle jette un œil ici ou là
    Timer {
        interval: 7000
        running: airiWindow.visible && airiWindow.mood === "idle" && !hover.hovered && !Theme.reduceMotion
        repeat: true
        onTriggered: {
            robot.lookX = Math.random() * 2 - 1
            robot.lookY = Math.random() - 0.5
            glanceTimer.restart()
            interval = 5000 + Math.random() * 9000
        }
    }

    Timer {
        id: glanceTimer

        interval: 1200
        onTriggered: {
            robot.lookX = 0
            robot.lookY = 0
        }
    }
}
