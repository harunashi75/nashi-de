import QtQuick
import QtQuick.Shapes

// Un astre de la connexion et du verrouillage : compte, session, action.
// Ne lit aucun réglage et n'importe que QtQuick.
Item {
    id: astre

    property string label: ""
    property color tone: "#c5b5ff"
    property real radius: 20
    property bool selected: false
    property color ink: "#f3f0ff"
    property color soft: "#b7b2cc"

    signal clicked()

    function alpha(a) {
        return Qt.rgba(tone.r, tone.g, tone.b, a)
    }

    implicitWidth: Math.max(radius * 2 + 20, caption.implicitWidth)
    implicitHeight: radius * 2 + (label !== "" ? 24 : 0)
    opacity: enabled ? 1 : 0.6

    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: label
    Accessible.onPressAction: astre.clicked()
    Keys.onSpacePressed: clicked()
    Keys.onReturnPressed: clicked()
    Keys.onEnterPressed: clicked()

    Shape {
        id: glow
        x: astre.width / 2 - width / 2
        y: astre.radius - height / 2
        width: astre.radius * 4
        height: width
        ShapePath {
            strokeWidth: -1
            fillGradient: RadialGradient {
                centerX: glow.width / 2
                centerY: centerX
                focalX: centerX
                focalY: centerY
                centerRadius: Math.max(1, glow.width / 2)
                GradientStop { position: 0; color: astre.alpha(astre.selected ? 0.5 : 0.25) }
                GradientStop { position: 1; color: astre.alpha(0) }
            }
            PathRectangle { width: glow.width; height: glow.height }
        }
    }
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        width: astre.radius * 2
        height: width
        radius: astre.radius
        color: astre.alpha(astre.selected ? 0.85 : mouse.containsMouse ? 0.45 : 0.25)
        border.width: astre.activeFocus ? 2 : 1
        border.color: astre.activeFocus ? astre.ink : astre.alpha(0.85)
    }
    Text {
        id: caption
        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom }
        visible: astre.label !== ""
        textFormat: Text.PlainText
        text: astre.label
        color: astre.selected ? astre.ink : astre.soft
        font { family: "Ubuntu"; pixelSize: 13 }
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        anchors.margins: -6
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: astre.clicked()
    }
}
