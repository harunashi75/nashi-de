pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

// Liste déroulante de l'écran de connexion : couleurs fixes de la maquette
ComboBox {
    id: combo

    implicitHeight: 41
    leftPadding: 12
    rightPadding: 34
    font.pixelSize: 14
    opacity: enabled ? 1 : 0.6

    background: Rectangle {
        radius: 15
        color: "#383747"
        border.width: combo.visualFocus ? 2 : 1
        border.color: combo.visualFocus ? "#b7a8ff" : "#15ffffff"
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
            font.pixelSize: 14
            color: combo.currentIndex === option.index ? "#21183d" : "#ffffff"
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
        background: Rectangle {
            radius: 10
            color: combo.currentIndex === option.index ? "#b7a8ff"
                : option.highlighted ? "#383747" : "transparent"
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
            color: "#252535"
            border.color: "#22ffffff"
        }
    }
}
