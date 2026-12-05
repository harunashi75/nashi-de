import QtQuick
import NashiKit
import NashiShot

// Glisser sur une capture pour la recadrer. « factor » : taille d'un
// pixel de l'image à l'écran.
MouseArea {
    id: area

    property real factor: 1
    required property ShotDocument document
    // Assombrir l'image dès l'ouverture (sélection plein écran)
    property bool shade: false

    property real startX: 0
    property real startY: 0
    property real endX: 0
    property real endY: 0
    property bool selecting: false

    readonly property real selectionX: Math.min(startX, endX)
    readonly property real selectionY: Math.min(startY, endY)
    readonly property real selectionWidth: Math.abs(endX - startX)
    readonly property real selectionHeight: Math.abs(endY - startY)

    signal cropped

    function reset() {
        selecting = false
        startX = startY = endX = endY = 0
    }

    function follow(mouse) {
        endX = Math.max(0, Math.min(width, mouse.x))
        endY = Math.max(0, Math.min(height, mouse.y))
    }

    anchors.fill: parent
    hoverEnabled: true
    cursorShape: enabled ? Qt.CrossCursor : Qt.ArrowCursor
    onPressed: mouse => {
        follow(mouse)
        startX = endX
        startY = endY
        selecting = true
    }
    onPositionChanged: mouse => { if (selecting) follow(mouse) }
    onCanceled: reset()
    onReleased: mouse => {
        follow(mouse)
        const x = Math.round(selectionX / factor)
        const y = Math.round(selectionY / factor)
        const w = Math.round((selectionX + selectionWidth) / factor) - x
        const h = Math.round((selectionY + selectionHeight) / factor) - y
        reset()
        // Un simple clic ne change rien
        if (document.crop(x, y, w, h))
            cropped()
    }

    // Voile autour de la sélection, qui reste en clair
    component Shade: Rectangle {
        color: "#99000000"
        visible: area.enabled && (area.shade || area.selecting)
    }
    Shade { width: area.width; height: area.selecting ? area.selectionY : area.height }
    Shade {
        y: area.selectionY + area.selectionHeight
        width: area.width
        height: area.selecting ? area.height - y : 0
    }
    Shade { y: area.selectionY; width: area.selecting ? area.selectionX : 0; height: area.selectionHeight }
    Shade {
        x: area.selectionX + area.selectionWidth
        y: area.selectionY
        width: area.selecting ? area.width - x : 0
        height: area.selectionHeight
    }

    // Contour blanc et accent : lisible sur tous les fonds
    Rectangle {
        visible: area.selecting
        x: area.selectionX - 2
        y: area.selectionY - 2
        width: area.selectionWidth + 4
        height: area.selectionHeight + 4
        color: "transparent"
        border.width: 2
        border.color: Theme.accentColor

        Rectangle {
            anchors.fill: parent
            anchors.margins: -1
            color: "transparent"
            border.width: 1
            border.color: "white"
        }
    }

    // Taille en pixels de l'image
    Rectangle {
        visible: area.selecting
        x: Math.max(0, Math.min(area.width - width, area.selectionX))
        y: area.selectionY >= height + 8 ? area.selectionY - height - 8 : area.selectionY + 8
        width: size.implicitWidth + 20
        height: size.implicitHeight + 10
        radius: height / 2
        color: "#dd20212b"

        Text {
            id: size

            anchors.centerIn: parent
            text: Math.round(area.selectionWidth / area.factor) + " × "
                + Math.round(area.selectionHeight / area.factor)
            color: "#eeeeee"
            font.pixelSize: Theme.fontSmall
        }
    }
}
