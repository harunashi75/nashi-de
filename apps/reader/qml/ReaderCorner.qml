import QtQuick
import NashiKit

// Un mot pâle dans un coin de la surface (design/calme/apps.html, .corner) :
// où l'on en est, et comment aller ailleurs. Il n'apparaît qu'au survol, ou
// un instant quand quelque chose change (« flash »).
Text {
    id: corner

    property bool hovered: false

    function flash() {
        lingering.restart()
    }

    opacity: hovered || lingering.running ? 1 : 0
    visible: opacity > 0
    textFormat: Text.PlainText
    elide: Text.ElideMiddle
    color: Theme.subtleTextColor
    font.pixelSize: Theme.fontSmall
    font.features: ({ "tnum": 1 })

    Behavior on opacity {
        NumberAnimation { duration: Theme.motionSlow }
    }

    leftPadding: 8
    rightPadding: 8
    topPadding: 3
    bottomPadding: 3

    // Un peu de papier dessous : le coin reste lisible sur une page blanche
    Rectangle {
        z: -1
        anchors.fill: parent
        radius: Theme.radiusSmall
        color: Theme.withAlpha(Theme.windowColor, 0.85)
    }

    Timer {
        id: lingering

        interval: 1800
    }
}
