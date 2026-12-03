import QtQuick
import NashiUI
import NashiKit

// Grande horloge du bureau (maquette Nashi DE 1.3 : .hero), alignée à
// droite sur le fond d'écran. En blanc, sauf sur le Nashi Flow clair
// où elle passe à l'encre.
Column {
    id: root

    property bool compact: false
    property date now: new Date()

    spacing: 2

    Timer {
        interval: 1000
        running: true
        repeat: true

        onTriggered: {
            const current = new Date()

            if (current.getMinutes() !== root.now.getMinutes()
                || current.getDate() !== root.now.getDate())
                root.now = current
        }
    }

    component HeroText: Text {
        anchors.right: parent.right

        color: Theme.flowLight ? "#35294f" : "white"
        style: Theme.flowLight ? Text.Normal : Text.Raised
        styleColor: Qt.rgba(0, 0, 0, 0.25)
    }

    HeroText {
        text: Qt.formatTime(root.now, "HH:mm")

        font.pixelSize: root.compact ? 48 : 72
        font.weight: Font.Light
        font.letterSpacing: -5
    }

    HeroText {
        text: root.now.toLocaleDateString(Qt.locale("fr_FR"), "dddd d MMMM")

        font.pixelSize: 17
        bottomPadding: 10
    }

}
