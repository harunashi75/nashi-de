import QtQuick
import QtQuick.Controls

// Barre de défilement fine, sans piste (maquette : .ns-scroll)
ScrollBar {
    id: bar

    implicitWidth: orientation === Qt.Vertical ? 6 : 100
    implicitHeight: orientation === Qt.Vertical ? 100 : 6
    padding: 0
    minimumSize: 0.08
    visible: policy === ScrollBar.AlwaysOn || (policy === ScrollBar.AsNeeded && size < 1)

    contentItem: Rectangle {
        radius: 3
        color: bar.pressed ? Theme.textColor : Theme.mutedTextColor
        opacity: bar.pressed || bar.hovered ? 0.9 : 0.55
    }
}
