import QtQuick
import QtQuick.Controls

import NashiKit

// Une page de réglages, vue comme une étoile de sa constellation
Button {
    id: star

    property string summary
    property url iconSource
    // Décale son scintillement de celui des voisines
    property int seed: 0

    // Le centre de l'astre, pour tracer les liens
    readonly property real coreY: 34

    padding: 0
    hoverEnabled: true
    Accessible.description: summary
    ToolTip.visible: hovered
    ToolTip.delay: 500
    ToolTip.text: summary

    background: Item {}

    contentItem: Item {
        Rectangle {
            id: halo

            anchors.horizontalCenter: parent.horizontalCenter
            y: star.coreY - height / 2
            width: star.hovered || star.visualFocus ? 68 : 58
            height: width
            radius: width / 2
            color: Theme.withAlpha(Theme.accentColor, star.hovered || star.visualFocus ? 0.22 : 0.08)

            Behavior on width { NumberAnimation { duration: Theme.motionFast } }
        }
        Rectangle {
            anchors.centerIn: halo
            width: 46
            height: 46
            radius: 23
            color: Theme.darkMode ? "#141120" : "#ffffff"
            border.width: star.visualFocus ? 2 : 1
            border.color: Theme.withAlpha(Theme.accentColor, star.hovered || star.visualFocus ? 1 : 0.45)

            NIcon {
                anchors.centerIn: parent
                source: star.iconSource
                tint: Theme.accentTextColor
                size: 22
            }
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: star.coreY + 36
            width: parent.width
            text: star.text
            color: Theme.textColor
            font.pixelSize: 12
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            maximumLineCount: 2
            elide: Text.ElideRight
        }
    }
}
