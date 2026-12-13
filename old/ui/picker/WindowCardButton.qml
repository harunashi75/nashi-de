import QtQuick
import NashiUI
import NashiKit

// Petit bouton carré des cartes de fenêtre (réduire / restaurer,
// fermer) : fond neutre, teinté au survol.
Rectangle {
    id: button

    property string glyph: ""
    property color glyphColor: Theme.mutedTextColor
    property int glyphSize: 11
    property bool glyphBold: false

    // Couleurs au survol (accent par défaut)
    property color hoverColor: Qt.rgba(
        Theme.accentColor.r,
        Theme.accentColor.g,
        Theme.accentColor.b,
        0.16
    )

    property color hoverBorderColor: Qt.rgba(
        Theme.accentColor.r,
        Theme.accentColor.g,
        Theme.accentColor.b,
        0.45
    )

    readonly property bool hovered: mouse.containsMouse

    signal clicked()

    // Nom lu par le lecteur d'écran (le glyphe est un emoji)
    property string label: ""

    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: label
    Accessible.onPressAction: button.clicked()
    Keys.onReturnPressed: button.clicked()
    Keys.onEnterPressed: button.clicked()
    Keys.onSpacePressed: button.clicked()

    width: 28
    height: 28

    radius: 8

    color: hovered ? hoverColor : Qt.rgba(0.5, 0.5, 0.5, 0.08)

    border.color: activeFocus ? Theme.accentColor
        : hovered ? hoverBorderColor : Theme.hairlineColor
    border.width: activeFocus ? 2 : 1

    Text {
        anchors.centerIn: parent

        text: button.glyph
        color: button.glyphColor

        font.pixelSize: button.glyphSize
        font.bold: button.glyphBold
    }

    MouseArea {
        id: mouse

        anchors.fill: parent

        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        onClicked: button.clicked()
    }
}
