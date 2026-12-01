import QtQuick
import QtQuick.Controls
import NashiKit

Button {
    id: button

    property bool selected: false
    property bool quiet: false

    implicitWidth: Math.max(36, implicitContentWidth + 24)
    implicitHeight: 36
    padding: 0
    hoverEnabled: true

    contentItem: Text {
        text: button.text
        color: button.selected ? Theme.inkColor : Theme.textColor
        font.pixelSize: 13
        font.weight: Font.DemiBold
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        radius: height / 2
        color: button.selected ? Theme.accentColor
            : button.hovered || button.down ? Theme.surfaceHoverColor
            : button.quiet ? "transparent" : Theme.surfaceColor
        border.width: button.visualFocus ? 2 : 0
        border.color: Theme.accentColor
        opacity: button.enabled ? 1 : 0.55
    }
}
