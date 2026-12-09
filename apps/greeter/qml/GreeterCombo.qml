pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

// Liste déroulante de l'écran de connexion : couleurs fixes de Nashi Vision
ComboBox {
    id: combo

    implicitHeight: 41
    leftPadding: 18
    rightPadding: 34
    font { family: "Ubuntu"; pixelSize: 14 }
    opacity: enabled ? 1 : 0.6

    background: Rectangle {
        radius: height / 2
        color: "#14121e"
        border.width: combo.visualFocus ? 2 : 1
        border.color: combo.visualFocus ? "#c5b5ff" : "#2a2638"
    }

    contentItem: Text {
        textFormat: Text.PlainText
        text: combo.displayText
        font: combo.font
        color: "#ffffff"
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    indicator: Text {
        x: combo.width - width - 14
        anchors.verticalCenter: parent.verticalCenter
        text: "⌄"
        color: "#d2cfdf"
        font.pixelSize: 15
    }

    delegate: ItemDelegate {
        id: option

        required property var modelData
        required property int index

        width: ListView.view.width
        implicitHeight: 36
        highlighted: combo.highlightedIndex === index

        contentItem: Text {
            textFormat: Text.PlainText
            text: option.modelData
            font { family: "Ubuntu"; pixelSize: 14 }
            color: combo.currentIndex === option.index ? "#21183d" : "#ffffff"
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
        background: Rectangle {
            radius: 10
            color: combo.currentIndex === option.index ? "#c5b5ff"
                : option.highlighted ? "#23202f" : "transparent"
        }
    }

    popup: Popup {
        y: combo.height + 6
        width: combo.width
        height: Math.min(contentItem.implicitHeight + 16, 240)
        margins: 8
        padding: 8

        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: combo.delegateModel
            currentIndex: combo.highlightedIndex
        }
        background: Rectangle {
            radius: 18
            color: "#14121e"
            border.color: "#2a2638"
        }
    }
}
