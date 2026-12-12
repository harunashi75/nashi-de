import QtQuick

import NashiKit

// La ligne où l'on parle à Orbite : arrondie, elle s'illumine quand on écrit
NTextField {
    id: field

    implicitHeight: 48
    horizontalAlignment: TextInput.AlignHCenter

    background: Rectangle {
        radius: height / 2
        color: Theme.withAlpha(Theme.accentColor, 0.08)
        border.width: field.activeFocus ? 2 : 1
        border.color: Theme.withAlpha(Theme.accentColor, field.activeFocus || !Theme.darkMode ? 0.85 : 0.4)

        // La lueur, quand on écrit
        Rectangle {
            anchors.fill: parent
            anchors.margins: -5
            radius: height / 2
            color: "transparent"
            border.width: 5
            border.color: Theme.withAlpha(Theme.accentColor, field.activeFocus ? 0.12 : 0)
        }
    }
}
