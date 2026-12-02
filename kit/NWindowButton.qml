import QtQuick

// Bouton de la barre de titre (maquette Nashi DE 1.1 : .bar button) :
// rond, surface unie ; rouge doux au survol pour fermer.
Rectangle {
    id: button

    property string glyph: ""
    property url iconSource: ""
    property bool danger: false

    signal clicked()

    Accessible.role: Accessible.Button
    Accessible.onPressAction: button.clicked()

    width: WindowMetrics.TitleButtonSize
    height: width
    radius: width / 2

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
        visible: !icon.visible
        anchors.centerIn: parent

        text: button.glyph
        color: mouse.containsMouse && button.danger
            ? Theme.dangerColor
            : Theme.textColor
        font.pixelSize: button.glyph === "×" ? 17 : 13
        font.weight: Font.Medium
    }

    NIcon {
        id: icon

        anchors.centerIn: parent
        visible: button.iconSource.toString() !== ""
        source: button.iconSource
        tint: Theme.textColor
        size: WindowMetrics.MaximizeIconSize
        horizontalPadding: 0
        Accessible.ignored: true
    }

    MouseArea {
        id: mouse

        anchors.fill: parent

        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        onClicked: button.clicked()
    }
}
