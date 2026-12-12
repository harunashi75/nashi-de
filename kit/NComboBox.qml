pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

// Liste déroulante Nashi : pastille fermée, panneau arrondi ouvert.
// L'option choisie est remplie d'accent, le survol prend la surface.
ComboBox {
    id: combo

    implicitHeight: Theme.controlHeight
    leftPadding: 14
    rightPadding: 34
    font.pixelSize: 13
    opacity: enabled ? 1 : Theme.disabledOpacity

    background: Rectangle {
        radius: Theme.radiusControl
        color: combo.hovered || combo.popup.visible ? Theme.veilHoverColor : Theme.veilColor
        border.width: combo.visualFocus ? 2 : 1
        border.color: combo.visualFocus ? Theme.accentTextColor : Theme.outlineColor
    }

    contentItem: Text {
        textFormat: Text.PlainText
        text: combo.displayText
        font: combo.font
        color: Theme.textColor
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    indicator: Text {
        x: combo.width - width - 14
        anchors.verticalCenter: parent.verticalCenter
        text: "⌄"
        color: Theme.mutedTextColor
        font.pixelSize: 15
    }

    delegate: ItemDelegate {
        id: option

        required property var model
        required property int index
        readonly property bool chosen: combo.currentIndex === index

        width: ListView.view.width
        implicitHeight: Theme.controlHeight
        leftPadding: 12
        rightPadding: 12
        text: combo.textRole ? model[combo.textRole] : model.modelData
        highlighted: combo.highlightedIndex === index
        hoverEnabled: combo.hoverEnabled

        contentItem: Text {
            textFormat: Text.PlainText
            text: option.text
            font.pixelSize: 13
            font.weight: option.chosen ? Font.DemiBold : Font.Normal
            color: option.chosen ? Theme.inkColor : Theme.textColor
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }

        background: Rectangle {
            radius: Theme.radiusMenuItem
            color: option.chosen ? Theme.accentColor
                : option.highlighted ? Theme.surfaceColor : "transparent"
            border.width: option.chosen && option.highlighted ? 2 : 0
            border.color: Theme.textColor
        }
    }

    popup: Popup {
        y: combo.height + 6
        width: combo.width
        height: Math.min(contentItem.implicitHeight + 16, 320)
        margins: 8
        padding: 8

        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            spacing: 2
            model: combo.delegateModel
            currentIndex: combo.highlightedIndex
            highlightMoveDuration: 0
            ScrollBar.vertical: NScrollBar {}
        }

        background: Rectangle {
            radius: Theme.radiusMenu
            color: Theme.panelColor
            border.color: Theme.withAlpha(Theme.textColor, 0.14)
        }
    }
}
