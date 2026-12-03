import QtQuick

// Bouton de la barre de titre, comme dans les apps GTK4 (libadwaita) :
// pastille ronde translucide. « flat » : le hamburger, sans fond au repos.
Rectangle {
    id: button

    property url iconSource: ""
    property bool flat: false

    signal clicked()

    activeFocusOnTab: true
    border.width: activeFocus ? 2 : 0
    border.color: Theme.accentTextColor
    Keys.onSpacePressed: clicked()
    Keys.onReturnPressed: clicked()

    Accessible.role: Accessible.Button
    Accessible.onPressAction: button.clicked()

    width: flat ? WindowMetrics.TitleMenuButtonSize : WindowMetrics.TitleButtonSize
    height: width
    radius: flat ? WindowMetrics.TitleMenuButtonRadius : width / 2

    // Voiles de libadwaita sur la couleur du texte
    color: Theme.withAlpha(Theme.textColor,
        mouse.pressed ? 0.3 : mouse.containsMouse ? (flat ? 0.1 : 0.15) : flat ? 0 : 0.1)

    Behavior on color {
        ColorAnimation {
            duration: 200 * Theme.motionScale
        }
    }

    NIcon {
        id: icon

        anchors.centerIn: parent
        source: button.iconSource
        tint: Theme.textColor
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
