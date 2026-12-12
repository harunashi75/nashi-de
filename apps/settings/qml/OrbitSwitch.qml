import QtQuick
import QtQuick.Controls

import NashiKit

// Allumer, c'est ramener la lune sur son astre : éteinte, elle tourne au loin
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
    // 0 éteint, 1 allumé
    property real pull: checked ? 1 : 0
    Behavior on pull { NumberAnimation { duration: Theme.motionNormal; easing.type: Easing.OutBack } }

    implicitWidth: 44
    implicitHeight: 44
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
        // Halo
        Rectangle {
            anchors.centerIn: parent
            width: 44
            height: 44
            radius: 22
            color: Theme.withAlpha(Theme.accentColor, 0.22)
            opacity: control.pull
            scale: control.hovered ? 1.12 : 1
        }
        // L'orbite
        Rectangle {
            anchors.centerIn: parent
            width: 36
            height: 36
            radius: 18
            color: "transparent"
            border.width: control.activeFocus ? 2 : 1
            border.color: control.checked || control.activeFocus ? Theme.accentColor
                : Theme.withAlpha(Theme.textColor, control.hovered ? 0.45 : 0.25)
        }
        // L'astre
        Rectangle {
            anchors.centerIn: parent
            width: 12 + 12 * control.pull
            height: width
            radius: width / 2
            color: control.checked ? Theme.accentColor : "transparent"
            border.width: 1.5
            border.color: control.checked ? Theme.accentColor : Theme.withAlpha(Theme.textColor, 0.35)
        }
        // La lune
        Rectangle {
            readonly property real distance: 18 * (1 - control.pull)

            x: parent.width / 2 - width / 2 + distance * 0.72
            y: parent.height / 2 - height / 2 - distance * 0.72
            width: 8
            height: 8
            radius: 4
            color: Theme.mutedTextColor
            opacity: Math.max(0, 1 - control.pull)
        }
    }
}
