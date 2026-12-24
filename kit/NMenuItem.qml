import QtQuick
import QtQuick.Controls

// Un verbe du menu : pâle au repos, à l'encre et un peu décalé au survol
MenuItem {
    id: item

    implicitHeight: visible ? WindowMetrics.MenuItemHeight : 0
    leftPadding: 0
    rightPadding: 0
    hoverEnabled: true

    readonly property bool lit: item.highlighted || item.hovered

    contentItem: Text {
        leftPadding: item.lit ? 4 : 0
        rightPadding: item.checkable || item.subMenu ? 22 : 0
        textFormat: Text.PlainText
        text: item.text.replace("&", "")
        color: item.lit ? Theme.textColor : Theme.mutedTextColor
        opacity: item.enabled ? 1 : Theme.disabledOpacity
        font.pixelSize: Theme.scaled(WindowMetrics.MenuFontSize)
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter

        Behavior on leftPadding { NumberAnimation { duration: Theme.motionFast } }
        Behavior on color { ColorAnimation { duration: Theme.motionFast } }
    }

    // Coché : un point de lumière plutôt qu'une coche
    indicator: Rectangle {
        x: item.width - width - 2
        anchors.verticalCenter: parent.verticalCenter
        visible: item.checkable && item.checked
        width: 6
        height: 6
        radius: 3
        color: Theme.accentTextColor
    }

    arrow: Text {
        x: item.width - width
        anchors.verticalCenter: parent.verticalCenter
        visible: item.subMenu
        text: "›"
        color: Theme.subtleTextColor
        font.pixelSize: Theme.scaled(16)
    }

    background: Item {}
}
