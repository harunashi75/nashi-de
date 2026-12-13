import QtQuick
import QtQuick.Controls
import NashiKit

Button {
    id: button

    property bool selected: false
    property bool quiet: false
    property int radius: 16
    property int fontSize: 14
    // Remonte le texte (glyphes ‹ › dont le centre visuel est trop bas)
    property int textLift: 0

    implicitWidth: Math.max(34, implicitContentWidth + 20)
    implicitHeight: 36
    padding: 0
    hoverEnabled: true
    Accessible.name: text
    ToolTip.visible: hovered && ToolTip.text !== ""
    ToolTip.delay: 500

    contentItem: Text {
        text: button.text
        color: button.selected ? Theme.inkColor : Theme.textColor
        font.pixelSize: button.fontSize
        bottomPadding: button.textLift
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        opacity: button.enabled ? 1 : 0.48
    }

    background: Rectangle {
        radius: button.radius
        color: button.selected ? Theme.accentColor
            : button.hovered ? Theme.surfaceHoverColor
            : button.quiet ? "transparent" : Theme.surfaceColor
        border.width: button.visualFocus ? 2 : 0
        border.color: Theme.accentColor
    }
}
