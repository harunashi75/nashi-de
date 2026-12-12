import QtQuick
import QtQuick.Shapes
import NashiKit

// De la connexion jusqu'au bureau : la même scène que l'écran de démarrage
// (data/plymouth), Airi qui réfléchit au centre de son souffle
Rectangle {
    id: splash

    // Le bureau est prêt : on s'efface
    property bool leaving: false
    readonly property bool animated: !Theme.reduceMotion
    readonly property real unit: Math.max(0.7, Math.min(2, height / 900))

    color: "#06070f"
    opacity: leaving ? 0 : 1
    Behavior on opacity {
        NumberAnimation { duration: 600; easing.type: Easing.InOutSine }
    }

    // La nuit bleue derrière l'anneau
    Shape {
        anchors.fill: parent
        ShapePath {
            strokeWidth: -1
            fillGradient: RadialGradient {
                centerX: splash.width / 2
                centerY: splash.height * 0.43
                focalX: centerX
                focalY: centerY
                centerRadius: splash.height * 0.8
                GradientStop { position: 0; color: "#0f1236" }
                GradientStop { position: 1; color: "#06070f" }
            }
            PathRectangle { width: splash.width; height: splash.height }
        }
    }

    Row {
        x: Math.max(20, splash.width * 0.045)
        y: 28
        spacing: 12

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 8
            height: 8
            radius: 4
            color: Theme.accentColor
        }
        Text {
            text: "NASHI"
            color: "#9c98b3"
            font { family: "Ubuntu"; pixelSize: 13; letterSpacing: 4.5 }
        }
    }

    Item {
        x: splash.width / 2
        y: splash.height * 0.43

        AiriEnergy {
            width: 520 * splash.unit
            height: width
            anchors.centerIn: parent

            NumberAnimation on time {
                running: splash.animated
                from: 0; to: 1
                duration: 3840
                loops: Animation.Infinite
            }
            NumberAnimation on turn {
                running: splash.animated
                from: 0; to: 1
                duration: 8400
                loops: Animation.Infinite
            }
        }

        NAiri {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: -4 * splash.unit
            width: 220 * splash.unit
            mood: "thinking"
            animated: splash.animated
        }
    }

    // La barre « Demande », où un trait de lumière va et vient
    Rectangle {
        x: (splash.width - width) / 2
        y: splash.height - 100 - height / 2
        width: 380
        height: 56
        radius: 28
        color: "#d914121e"
        border.color: "#2a2638"

        Rectangle {
            x: 24
            anchors.verticalCenter: parent.verticalCenter
            width: 8
            height: 8
            radius: 4
            color: Theme.accentColor
        }
        Rectangle {
            id: track

            x: 56
            anchors.verticalCenter: parent.verticalCenter
            width: 296
            height: 4
            radius: 2
            color: "#2a2638"

            Rectangle {
                width: 80
                height: 4
                radius: 2
                color: Theme.accentColor

                SequentialAnimation on x {
                    running: splash.animated
                    loops: Animation.Infinite
                    NumberAnimation { from: 0; to: 216; duration: 1100; easing.type: Easing.InOutSine }
                    NumberAnimation { from: 216; to: 0; duration: 1100; easing.type: Easing.InOutSine }
                }
            }
        }
    }
}
