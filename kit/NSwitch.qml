import QtQuick
import QtQuick.Controls

// Interrupteur, en Calme (design/calme/ephemere.html) : un trait et un
// point. Éteint, le point est à gauche et pâle ; allumé, à droite, à l'encre.
Control {
    id: control

    property bool checked: false
    signal toggled(bool value)

    // Sans nom explicite, celui de la ligne de réglage qui le porte
    readonly property string rowTitle: {
        let item = control.parent
        while (item) {
            if (item.title !== undefined && item.control !== undefined)
                return item.title
            item = item.parent
        }
        return ""
    }

    implicitWidth: 44
    implicitHeight: 32
    padding: 0
    focusPolicy: Qt.StrongFocus
    hoverEnabled: true
    opacity: enabled ? 1 : Theme.disabledOpacity

    Accessible.role: Accessible.CheckBox
    Accessible.name: rowTitle
    Accessible.checkable: true
    Accessible.checked: checked
    Accessible.onToggleAction: toggled(!checked)

    Keys.onSpacePressed: toggled(!checked)
    Keys.onReturnPressed: toggled(!checked)

    TapHandler {
        cursorShape: Qt.PointingHandCursor
        onTapped: control.toggled(!control.checked)
    }

    background: Item {
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            x: 4
            width: parent.width - 8
            height: 1
            color: control.activeFocus ? Theme.mutedTextColor : Theme.trackColor
        }
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            x: control.checked ? parent.width - 4 - width : 4
            width: control.hovered ? 11 : 9
            height: width
            radius: width / 2
            color: control.checked ? Theme.textColor : Theme.mutedTextColor

            Behavior on x { NumberAnimation { duration: Theme.motionNormal; easing.type: Easing.OutCubic } }
            Behavior on color { ColorAnimation { duration: Theme.motionNormal } }
            Behavior on width { NumberAnimation { duration: Theme.motionFast } }
        }
    }
}
