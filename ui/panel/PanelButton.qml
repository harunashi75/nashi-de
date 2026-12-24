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
    property int iconSize: 18
    property bool active: false

    // Petit texte sous le libellé (état de la tuile), facultatif
    property string detail: ""

    signal clicked()

    implicitWidth: content.implicitWidth + 32
    implicitHeight: detail !== "" ? 54 : 42

    radius: Math.min(height / 2, Theme.radiusPill)

    opacity: enabled ? 1 : Theme.disabledOpacity
    border.width: activeFocus ? 2 : 0
    border.color: active ? Theme.textColor : Theme.accentTextColor

    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: detail !== "" ? text + ", " + detail : text
    Accessible.onPressAction: button.clicked()
    Keys.onSpacePressed: clicked()
    Keys.onReturnPressed: clicked()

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
        spacing: 8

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
                font.pixelSize: Theme.scaled(button.detail !== "" ? 13 : 14)
                font.weight: Font.Medium
                elide: Text.ElideRight
                // Tuiles : le libellé garde une marge dans sa case
                width: button.detail !== "" ? Math.min(implicitWidth, button.width - 42) : implicitWidth
            }

            Text {
                visible: button.detail !== ""
                text: button.detail
                color: button.active
                    ? Theme.withAlpha(Theme.inkColor, 0.72)
                    : Theme.mutedTextColor
                font.pixelSize: Theme.scaled(12)
                elide: Text.ElideRight
                width: Math.min(implicitWidth, button.width - 42)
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
