pragma ComponentBehavior: Bound

import QtQuick
import NashiKit

// Plein écran : titre et sortie en haut
Rectangle {
    id: topBar

    // La fenêtre (Main.qml) : l'état et les actions du lecteur
    required property var host

    height: 90
    gradient: Gradient {
        GradientStop { position: 0; color: "#bb000000" }
        GradientStop { position: 1; color: "transparent" }
    }

    Behavior on opacity {
        NumberAnimation { duration: Theme.motionFast }
    }

    TapHandler { gesturePolicy: TapHandler.ReleaseWithinBounds }

    Text {
        anchors {
            left: parent.left
            right: exitFullScreen.left
            top: parent.top
            margins: 24
            rightMargin: 12
        }
        textFormat: Text.PlainText
        elide: Text.ElideRight
        text: topBar.host.hasMedia ? topBar.host.trackTitle : qsTr("Lecteur")
        color: "#ffffff"
        font.pixelSize: Theme.fontTitle - 2
        font.bold: true
    }

    MediaButton {
        id: exitFullScreen

        anchors {
            right: parent.right
            top: parent.top
            margins: 18
        }
        enabled: topBar.opacity > 0
        glyph: "exit-fullscreen"
        label: qsTr("Quitter le plein écran (Échap)")
        onClicked: topBar.host.showNormal()
    }
}
