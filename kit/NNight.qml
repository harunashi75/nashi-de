import QtQuick
import QtQuick.Shapes

// Fond « nuit » de Nashi Vision, pour la connexion et le verrouillage : bleu
// nuit et aura lavande au centre. Une image choisie dans les réglages le
// remplace, assombrie pour que le texte reste lisible. Ne lit aucun réglage.
Rectangle {
    id: night

    property url image: ""

    color: "#08070d"

    Shape {
        anchors.fill: parent
        visible: !picture.visible

        ShapePath {
            strokeWidth: -1
            fillGradient: RadialGradient {
                centerX: night.width / 2
                centerY: night.height / 2
                focalX: centerX
                focalY: centerY
                centerRadius: Math.max(1, 0.55 * Math.hypot(night.width, night.height) / 2)
                GradientStop { position: 0; color: "#1f8c74ff" }
                GradientStop { position: 1; color: "#008c74ff" }
            }
            PathRectangle { width: night.width; height: night.height }
        }
    }

    Image {
        id: picture
        anchors.fill: parent
        source: night.image
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        visible: status === Image.Ready
    }
    Rectangle {
        anchors.fill: parent
        visible: picture.visible
        color: "#8c08070d"
    }
}
