import QtQuick
import NashiUI
import NashiKit

// Bouton des panneaux du shell (maquette Nashi DE 1.1 : <button>) :
// pilule sur fond surface, pleine d'accent quand elle est active.
// Sert aussi de tuile dans « Paramètres rapides » (.tiles button).
Rectangle {
    id: button

    property string text: ""
    property string iconName: ""
    property url iconSource: ""
    property int iconSize: 16
    property bool active: false

    // Petit texte sous le libellé (état de la tuile), facultatif
    property string detail: ""

    signal clicked()

    implicitWidth: content.implicitWidth + 32
    implicitHeight: detail !== "" ? 54 : 42

    radius: Math.min(height / 2, Theme.radiusPill)

    opacity: enabled ? 1 : 0.45

    color: active
        ? (mouse.containsMouse ? Qt.lighter(Theme.accentColor, 1.06) : Theme.accentColor)
        : (mouse.containsMouse && enabled ? Theme.surfaceHoverColor : Theme.surfaceColor)

    Behavior on color {
        ColorAnimation {
            duration: Theme.motionFast
        }
    }

    Row {
        id: content

        anchors.centerIn: parent
        spacing: 9

        NIcon {
            anchors.verticalCenter: parent.verticalCenter

            visible: button.iconName !== "" || button.iconSource.toString() !== ""
            name: button.iconName
            source: button.iconSource
            tint: button.active ? Theme.inkColor : Theme.textColor
            size: button.iconSize
            horizontalPadding: 0
        }

        Column {
            anchors.verticalCenter: parent.verticalCenter

            Text {
                text: button.text
                color: button.active ? Theme.inkColor : Theme.textColor
                font.pixelSize: 14
                font.weight: Font.Medium
            }

            Text {
                visible: button.detail !== ""
                text: button.detail
                color: button.active
                    ? Theme.withAlpha(Theme.inkColor, 0.72)
                    : Theme.mutedTextColor
                font.pixelSize: 11
                elide: Text.ElideRight
                width: Math.min(implicitWidth, button.width - 64)
            }
        }
    }

    MouseArea {
        id: mouse

        anchors.fill: parent

        hoverEnabled: true
        cursorShape: button.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor

        onClicked: button.clicked()
    }
}
