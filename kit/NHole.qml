import QtQuick

// Le trou noir : on y glisse ce dont on ne veut plus. Placé par son centre.
Item {
    id: hole

    property real cx: 0
    property real cy: 0
    property string text: ""

    x: cx - 24
    y: cy - 24
    width: 48
    height: 48

    // Vrai si ce point (dans le même repère) tombe dedans
    function swallows(px, py, reach) {
        return visible && Math.hypot(px - cx, py - cy) < 24 + (reach || 0)
    }

    NOrb {
        cx: 24
        cy: 24
        radius: 24
        hue: 0.25
        strength: 0.04
    }
    Rectangle {
        anchors.centerIn: parent
        width: 26
        height: 26
        radius: 13
        color: "#000000"
    }
    Text {
        anchors { top: parent.bottom; topMargin: 2; horizontalCenter: parent.horizontalCenter }
        textFormat: Text.PlainText
        text: hole.text
        color: Theme.mutedTextColor
        font.pixelSize: Theme.fontCaption
    }
}
