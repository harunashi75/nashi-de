pragma ComponentBehavior: Bound

import QtMultimedia
import QtQuick
import QtQuick.Controls
import NashiKit

// Les commandes du film, en Calme (design/calme/apps.html, .vctl) : rien tant
// qu'on ne bouge pas ; puis le titre et le temps, un trait fin avec un
// point, et quelques mots. Le reste (pistes, liste, vitesse) est sous
// « menu » et au clavier.
Column {
    id: controls

    // La fenêtre (FilmWindow.qml) : l'état et les actions du lecteur
    required property var host
    required property MediaPlayer mediaPlayer
    // Les réglages enregistrés (volume, son coupé)
    required property var playerSettings

    // Gardent les commandes affichées pendant un film
    readonly property bool hovered: controlsHover.hovered
    readonly property bool seeking: seek.pressed

    // Encre claire sur le film, dans les deux thèmes
    readonly property color ink: "#f2f1ee"
    readonly property color soft: "#cfcdc8"
    readonly property color pale: "#9d9b96"

    spacing: 2

    HoverHandler { id: controlsHover }
    // Un clic entre les mots ne doit pas mettre en pause
    TapHandler { gesturePolicy: TapHandler.ReleaseWithinBounds }

    component Word: AbstractButton {
        id: word

        property bool on: false

        padding: 4
        focusPolicy: Qt.TabFocus
        Accessible.name: text

        contentItem: Text {
            text: word.text
            color: word.hovered || word.on ? controls.ink : controls.pale
            font.pixelSize: Theme.fontBody
            opacity: word.enabled ? 1 : 0.4

            Behavior on color {
                ColorAnimation { duration: Theme.motionFast }
            }
        }
        background: null
    }

    // Le titre à gauche, le temps à droite
    Item {
        width: parent.width
        height: Math.max(title.implicitHeight, time.implicitHeight)

        Text {
            id: title

            anchors.left: parent.left
            anchors.right: time.left
            anchors.rightMargin: 16
            anchors.baseline: time.baseline
            textFormat: Text.PlainText
            elide: Text.ElideRight
            text: controls.host.hasMedia ? controls.host.trackTitle : qsTr("Aucun média")
            color: controls.ink
            font.pixelSize: Theme.fontBody + 2
        }

        Text {
            id: time

            anchors.right: parent.right
            text: {
                let words = controls.host.format(controls.mediaPlayer.position) + " / "
                    + controls.host.format(controls.mediaPlayer.duration)
                if (controls.host.speed !== 1)
                    words = controls.host.speed + "× · " + words
                return words
            }
            color: controls.soft
            font.pixelSize: Theme.fontSmall + 1
            font.features: ({ "tnum": 1 })
        }
    }

    // La piste : un trait, ce qui est vu en encre, un point
    Slider {
        id: seek

        width: parent.width
        padding: 0
        implicitHeight: 20
        focusPolicy: Qt.TabFocus
        enabled: controls.host.hasMedia && controls.mediaPlayer.seekable && controls.mediaPlayer.duration > 0
        from: 0
        to: Math.max(1, controls.mediaPlayer.duration)
        Accessible.name: qsTr("Position de lecture")
        onMoved: controls.host.seekTo(value)

        Binding on value {
            when: !seek.pressed
            value: controls.mediaPlayer.position
        }

        background: Item {
            width: seek.width
            height: seek.height

            Rectangle {
                y: (parent.height - height) / 2
                width: parent.width
                height: 1
                color: Qt.rgba(1, 1, 1, 0.2)
            }
            Rectangle {
                y: (parent.height - height) / 2
                width: seek.visualPosition * parent.width
                height: 1
                color: controls.ink
            }
            // Portion répétée (A-B)
            Rectangle {
                visible: controls.host.loopA >= 0 && controls.mediaPlayer.duration > 0
                x: controls.host.loopA / Math.max(1, controls.mediaPlayer.duration) * parent.width
                y: (parent.height - height) / 2
                width: (controls.host.loopB >= 0 ? controls.host.loopB : controls.host.loopA + 400)
                    / Math.max(1, controls.mediaPlayer.duration) * parent.width - x
                height: 3
                color: Theme.accentColor
            }
        }

        handle: Rectangle {
            x: seek.visualPosition * seek.width - width / 2
            y: (seek.height - height) / 2
            width: seek.pressed || seekHover.hovered ? 11 : 9
            height: width
            radius: width / 2
            color: controls.ink
        }

        HoverHandler { id: seekHover }

        // Le temps sous le pointeur, en mots pâles au-dessus du trait
        Text {
            readonly property real at: seekHover.point.position.x

            visible: seekHover.hovered && seek.enabled
            x: Math.max(0, Math.min(seek.width - width, at - width / 2))
            y: -height
            text: controls.host.format(Math.max(0, Math.min(1, at / seek.width)) * controls.mediaPlayer.duration)
            color: controls.soft
            font.pixelSize: Theme.fontSmall
            font.features: ({ "tnum": 1 })
        }
    }

    // Quelques mots, au centre
    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 22

        Word {
            visible: controls.host.playlist.length > 1
            text: qsTr("précédent")
            onClicked: controls.host.skip(-1)
        }
        Word {
            text: qsTr("− 10 s")
            enabled: controls.host.hasMedia && controls.mediaPlayer.seekable
            onClicked: controls.host.jump(-10000)
        }
        Word {
            on: true
            enabled: controls.host.hasMedia
            text: controls.host.playing ? qsTr("pause") : qsTr("lecture")
            onClicked: controls.host.togglePlay()
        }
        Word {
            text: qsTr("+ 10 s")
            enabled: controls.host.hasMedia && controls.mediaPlayer.seekable
            onClicked: controls.host.jump(10000)
        }
        Word {
            visible: controls.host.playlist.length > 1
            text: qsTr("suivant")
            onClicked: controls.host.skip(1)
        }
        Word {
            visible: controls.host.tracks.embeddedSubtitles.length + controls.host.tracks.externalSubtitles.length > 0
            on: controls.host.tracks.subtitleKind !== "off"
            text: qsTr("sous-titres")
            onClicked: controls.host.tracks.cycleSubtitles()
        }
        Word {
            visible: controls.host.tracks.audioList.length > 1
            text: qsTr("langue")
            onClicked: controls.host.tracks.cycleAudio()
        }
        Word {
            on: controls.playerSettings.muted
            text: controls.playerSettings.muted ? qsTr("son coupé") : qsTr("son %1 %").arg(Math.round(controls.playerSettings.volume * 100))
            onClicked: controls.host.toggleMute()
        }
    }
}
