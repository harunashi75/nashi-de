import QtQuick
import QtQuick.Shapes

// Avatar rond au halo qui respire : initiale du compte, ou sa photo.
Item {
    id: halo

    property string name: ""
    property url photo: ""
    property bool animated: true
    property string fontFamily: "Ubuntu"

    // 0 au repos, 1 au plus fort du halo
    property real breath: 0

    implicitWidth: 132
    implicitHeight: 132

    SequentialAnimation on breath {
        running: halo.animated && halo.visible
        loops: Animation.Infinite
        NumberAnimation { from: 0; to: 1; duration: 1600; easing.type: Easing.InOutSine }
        NumberAnimation { from: 1; to: 0; duration: 1600; easing.type: Easing.InOutSine }
    }

    // Lueur autour du cercle
    Shape {
        id: glow
        readonly property real reach: halo.width * (0.9 + 0.2 * halo.breath)
        anchors.centerIn: parent
        width: 2 * reach
        height: 2 * reach
        opacity: 0.7 + 0.3 * halo.breath

        ShapePath {
            strokeWidth: -1
            fillGradient: RadialGradient {
                centerX: glow.reach
                centerY: glow.reach
                focalX: centerX
                focalY: centerY
                centerRadius: glow.reach
                GradientStop { position: 0; color: "#55c5b5ff" }
                GradientStop { position: 0.5; color: "#33c5b5ff" }
                GradientStop { position: 1; color: "#00c5b5ff" }
            }
            PathAngleArc {
                centerX: glow.reach
                centerY: glow.reach
                radiusX: glow.reach
                radiusY: glow.reach
                sweepAngle: 360
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: "#14121e"
        border.color: "#88c5b5ff"

        Text {
            anchors.centerIn: parent
            visible: !face.visible
            textFormat: Text.PlainText
            text: halo.name.charAt(0).toUpperCase()
            color: "#c5b5ff"
            font { family: halo.fontFamily; pixelSize: halo.width * 0.4; weight: Font.Light }
        }

        Image {
            id: source
            visible: false
            source: halo.photo
            onStatusChanged: face.requestPaint()
        }
        // Photo découpée en rond (« clip » ne suit pas les coins arrondis)
        Canvas {
            id: face
            anchors { fill: parent; margins: 1 }
            visible: source.status === Image.Ready
            onVisibleChanged: requestPaint()
            onPaint: {
                const context = getContext("2d")
                context.reset()
                if (source.status !== Image.Ready)
                    return
                const side = Math.min(source.implicitWidth, source.implicitHeight)
                context.beginPath()
                context.arc(width / 2, height / 2, width / 2, 0, 2 * Math.PI)
                context.clip()
                context.drawImage(source, (source.implicitWidth - side) / 2,
                    (source.implicitHeight - side) / 2, side, side, 0, 0, width, height)
            }
        }
    }
}
