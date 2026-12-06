import QtQuick
import QtQuick.Controls

MenuItem {
    id: item

    implicitHeight: visible ? WindowMetrics.MenuItemHeight : 0
    leftPadding: 12
    rightPadding: 12
    hoverEnabled: true

    contentItem: Text {
        rightPadding: item.checkable ? 22 : 0
        textFormat: Text.PlainText
        text: item.text
        color: Theme.textColor
        opacity: item.enabled ? 1 : Theme.disabledOpacity
        font.pixelSize: WindowMetrics.MenuFontSize
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
    }

    indicator: Text {
        x: item.width - width - item.rightPadding
        anchors.verticalCenter: parent.verticalCenter
        visible: item.checkable && item.checked
        text: "✓"
        color: Theme.accentTextColor
        font.pixelSize: Theme.fontBody
    }

    arrow: Text {
        x: item.width - width - item.rightPadding
        anchors.verticalCenter: parent.verticalCenter
        visible: item.subMenu
        text: "›"
        color: Theme.textColor
        font.pixelSize: Theme.fontBody + 4
    }

    background: Rectangle {
        radius: WindowMetrics.MenuItemRadius
        color: item.highlighted || item.hovered ? Theme.surfaceColor : "transparent"
    }
}
