import QtQuick

// Bouton de la barre de titre (maquette Nashi DE 1.1 : .bar button) :
// rond, surface unie ; rouge doux au survol pour fermer.
Rectangle {
    id: button

    property string glyph: ""
    property bool danger: false

    signal clicked()

    width: 28
    height: 28
    radius: 14

    color: mouse.containsMouse
        ? (danger
            ? Theme.withAlpha(Theme.dangerColor, 0.22)
            : Theme.surfaceHoverColor)
        : Theme.surfaceColor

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
            : Theme.textColor
        font.pixelSize: button.glyph === "×" ? 17 : 13
        font.weight: Font.Medium
    }

    MouseArea {
        id: mouse

        anchors.fill: parent

        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        onClicked: button.clicked()
    }
}
