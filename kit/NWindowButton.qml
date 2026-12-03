import QtQuick

// Bouton de la barre de titre (maquette Nashi DE 1.1 : .bar button) :
// rond, surface unie ; rouge doux au survol pour fermer.
Rectangle {
    id: button

    property url iconSource: ""
    property bool danger: false

    signal clicked()

    activeFocusOnTab: true
    border.width: activeFocus ? 2 : 0
    border.color: Theme.accentTextColor
    Keys.onSpacePressed: clicked()
    Keys.onReturnPressed: clicked()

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

    NIcon {
        id: icon

        anchors.centerIn: parent
        source: button.iconSource
        tint: mouse.containsMouse && button.danger ? Theme.dangerColor : Theme.textColor
        size: WindowMetrics.TitleGlyphSize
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
