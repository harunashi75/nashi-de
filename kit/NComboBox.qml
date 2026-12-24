pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

// Liste déroulante, en Calme : le mot choisi sur un trait ; ouverte, une
// courte liste de mots sur du papier, le choisi marqué d'un point de lumière.
ComboBox {
    id: combo

    implicitHeight: Theme.controlHeight
    leftPadding: 2
    rightPadding: 24
    font.pixelSize: Theme.scaled(14)
    opacity: enabled ? 1 : Theme.disabledOpacity

    background: Item {
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 4
            height: 1
            color: combo.visualFocus || combo.popup.visible ? Theme.mutedTextColor : Theme.trackColor
        }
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
        x: combo.width - width - 2
        anchors.verticalCenter: parent.verticalCenter
        text: "⌄"
        color: combo.hovered ? Theme.textColor : Theme.subtleTextColor
        font.pixelSize: Theme.scaled(15)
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
            font.pixelSize: Theme.scaled(14)
            color: option.chosen || option.highlighted ? Theme.textColor : Theme.mutedTextColor
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }

        background: Item {
            Rectangle {
                anchors.right: parent.right
                anchors.rightMargin: 6
                anchors.verticalCenter: parent.verticalCenter
                visible: option.chosen
                width: 6
                height: 6
                radius: 3
                color: Theme.accentTextColor
            }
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
            border.color: Theme.lineColor
        }
    }
}
