import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit

Button {
    id: card

    property string summary
    property string iconName: ""
    property url iconSource

    implicitHeight: 77
    padding: 15
    hoverEnabled: true
    Accessible.description: summary

    background: Rectangle {
        radius: 22
        color: card.hovered ? Theme.surfaceHoverColor : Theme.surfaceColor
        border.width: card.visualFocus ? 2 : 0
        border.color: Theme.accentColor
    }

    contentItem: RowLayout {
        spacing: 12

        Rectangle {
            Layout.preferredWidth: 43
            Layout.preferredHeight: 43
            radius: 16
            color: Qt.tint(Theme.panelColor, Theme.withAlpha(Theme.accentColor, 0.19))

            NIcon {
                anchors.centerIn: parent
                name: card.iconName
                source: card.iconSource
                tint: Theme.accentTextColor
                size: 21
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            Text {
                Layout.fillWidth: true
                text: card.text
                color: Theme.textColor
                font.pixelSize: 14
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true
                text: card.summary
                color: Theme.mutedTextColor
                font.pixelSize: 11
                wrapMode: Text.WordWrap
            }
        }

        Text {
            text: "›"
            color: Theme.mutedTextColor
            font.pixelSize: 20
        }
    }
}
