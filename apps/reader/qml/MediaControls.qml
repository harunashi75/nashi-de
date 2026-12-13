pragma ComponentBehavior: Bound

import QtMultimedia
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

// Commandes flottantes : position, lecture, volume, temps et accès aux panneaux
ColumnLayout {
    id: controls

    // La fenêtre (Main.qml) : l'état et les actions du lecteur
    required property var host
    required property MediaPlayer mediaPlayer
    // Les réglages enregistrés (volume, son coupé)
    required property var playerSettings

    // Gardent les commandes affichées pendant une vidéo
    readonly property bool hovered: controlsHover.hovered
    readonly property bool seeking: seek.pressed

    spacing: 8

    component Pill: Rectangle {
        default property alias items: row.data

        implicitWidth: row.implicitWidth + 8
        implicitHeight: 44
        radius: height / 2
        color: "#c929292d"
        border.color: "#16ffffff"

        Row {
            id: row

            anchors.centerIn: parent
            spacing: 2
        }
    }

    HoverHandler { id: controlsHover }
    // Un clic entre les pastilles ne doit pas mettre en pause
    TapHandler { gesturePolicy: TapHandler.ReleaseWithinBounds }

    Slider {
        id: seek

        Layout.fillWidth: true
        padding: 0
        implicitHeight: 22
        focusPolicy: Qt.TabFocus
        enabled: controls.host.hasMedia && controls.mediaPlayer.seekable && controls.mediaPlayer.duration > 0
        opacity: enabled ? 1 : 0.45
        from: 0
        to: Math.max(1, controls.mediaPlayer.duration)
        Accessible.name: qsTr("Position de lecture")
        onMoved: controls.host.seekTo(value)

        Binding on value {
            when: !seek.pressed
            value: controls.mediaPlayer.position
        }

        background: Rectangle {
            y: (seek.height - height) / 2
            width: seek.width
            height: 7
            radius: 4
            color: "#45ffffff"

            Rectangle {
                width: seek.visualPosition * parent.width
                height: parent.height
                radius: parent.radius
                color: Theme.accentColor
            }

            // Portion répétée
            Rectangle {
                visible: controls.host.loopA >= 0 && controls.mediaPlayer.duration > 0
                x: controls.host.loopA / Math.max(1, controls.mediaPlayer.duration) * parent.width
                width: (controls.host.loopB >= 0 ? controls.host.loopB : controls.host.loopA + 400)
                    / Math.max(1, controls.mediaPlayer.duration) * parent.width - x
                height: parent.height
                radius: 2
                color: "#ffffff"
                opacity: 0.8
            }
        }

        handle: Rectangle {
            x: seek.visualPosition * (seek.width - width)
            y: (seek.height - height) / 2
            width: 15
            height: 15
            radius: 8
            color: Theme.accentColor
            border.width: 2
            border.color: "#ffffff"
        }

        HoverHandler { id: seekHover }

        // Temps sous le curseur
        Rectangle {
            readonly property real at: seekHover.point.position.x

            visible: seekHover.hovered
            x: Math.max(0, Math.min(seek.width - width, at - width / 2))
            y: -height - 4
            width: preview.implicitWidth + 20
            height: preview.implicitHeight + 12
            radius: 12
            color: "#ec29292d"

            Text {
                id: preview

                anchors.centerIn: parent
                text: controls.host.format(Math.max(0, Math.min(1, parent.at / seek.width)) * controls.mediaPlayer.duration)
                color: "#ffffff"
                font.pixelSize: Theme.fontSmall
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        Pill {
            MediaButton {
                glyph: "previous"
                label: qsTr("Précédent (P)")
                enabled: controls.host.playlist.length > 1
                onClicked: controls.host.skip(-1)
            }
            MediaButton {
                glyph: controls.host.playing ? "pause" : "play"
                label: controls.host.playing ? qsTr("Pause (Espace)") : qsTr("Lecture (Espace)")
                highlighted: true
                onClicked: controls.host.togglePlay()
            }
            MediaButton {
                glyph: "next"
                label: qsTr("Suivant (N)")
                enabled: controls.host.playlist.length > 1
                onClicked: controls.host.skip(1)
            }
        }

        Pill {
            MediaButton {
                glyph: controls.playerSettings.muted || controls.playerSettings.volume === 0 ? "mute" : "volume"
                label: controls.playerSettings.muted ? qsTr("Réactiver le son (M)") : qsTr("Couper le son (M)")
                onClicked: controls.host.toggleMute()
            }
            Slider {
                id: volume

                anchors.verticalCenter: parent.verticalCenter
                visible: !controls.host.compact
                width: 70
                height: 24
                padding: 0
                rightInset: 0
                focusPolicy: Qt.TabFocus
                Accessible.name: qsTr("Volume")
                onMoved: controls.host.setVolume(value)

                Binding on value {
                    when: !volume.pressed
                    value: controls.playerSettings.muted ? 0 : controls.playerSettings.volume
                }

                background: Rectangle {
                    y: (volume.height - height) / 2
                    width: volume.width
                    height: 4
                    radius: 2
                    color: "#40ffffff"

                    Rectangle {
                        width: volume.visualPosition * parent.width
                        height: parent.height
                        radius: parent.radius
                        color: "#ffffff"
                    }
                }

                handle: Rectangle {
                    x: volume.visualPosition * (volume.width - width)
                    y: (volume.height - height) / 2
                    width: 10
                    height: 10
                    radius: 5
                    color: "#ffffff"
                }
            }
            Item {
                visible: !controls.host.compact
                width: 8
                height: 1
            }
        }

        Pill {
            implicitWidth: time.implicitWidth + 24

            Text {
                id: time

                text: controls.host.format(controls.mediaPlayer.position) + " / " + controls.host.format(controls.mediaPlayer.duration)
                color: "#ffffff"
                font.pixelSize: Theme.fontSmall
                font.features: ({ "tnum": 1 })
            }
        }

        Text {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            textFormat: Text.PlainText
            elide: Text.ElideRight
            opacity: controls.host.compact || controls.host.fullScreen ? 0 : 1
            text: controls.host.hasMedia ? controls.host.trackTitle : qsTr("Aucun média")
            color: "#dddddd"
            font.pixelSize: Theme.fontSmall
        }

        Pill {
            MediaButton {
                visible: controls.host.speed !== 1
                implicitWidth: speedLabel.implicitWidth + 16
                label: qsTr("Vitesse %1× — rétablir (=)").arg(controls.host.speed)
                onClicked: controls.host.setSpeed(1)

                Text {
                    id: speedLabel

                    anchors.centerIn: parent
                    text: controls.host.speed + "×"
                    color: Theme.accentColor
                    font.pixelSize: Theme.fontSmall
                    font.bold: true
                }
            }
            MediaButton {
                glyph: "subtitles"
                active: controls.host.subtitleKind !== "off"
                label: qsTr("Sous-titres (V)")
                onClicked: controls.host.togglePanel("subtitles")
            }
            MediaButton {
                glyph: "tracks"
                active: controls.host.audioList.length > 1
                label: qsTr("Pistes audio (B)")
                onClicked: controls.host.togglePanel("audio")
            }
            MediaButton {
                glyph: "speed"
                visible: !controls.host.compact
                active: controls.host.loopA >= 0
                label: qsTr("Vitesse, image, informations (I)")
                onClicked: controls.host.togglePanel("video")
            }
            MediaButton {
                glyph: "playlist"
                active: controls.host.panelOpen && controls.host.panelTab === "playlist"
                label: qsTr("Playlist (Ctrl+L)")
                onClicked: controls.host.togglePanel("playlist")
            }
            MediaButton {
                glyph: "add"
                visible: !controls.host.compact
                label: qsTr("Ouvrir un média (Ctrl+O)")
                onClicked: controls.host.openDialog()
            }
            MediaButton {
                glyph: controls.host.fullScreen ? "exit-fullscreen" : "fullscreen"
                label: controls.host.fullScreen ? qsTr("Quitter le plein écran (F)") : qsTr("Plein écran (F)")
                onClicked: controls.host.toggleFullScreen()
            }
        }
    }
}
