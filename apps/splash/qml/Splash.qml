import QtQuick
import NashiKit

// De la connexion jusqu'au bureau, en Calme (maquette design/calme/ecrans.html,
// « arrivée ») : Airi apparaît et sourit ; quand le bureau est prêt, elle
// descend et devient la petite lumière de la ligne d'intention, pendant que
// l'écran de repos apparaît derrière elle.
Item {
    id: splash

    // Le bureau est prêt : Airi descend et l'écran s'efface
    property bool leaving: false
    readonly property bool animated: !Theme.reduceMotion

    readonly property color bg: Theme.backgroundColor
    readonly property color ink: Theme.textColor
    readonly property color light: Theme.darkMode ? Theme.accentColor : Theme.accentTextColor

    // Où vit la lumière d'Airi : au début de la ligne, en bas (ui/AskBar.qml)
    readonly property real lineX: width / 2 - 280 + 9
    readonly property real lineY: height - 30 - 20

    property bool shown: false
    property bool smiling: true
    Component.onCompleted: shown = true
    Timer {
        interval: 1700
        running: true
        onTriggered: splash.smiling = false
    }

    Rectangle {
        anchors.fill: parent
        color: splash.bg
        opacity: splash.leaving ? 0 : 1
        Behavior on opacity {
            SequentialAnimation {
                PauseAnimation { duration: 400 }
                NumberAnimation { duration: 1100; easing.type: Easing.InOutSine }
            }
        }
    }

    // Le ciel de Calme Horizon : il s'efface avec le fond
    NSky {
        anchors.fill: parent
        still: !splash.animated
        light: !Theme.darkMode
        accent: splash.light
        opacity: splash.leaving ? 0 : 1
        Behavior on opacity { NumberAnimation { duration: splash.animated ? 1100 : 0; easing.type: Easing.InOutSine } }
    }

    NAiriLight {
        id: airi

        size: 72
        animated: splash.animated
        light: splash.light
        fruit: Theme.accentColor
        background: splash.bg
        mood: splash.smiling ? "happy" : "idle"

        x: (splash.leaving ? splash.lineX : splash.width / 2) - width / 2
        y: (splash.leaving ? splash.lineY : splash.height / 2) - height / 2
        scale: splash.leaving ? 0.1 : splash.shown ? 1 : 0.3
        opacity: splash.shown ? 1 : 0

        Behavior on x { NumberAnimation { duration: splash.animated ? 1400 : 0; easing.type: Easing.InOutCubic } }
        Behavior on y { NumberAnimation { duration: splash.animated ? 1400 : 0; easing.type: Easing.InOutCubic } }
        Behavior on scale { NumberAnimation { duration: splash.animated ? 1300 : 0; easing.type: Easing.InOutCubic } }
        Behavior on opacity { NumberAnimation { duration: 1000 } }
    }
}
