import QtQuick
import NashiKit

// Un mot qu'on touche : pâle, l'encre au survol
Text {
    id: word

    signal clicked()
    property bool on: false

    color: wordMouse.containsMouse || on ? Theme.textColor : Theme.mutedTextColor
    font.pixelSize: Theme.fontSmall
    Accessible.role: Accessible.Button
    Accessible.name: text
    Accessible.onPressAction: word.clicked()

    MouseArea {
        id: wordMouse

        anchors.fill: parent
        anchors.margins: -5
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: word.clicked()
    }
}
