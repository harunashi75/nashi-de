pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes
import NashiUI
import NashiKit

// Airi : la poire du logo, éclairée, et deux yeux (Calme Horizon). Elle flotte, cligne,
// suit le pointeur et regarde la ligne quand on écrit ; elle grossit à l'écoute,
// son halo se réchauffe quand quelque chose attend, s'éteint un instant quand une demande
// échoue
Item {
    id: airi

    // La ligne où elle vit, centrée au bas de l'écran, et ce qui la survole
    required property Item line
    property int bottomOffset: 0
    property bool hovered: false
    property point pointer: Qt.point(0, 0)

    property bool awake: true
    property bool writing: false
    property int unread: 0
    property bool pleased: false
    property bool failed: false

    readonly property bool warmNow: unread > 0
    readonly property color tone: warmNow ? Calme.warm : Calme.light
    // Le fruit garde l'accent vif, aussi sur un fond clair et quand le halo change
    readonly property color fruit: Theme.accentColor
    // Regard, de -2 à 2 px : le pointeur (sur la ligne, ou sur le fond du
    // bureau), la ligne quand on écrit. « screenCenter » : elle, sur l'écran
    readonly property point screenCenter: Qt.point(
        (Screen.width - line.width) / 2 + x + width / 2,
        Screen.height - bottomOffset - line.height / 2)
    readonly property real lookX: writing ? 2
        : hovered ? clampLook(pointer.x - (x + width / 2))
        : Calme.pointerKnown ? clampLook(Calme.pointer.x - screenCenter.x) : 0
    readonly property real lookY: writing ? 1
        : hovered ? clampLook(pointer.y - (y + height / 2))
        : Calme.pointerKnown ? clampLook(Calme.pointer.y - screenCenter.y) : 0
    function clampLook(d) { return Math.max(-2, Math.min(2, d / 120)) }
    property bool blinking: false
    // La dérive, de 1 à -2 px et retour en 5,5 s. Un minuteur et non une
    // animation : elle ne finit jamais, et redessinerait la barre à la
    // cadence de l'écran (144 fois par seconde) pour moins de 2 px/s
    property real driftTime: 0
    readonly property real drift: -0.5 + 1.5 * Math.cos(driftTime * 2 * Math.PI / 5500)

    width: 20
    height: 20
    scale: writing ? 1.6 : pleased ? 1.4 : 1
    opacity: failed ? 0.15 : 1
    Behavior on scale { NumberAnimation { duration: Calme.normal; easing.type: Easing.OutCubic } }
    Behavior on opacity { NumberAnimation { duration: Calme.normal } }

    Accessible.role: Accessible.Indicator
    Accessible.name: unread > 0
        ? qsTr("Airi : %n notification(s) en attente", "", unread) : qsTr("Airi")

    Timer {
        interval: 80
        running: !Theme.reduceMotion && airi.awake
        repeat: true
        onTriggered: airi.driftTime = (airi.driftTime + interval) % 5500
    }
    Timer {
        interval: 4300
        running: !Theme.reduceMotion && airi.awake
        repeat: true
        onTriggered: {
            airi.blinking = true
            unblink.restart()
        }
    }
    Timer {
        id: unblink
        interval: 140
        onTriggered: airi.blinking = false
    }

    // Le halo : une lueur qui s'estompe (le box-shadow flou de la maquette)
    Shape {
        id: halo

        readonly property real reach: 30
        anchors.centerIn: parent
        width: reach * 2
        height: reach * 2
        preferredRendererType: Shape.CurveRenderer
        z: -1

        ShapePath {
            strokeWidth: -1
            fillGradient: RadialGradient {
                centerX: halo.reach
                centerY: halo.reach
                centerRadius: halo.reach
                focalX: halo.reach
                focalY: halo.reach
                GradientStop { position: 0; color: Qt.alpha(airi.tone, airi.warmNow ? 0.7 : 0.55) }
                GradientStop { position: 0.34; color: Qt.alpha(airi.tone, airi.warmNow ? 0.55 : 0.4) }
                GradientStop { position: 0.62; color: Qt.alpha(airi.tone, airi.warmNow ? 0.2 : 0.12) }
                GradientStop { position: 1; color: Qt.alpha(airi.tone, 0) }
            }
            PathAngleArc {
                centerX: halo.reach
                centerY: halo.reach
                radiusX: halo.reach
                radiusY: halo.reach
                sweepAngle: 360
            }
        }
    }

    NPear {
        size: 24
        // Le milieu du fruit au milieu d'Airi : la feuille dépasse en haut
        x: (airi.width - size) / 2
        y: airi.height / 2 - middle
        eyes: false
        onLight: !Calme.dark
        fruit: airi.fruit
    }

    Repeater {
        model: 2

        Rectangle {
            required property int index

            x: (index === 0 ? 6 : 11.5) + airi.lookX
            y: 6 + airi.lookY + (airi.blinking ? 2 : 0)
            width: 2.5
            height: airi.blinking ? 1.5 : 6
            radius: 1.25
            color: "#1b1a1d"
            Behavior on x { NumberAnimation { duration: 250 } }
            Behavior on y { NumberAnimation { duration: 250 } }
            Behavior on height { NumberAnimation { duration: 100 } }
        }
    }
}
