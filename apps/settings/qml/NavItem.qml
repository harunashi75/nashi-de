import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit

Button {
    id: card

    property string summary
    property url iconSource

    padding: 12
    hoverEnabled: true
    Accessible.description: summary

    background: Rectangle {
        radius: 22
        color: card.hovered ? Theme.surfaceHoverColor : Theme.surfaceColor
        border.width: card.visualFocus ? 2 : 0
        border.color: Theme.accentColor
    }

    contentItem: Item {
        ColumnLayout {
            anchors.centerIn: parent
            width: parent.width
            spacing: 6

            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: 48
                Layout.preferredHeight: 48
                radius: 17
                color: Qt.tint(Theme.panelColor, Theme.withAlpha(Theme.accentColor, Theme.darkMode ? 0.19 : 0.50))

                NIcon {
                    anchors.centerIn: parent
                    source: card.iconSource
                    tint: Theme.accentTextColor
                    size: 24
                }
            }

            Text {
                Layout.fillWidth: true
                Layout.topMargin: 2
                text: card.text
                color: Theme.textColor
                font.pixelSize: 13
                font.weight: Font.DemiBold
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                maximumLineCount: 2
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true
                text: card.summary
                color: Theme.mutedTextColor
                font.pixelSize: 11
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                maximumLineCount: 3
                elide: Text.ElideRight
            }
        }
    }
}
