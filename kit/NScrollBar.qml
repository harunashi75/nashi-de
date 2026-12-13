import QtQuick
import QtQuick.Controls

// Barre de défilement, en Calme : un fil, visible seulement quand on s'en sert
ScrollBar {
    id: bar

    implicitWidth: orientation === Qt.Vertical ? 5 : 100
    implicitHeight: orientation === Qt.Vertical ? 100 : 5
    padding: 0
    minimumSize: 0.08
    visible: policy === ScrollBar.AlwaysOn || (policy === ScrollBar.AsNeeded && size < 1)

    contentItem: Rectangle {
        radius: 2
        color: bar.pressed ? Theme.textColor : Theme.mutedTextColor
        opacity: bar.pressed || bar.hovered ? 0.8 : bar.active ? 0.4 : 0

        Behavior on opacity { NumberAnimation { duration: Theme.motionNormal } }
    }
}
