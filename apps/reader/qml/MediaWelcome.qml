pragma ComponentBehavior: Bound

import QtQuick
import NashiKit

// Accueil, et écran des morceaux sans image
Column {
    id: welcome

    // La fenêtre (Main.qml) : l'état et les actions du lecteur
    required property var host
    // Pochette du morceau (MPRIS)
    property url coverUrl
    // Taille de l'écran du lecteur
    property size area

    spacing: 12

    Image {
        id: cover

        // Place restante au-dessus des commandes, sous le titre
        readonly property real side: Math.max(82, Math.min(360, welcome.area.width - 48, welcome.area.height - 220))

        anchors.horizontalCenter: parent.horizontalCenter
        width: side
        height: side
        visible: status === Image.Ready
        source: welcome.coverUrl
        fillMode: Image.PreserveAspectFit
        mipmap: true
    }
    Rectangle {
        visible: !cover.visible
        anchors.horizontalCenter: parent.horizontalCenter
        width: 82
        height: 82
        radius: 30
        color: "#0dffffff"

        NIcon {
            anchors.centerIn: parent
            source: "qrc:/qt/qml/NashiKit/icons/" + (welcome.host.hasMedia ? "file-audio" : "app-media") + ".svg"
            tint: Theme.accentColor
            size: 40
        }
    }
    Text {
        width: parent.width
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        maximumLineCount: 2
        elide: Text.ElideRight
        textFormat: Text.PlainText
        text: welcome.host.hasMedia ? welcome.host.trackTitle : qsTr("Lecteur")
        color: "#ffffff"
        font.pixelSize: Theme.fontTitle
        font.bold: true
    }
    Text {
        width: parent.width
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
        text: welcome.host.notice !== "" ? welcome.host.notice
            : welcome.host.hasMedia ? welcome.host.artist || qsTr("Lecture audio")
            : qsTr("Ouvrez une vidéo ou un fichier audio.")
        color: "#bcbcc8"
        font.pixelSize: Theme.fontBody
    }
    NButton {
        anchors.horizontalCenter: parent.horizontalCenter
        visible: !welcome.host.hasMedia
        primary: true
        text: qsTr("+ Ouvrir un média")
        onClicked: welcome.host.openDialog()
    }
}
