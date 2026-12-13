import QtQuick
import QtQuick.Shapes
import NashiUI
import NashiKit

// Un astre de l'accueil : une bille éclairée posée à (x, y), son titre et son
// détail à gauche, à droite ou dessous. Il grandit sous le curseur.
Item {
    id: planet

    property color tone: "#c5b5ff"
    property real radius: 20
    property string title: ""
    property string detail: ""
    // Montré à la place du détail sous le curseur
    property string hint: ""
    property string side: "below" // "left", "right" ou "below"
    property color ink: "#f3f0ff"
    property color soft: "#b7b2cc"

    readonly property bool over: ballZone.containsMouse || captionZone.containsMouse || activeFocus

    signal clicked()

    function alpha(color, a) {
        return Qt.rgba(color.r, color.g, color.b, a)
    }

    width: 0
    height: 0

    activeFocusOnTab: visible
    Accessible.role: Accessible.Button
    Accessible.name: [title, detail].filter(text => text !== "").join(", ") || hint
    Accessible.onPressAction: planet.clicked()
    Keys.onSpacePressed: clicked()
    Keys.onReturnPressed: clicked()
    Keys.onEnterPressed: clicked()

    Item {
        id: ball

        scale: planet.over ? 1.18 : 1
        Behavior on scale { NumberAnimation { duration: Theme.motionSlow; easing.type: Easing.OutCubic } }

        Shape {
            id: glow
            x: -width / 2
            y: -height / 2
            width: planet.radius * 6
            height: width
            ShapePath {
                strokeWidth: -1
                fillGradient: RadialGradient {
                    centerX: glow.width / 2
                    centerY: centerX
                    focalX: centerX
                    focalY: centerY
                    centerRadius: Math.max(1, glow.width / 2)
                    GradientStop { position: 0; color: planet.alpha(planet.tone, planet.over ? 0.34 : 0.17) }
                    GradientStop { position: 1; color: planet.alpha(planet.tone, 0) }
                }
                PathRectangle { width: glow.width; height: glow.height }
            }
        }
        Shape {
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                strokeWidth: -1
                fillGradient: RadialGradient {
                    centerX: 0
                    centerY: 0
                    focalX: -planet.radius * 0.35
                    focalY: -planet.radius * 0.4
                    centerRadius: Math.max(1, planet.radius)
                    GradientStop { position: 0; color: Qt.lighter(planet.tone, 1.3) }
                    GradientStop { position: 0.45; color: Qt.darker(planet.tone, 1.3) }
                    GradientStop { position: 1; color: Qt.darker(planet.tone, 3.6) }
                }
                PathAngleArc { radiusX: planet.radius; radiusY: planet.radius; sweepAngle: 360 }
            }
        }
        Rectangle {
            visible: planet.activeFocus
            x: -width / 2
            y: -height / 2
            width: planet.radius * 2 + 12
            height: width
            radius: width / 2
            color: "transparent"
            border { width: 2; color: planet.ink }
        }
    }

    Column {
        id: caption

        readonly property real reach: planet.radius * 1.18 + 12

        x: planet.side === "left" ? -reach - width : planet.side === "right" ? reach : -width / 2
        y: planet.side === "below" ? reach - 4 : -height / 2
        width: Math.min(230, Math.max(heading.implicitWidth, note.implicitWidth))
        spacing: 1

        Text {
            id: heading
            width: parent.width
            visible: text !== ""
            textFormat: Text.PlainText
            elide: Text.ElideRight
            horizontalAlignment: planet.side === "left" ? Text.AlignRight
                : planet.side === "right" ? Text.AlignLeft : Text.AlignHCenter
            text: planet.title
            color: planet.ink
            font { family: "Ubuntu"; pixelSize: 14 }
        }
        Text {
            id: note
            width: parent.width
            visible: text !== ""
            textFormat: Text.PlainText
            elide: Text.ElideRight
            horizontalAlignment: heading.horizontalAlignment
            text: planet.over && planet.hint !== "" ? planet.hint : planet.detail
            color: planet.over ? Theme.accentTextColor : planet.soft
            font { family: "Ubuntu"; pixelSize: 12 }
        }
    }

    // La bille et son texte se cliquent. Une MouseArea garde le clic : il
    // n'atteint pas le fond, qui replierait les notifications
    component Zone: MouseArea {
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: planet.clicked()
    }
    Zone {
        id: ballZone
        x: -width / 2
        y: -height / 2
        width: planet.radius * 2 + 24
        height: width
    }
    Zone {
        id: captionZone
        x: caption.x
        y: caption.y
        width: caption.width
        height: caption.height
    }
}
