import QtQuick
import QtQuick.Layouts

import NashiKit

// Mode clair, sombre ou automatique, en Calme : trois mots, chacun précédé
// d'un rond de la couleur de son papier ; le choisi à l'encre, souligné.
RowLayout {
    spacing: 30

    Repeater {
        model: [
            { value: "light", label: qsTr("clair") },
            { value: "dark", label: qsTr("sombre") },
            { value: "auto", label: qsTr("automatique") }
        ]

        delegate: Item {
            id: mode

            required property var modelData
            readonly property bool selected: ThemeManager.mode === modelData.value

            implicitWidth: row.implicitWidth
            implicitHeight: row.implicitHeight + 8

            activeFocusOnTab: true
            Accessible.role: Accessible.RadioButton
            Accessible.name: modelData.label
            Accessible.checkable: true
            Accessible.checked: selected
            Accessible.onPressAction: ThemeManager.mode = modelData.value
            Keys.onSpacePressed: ThemeManager.mode = modelData.value
            Keys.onReturnPressed: ThemeManager.mode = modelData.value

            HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: ThemeManager.mode = mode.modelData.value }

            Row {
                id: row

                spacing: 9

                // Le papier du mode : moitié-moitié pour « automatique »
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 14
                    height: 14
                    radius: 7
                    color: mode.modelData.value === "light" ? "#fbfbf9" : "#131314"
                    border.width: 1
                    border.color: Theme.outlineColor
                    clip: true

                    Rectangle {
                        visible: mode.modelData.value === "auto"
                        width: parent.width / 2
                        height: parent.height
                        color: "#fbfbf9"
                    }
                }
                Text {
                    text: mode.modelData.label
                    color: mode.selected || hover.hovered || mode.activeFocus ? Theme.textColor : Theme.mutedTextColor
                    font.pixelSize: Theme.scaled(15)
                    Behavior on color { ColorAnimation { duration: Theme.motionFast } }
                }
            }

            Rectangle {
                anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
                height: 1
                visible: mode.selected
                color: Theme.accentColor
            }
        }
    }

    Item { Layout.fillWidth: true }
}
