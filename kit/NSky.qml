import QtQuick

// Le ciel de Calme Horizon, pour les écrans qui ne voient que QtQuick : le
// verrouillage (chargé par KScreenLocker), la connexion, le démarrage et
// l'installateur. Des étoiles qui scintillent, une étoile filante de temps en
// temps, et un trait d'horizon près du bas. Maquette :
// design/calme-horizon/ecrans.html. Le bureau a sa version en C++ (Sky).
//
// Chaque étoile et la comète sont des animations de QtQuick : elles suivent
// la cadence de l'écran. `running` faux ou `still` vrai les figent.
Item {
    id: sky

    // Le ciel vit
    property bool running: true
    // Animations coupées : étoiles fixes, jamais de comète
    property bool still: false
    // Fond clair : étoiles d'encre violette, plus discrètes
    property bool light: false
    property color accent: "#e3c27e"
    // Le trait d'horizon (à 11 % du bas)
    property bool horizon: true

    readonly property color ink: light ? "#3c326e" : "#ecebe8"
    readonly property real strength: light ? 0.55 : 1
    readonly property bool moving: running && !still

    clip: true
    enabled: false

    Repeater {
        model: Math.round(sky.width * sky.height / 9000)

        Rectangle {
            id: star

            readonly property real base: 0.25 + Math.random() * 0.55
            readonly property real radius2: 0.4 + Math.random() * 0.9
            // Une respiration de quatre à seize secondes
            readonly property int half: 2000 + Math.random() * 6000

            x: Math.random() * sky.width
            y: Math.pow(Math.random(), 1.25) * sky.height * 0.9
            width: radius2 * 2
            height: width
            radius: width / 2
            color: sky.ink
            opacity: base * sky.strength

            SequentialAnimation on opacity {
                running: sky.moving
                loops: Animation.Infinite
                NumberAnimation {
                    from: star.base * sky.strength; to: star.base * 0.1 * sky.strength
                    duration: star.half; easing.type: Easing.InOutSine
                }
                NumberAnimation {
                    from: star.base * 0.1 * sky.strength; to: star.base * sky.strength
                    duration: star.half; easing.type: Easing.InOutSine
                }
            }
        }
    }

    // L'étoile filante : un trait qui s'efface derrière une tête
    Item {
        id: comet

        property real progress: 0
        property real startX: 0
        property real startY: 0
        property real dx: 0
        property real dy: 0
        property real length: 150

        x: startX + dx * progress
        y: startY + dy * progress
        rotation: Math.atan2(dy, dx) * 180 / Math.PI
        visible: progress > 0 && progress < 1
        opacity: Math.sin(Math.PI * progress) * sky.strength

        Rectangle {
            x: -comet.length
            y: -0.8
            width: comet.length
            height: 1.6
            radius: 0.8
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0; color: Qt.alpha(sky.accent, 0) }
                GradientStop { position: 0.7; color: Qt.alpha(sky.accent, 0.45) }
                GradientStop { position: 1; color: sky.light ? Qt.darker(sky.accent, 2) : "#ffffff" }
            }
        }
        Rectangle {
            x: -1.6
            y: -1.6
            width: 3.2
            height: 3.2
            radius: 1.6
            color: sky.light ? Qt.darker(sky.accent, 2) : "#ffffff"
        }

        NumberAnimation {
            id: flight

            target: comet
            property: "progress"
            from: 0
            to: 1
        }
    }

    Timer {
        id: nextComet

        interval: 1500
        running: sky.moving && sky.width > 0
        repeat: true
        onTriggered: {
            interval = 5000 + Math.random() * 7000
            if (flight.running)
                return
            const angle = 0.35 + Math.random() * 0.25
            const speed = 0.55 + Math.random() * 0.35
            const life = 1100 + Math.random() * 600
            comet.startX = sky.width * (0.1 + Math.random() * 0.85)
            comet.startY = Math.random() * sky.height * 0.35
            comet.dx = -Math.cos(angle) * speed * life
            comet.dy = Math.sin(angle) * speed * life
            comet.length = 110 + Math.random() * 90
            flight.duration = life
            flight.restart()
        }
    }

    Rectangle {
        visible: sky.horizon
        x: sky.width * 0.08
        width: sky.width * 0.84
        y: sky.height * 0.89
        height: 1
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: Qt.alpha(sky.accent, 0) }
            GradientStop { position: 0.5; color: Qt.alpha(sky.accent, 0.5) }
            GradientStop { position: 1; color: Qt.alpha(sky.accent, 0) }
        }
    }
}
