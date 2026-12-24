pragma ComponentBehavior: Bound

import QtQuick
import NashiKit

// Rien à voir : un morceau sans image (sa pochette, son titre), ou
// l'invitation à ouvrir un film
Column {
    id: welcome

    // La fenêtre (FilmWindow.qml) : l'état et les actions du lecteur
    required property var host
    // Pochette du morceau (MPRIS)
    property url coverUrl
    // Taille de l'écran du lecteur
    property size area

    spacing: 14

    Image {
        id: cover

        // Place restante au-dessus des commandes, sous le titre
        readonly property real side: Math.max(82, Math.min(360, welcome.area.width - 48, welcome.area.height - 240))

        anchors.horizontalCenter: parent.horizontalCenter
        width: side
        height: side
        visible: status === Image.Ready
        source: welcome.coverUrl
        fillMode: Image.PreserveAspectFit
        mipmap: true
    }
    Text {
        width: parent.width
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        maximumLineCount: 2
        elide: Text.ElideRight
        textFormat: Text.PlainText
        text: welcome.host.hasMedia ? welcome.host.trackTitle : qsTr("Ouvre un film ou un morceau.")
        color: "#f2f1ee"
        font.pixelSize: Theme.scaled(22)
        font.weight: Font.Light
    }
    Text {
        width: parent.width
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
        text: welcome.host.notice !== "" ? welcome.host.notice
            : welcome.host.hasMedia ? welcome.host.artist || qsTr("Lecture audio")
            : qsTr("Ou dépose-le ici.")
        color: "#9d9b96"
        font.pixelSize: Theme.fontBody
    }
    NButton {
        anchors.horizontalCenter: parent.horizontalCenter
        visible: !welcome.host.hasMedia
        text: qsTr("ouvrir…")
        onClicked: welcome.host.openDialog()
    }
}
