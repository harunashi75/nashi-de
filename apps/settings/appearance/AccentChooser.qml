import QtQuick
import QtQuick.Controls

import NashiKit

// Couleur d'accent, en Calme : de petits points ; le choisi porte un
// anneau fin, son nom s'écrit à côté en pâle.
Row {
    id: chooser

    spacing: 16

    Repeater {
        model: ThemeManager.palettes()

        delegate: Item {
            id: swatch

            required property string modelData
            readonly property bool selected: ThemeManager.palette === modelData

            width: 24
            height: 24

            activeFocusOnTab: true
            Accessible.role: Accessible.RadioButton
            Accessible.name: Theme.accentNames[modelData]
            Accessible.checkable: true
            Accessible.checked: selected
            Accessible.onPressAction: ThemeManager.palette = modelData
            Keys.onSpacePressed: ThemeManager.palette = modelData
            Keys.onReturnPressed: ThemeManager.palette = modelData

            HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: ThemeManager.palette = swatch.modelData }

            Rectangle {
                anchors.centerIn: parent
                width: 24
                height: 24
                radius: 12
                color: "transparent"
                border.width: 1
                border.color: swatch.selected || swatch.activeFocus ? Theme.textColor
                    : hover.hovered ? Theme.outlineColor : "transparent"
            }
            Rectangle {
                anchors.centerIn: parent
                width: 14
                height: 14
                radius: 7
                color: Theme.accents[swatch.modelData]
            }
        }
    }

    Text {
        anchors.verticalCenter: parent.verticalCenter
        leftPadding: 6
        text: Theme.accentNames[ThemeManager.palette] ?? ""
        color: Theme.subtleTextColor
        font.pixelSize: Theme.fontSmall
    }
}
