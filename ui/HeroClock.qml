import QtQuick
import NashiUI
import NashiKit

// Grande horloge du bureau (maquette Nashi DE 1.1 : .hero), alignée à
// droite sur le fond d'écran. Toujours en blanc : elle est posée sur
// le fond, pas sur un panneau.
Column {
    id: root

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

        color: "white"
        style: Text.Raised
        styleColor: Qt.rgba(0, 0, 0, 0.25)
    }

    HeroText {
        text: Qt.formatTime(root.now, "HH:mm")

        font.pixelSize: 72
        font.weight: Font.Light
        font.letterSpacing: -5
    }

    HeroText {
        text: root.now.toLocaleDateString(Qt.locale("fr_FR"), "dddd d MMMM")

        font.pixelSize: 17
        bottomPadding: 10
    }

    HeroText {
        text: "Votre espace, à votre rythme."

        font.pixelSize: 13
        opacity: 0.9
    }
}
