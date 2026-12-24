import QtQuick
import QtQuick.Controls
import NashiKit
import NashiReader

// L'accueil du Lecteur, en Calme : une phrase, « ouvrir… », et ce qu'on
// dépose dessus s'ouvre dans sa surface.
NWindow {
    id: window

    property string notice: ""

    title: qsTr("Lecteur")
    width: 640
    height: 420
    minimumWidth: 420
    minimumHeight: 300
    visible: true

    Column {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: -20
        spacing: 22
        width: parent.width - 80

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: qsTr("Ouvre une page, une image ou un film.")
            color: Theme.textColor
            font.pixelSize: Theme.scaled(24)
            font.weight: Font.Light
        }

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: window.notice !== "" ? window.notice : qsTr("Ou dépose-la ici. Dans la ligne : « ouvre thèse ».")
            color: window.notice !== "" ? Theme.dangerColor : Theme.mutedTextColor
            font.pixelSize: Theme.fontBody
        }

        NButton {
            anchors.horizontalCenter: parent.horizontalCenter
            primary: true
            text: qsTr("ouvrir…")
            onClicked: dialog.open()
        }
    }

    NFileDialog {
        id: dialog

        parent: Overlay.overlay
        anchors.centerIn: Overlay.overlay
        width: Math.min(720, Overlay.overlay ? Overlay.overlay.width - 40 : 720)
        height: Math.min(520, Overlay.overlay ? Overlay.overlay.height - 40 : 520)
        mode: "openMany"
        title: qsTr("Ouvrir")
        patterns: ReaderFiles.patterns()
        onChosenUrls: urls => ReaderFiles.route(urls)
    }

    DropArea {
        anchors.fill: parent
        onDropped: drop => {
            if (drop.hasUrls)
                ReaderFiles.route(drop.urls)
        }
    }

    Shortcut { sequences: [StandardKey.Open]; onActivated: dialog.open() }
    Shortcut { sequences: [StandardKey.Quit, StandardKey.Close]; onActivated: window.close() }
}
