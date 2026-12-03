import QtQuick
import QtQuick.Controls

MenuItem {
    id: item

    implicitHeight: Theme.controlHeight
    leftPadding: 12
    rightPadding: 12
    hoverEnabled: true

    contentItem: Text {
        leftPadding: item.checkable ? 22 : 0
        textFormat: Text.PlainText
        text: item.text
        color: Theme.textColor
        opacity: item.enabled ? 1 : Theme.disabledOpacity
        font.pixelSize: Theme.fontBody
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
    }

    indicator: Text {
        x: item.leftPadding
        anchors.verticalCenter: parent.verticalCenter
        visible: item.checkable && item.checked
        text: "✓"
        color: Theme.accentTextColor
        font.pixelSize: Theme.fontBody
    }

    background: Rectangle {
        radius: Theme.radiusMenuItem
        color: item.highlighted || item.hovered ? Theme.surfaceColor : "transparent"
    }
}
