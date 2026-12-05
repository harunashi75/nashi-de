import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit

// Couleur d'accent (Apparence, assistant d'accueil)
Row {
    spacing: 8

    Repeater {
        model: ThemeManager.palettes()

        delegate: Button {
            id: swatch

            required property string modelData
            readonly property bool selected: ThemeManager.palette === modelData
            implicitWidth: 35
            implicitHeight: 35
            text: Theme.accentNames[modelData]
            Accessible.checkable: true
            Accessible.checked: selected
            ToolTip.visible: hovered
            ToolTip.delay: 400
            ToolTip.text: text

            contentItem: Item {}
            background: Rectangle {
                radius: width / 2
                color: Theme.accents[swatch.modelData]
                border.width: swatch.selected || swatch.visualFocus ? 2 : 0
                border.color: Theme.textColor
            }

            onClicked: ThemeManager.palette = modelData
        }
    }
}
