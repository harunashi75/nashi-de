import QtQuick

// Logo de Nashi OS. Garde ses couleurs : son disque sombre tient aussi
// sur un thème clair. Ne lit aucun réglage.
Item {
    id: logo

    property int size: 32

    implicitWidth: size
    implicitHeight: size

    Image {
        anchors.fill: parent
        source: Qt.resolvedUrl("nashi-logo.svg")
        // Rendu à la taille réelle de l'écran, pour rester net
        sourceSize: Qt.size(logo.size * Screen.devicePixelRatio, logo.size * Screen.devicePixelRatio)
        fillMode: Image.PreserveAspectFit
    }
}
