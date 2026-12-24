pragma ComponentBehavior: Bound

import QtQuick
import NashiKit

// Le fil d'Ariane, en grand : les lieux traversés pâlissent
Flow {
    id: trail

    // Du premier lieu au dernier : { name, go() }
    property var steps: []

    spacing: 0

    Repeater {
        model: trail.steps

        delegate: Row {
            id: crumb

            required property var modelData
            required property int index
            readonly property bool last: index === trail.steps.length - 1

            Text {
                visible: crumb.index > 0
                anchors.baseline: crumbName.baseline
                text: "  ›  "
                color: Theme.subtleTextColor
                font.pixelSize: 18
            }
            Text {
                id: crumbName

                textFormat: Text.PlainText
                text: crumb.modelData.name
                color: crumb.last ? Theme.textColor
                    : crumbHover.hovered ? Theme.mutedTextColor : Theme.subtleTextColor
                font.pixelSize: 30
                font.weight: Font.Light

                Behavior on color {
                    ColorAnimation { duration: Theme.motionNormal }
                }

                HoverHandler {
                    id: crumbHover
                    enabled: !crumb.last
                    cursorShape: Qt.PointingHandCursor
                }
                TapHandler {
                    enabled: !crumb.last
                    onTapped: crumb.modelData.go()
                }
            }
        }
    }
}
