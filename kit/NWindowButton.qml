import QtQuick

// Bouton de la barre de titre (maquette : .win-dots .win-dot) :
// petite tuile arrondie, soulevée au survol ; rouge doux pour fermer.
Rectangle {
    id: button

    property string glyph: ""
    property bool danger: false

    signal clicked()

    width: 33
    height: 29
    radius: 10

    color: mouse.containsMouse
        ? (danger
            ? Qt.rgba(1, 100 / 255, 124 / 255, 0.14)
            : Theme.panelCardHoverColor)
        : Theme.cardColor

    border.width: 1
    border.color: mouse.containsMouse && danger
        ? Qt.rgba(1, 100 / 255, 124 / 255, 0.28)
        : Theme.borderColor

    transform: Translate {
        y: mouse.containsMouse ? -2 : 0

        Behavior on y {
            NumberAnimation {
                duration: 180 * Theme.motionScale
                easing.type: Easing.OutCubic
            }
        }
    }

    Behavior on color {
        ColorAnimation {
            duration: 180 * Theme.motionScale
        }
    }

    Text {
        anchors.centerIn: parent

        text: button.glyph
        color: mouse.containsMouse && button.danger
            ? Theme.dangerColor
            : Theme.mutedTextColor
        font.pixelSize: button.glyph === "×" ? 18 : 12
        font.weight: Font.Bold
    }

    MouseArea {
        id: mouse

        anchors.fill: parent

        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        onClicked: button.clicked()
    }
}
