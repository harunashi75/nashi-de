pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit

// Plein écran : le titre, pâle, et un mot pour sortir
Rectangle {
    id: topBar

    // La fenêtre (FilmWindow.qml) : l'état et les actions du lecteur
    required property var host

    height: 80
    gradient: Gradient {
        GradientStop { position: 0; color: "#77000000" }
        GradientStop { position: 1; color: "transparent" }
    }

    Behavior on opacity {
        NumberAnimation { duration: Theme.motionSlow }
    }

    TapHandler { gesturePolicy: TapHandler.ReleaseWithinBounds }

    Text {
        anchors {
            left: parent.left
            right: exitFullScreen.left
            top: parent.top
            margins: 24
            rightMargin: 16
        }
        textFormat: Text.PlainText
        elide: Text.ElideRight
        text: topBar.host.hasMedia ? topBar.host.trackTitle : qsTr("Lecteur")
        color: "#cfcdc8"
        font.pixelSize: Theme.fontBody + 2
    }

    AbstractButton {
        id: exitFullScreen

        anchors {
            right: parent.right
            top: parent.top
            margins: 20
        }
        enabled: topBar.opacity > 0
        padding: 4
        text: qsTr("quitter le plein écran")
        Accessible.name: qsTr("Quitter le plein écran (Échap)")
        onClicked: topBar.host.showNormal()

        contentItem: Text {
            text: exitFullScreen.text
            color: exitFullScreen.hovered ? "#f2f1ee" : "#9d9b96"
            font.pixelSize: Theme.fontBody
        }
        background: null
    }
}
