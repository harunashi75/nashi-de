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
    Accessible.role: Accessible.CheckBox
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
        border.width: control.activeFocus ? 2 : 0
        border.color: control.checked ? Theme.inkColor : Theme.accentColor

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
