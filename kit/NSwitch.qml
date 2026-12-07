import QtQuick
import QtQuick.Controls

Control {
    id: control

    // Le réglage reste la source de vérité de checked.
    implicitWidth: 46
    implicitHeight: 27
    padding: 0
    focusPolicy: Qt.StrongFocus
    hoverEnabled: true
    opacity: enabled ? 1 : Theme.disabledOpacity

    property bool checked: false
    // Sans nom explicite, celui de la ligne de réglage qui le porte
    // (SettingRow : `title` et `control`)
    readonly property string rowTitle: {
        let item = control.parent
        while (item) {
            if (item.title !== undefined && item.control !== undefined)
                return item.title
            item = item.parent
        }
        return ""
    }

    Accessible.role: Accessible.CheckBox
    Accessible.name: rowTitle
    Accessible.checkable: true
    Accessible.checked: checked
    Accessible.onToggleAction: toggled(!checked)

    signal toggled(bool value)

    Keys.onSpacePressed: toggled(!checked)
    Keys.onReturnPressed: toggled(!checked)

    TapHandler {
        cursorShape: Qt.PointingHandCursor
        onTapped: control.toggled(!control.checked)
    }

    background: Rectangle {
        radius: height / 2
        color: control.checked ? Theme.accentColor : Theme.panelColor
        // Éteint, un contour fin garde le rail visible quand il a la
        // couleur du fond (dialogues)
        border.width: control.activeFocus ? 2 : (control.checked ? 0 : 1)
        border.color: control.checked ? Theme.inkColor
            : control.activeFocus ? Theme.accentColor
            : Theme.withAlpha(Theme.textColor, 0.3)

        Rectangle {
            width: 21
            height: 21
            radius: width / 2
            x: control.checked ? parent.width - width - 3 : 3
            anchors.verticalCenter: parent.verticalCenter
            color: control.checked ? Theme.inkColor : Theme.mutedTextColor

            Behavior on x {
                NumberAnimation { duration: Theme.motionFast }
            }
        }
    }
}
