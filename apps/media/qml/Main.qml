pragma ComponentBehavior: Bound

import QtCore
import QtMultimedia
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import NashiKit
import NashiMedia

// Maquette Nashi DE : écran sombre arrondi, commandes flottantes en
// pastilles, « Ouvrir » et playlist dans le menu de l'app
NWindow {
    id: window

    required property var initialMedia

    property var playlist: []
    property int current: -1
    property string notice: ""
    readonly property bool hasMedia: current >= 0 && current < playlist.length
    readonly property url source: hasMedia ? playlist[current] : ""
    readonly property string fileName: hasMedia ? folders.name(source) : ""
    readonly property string trackTitle: hasMedia
        ? player.metaData.stringValue(MediaMetaData.Title) || fileName : ""
    readonly property string artist: hasMedia
        ? player.metaData.stringValue(MediaMetaData.ContributingArtist) : ""
    readonly property bool playing: player.playbackState === MediaPlayer.PlayingState
    readonly property bool fullScreen: visibility === Window.FullScreen
    readonly property bool compact: width < 560
    // Pendant une vidéo, les commandes s'effacent quand la souris se repose
    readonly property bool controlsShown: !playing || !player.hasVideo || !idle.expired
        || controlsHover.hovered || menu.visible || seek.pressed

    // Ajoute à la playlist et lit le premier fichier demandé
    function open(urls) {
        if (urls.length === 0)
            return
        const found = Array.from(folders.expand(urls))
        if (found.length === 0) {
            notice = "Aucun fichier audio ou vidéo à ouvrir ici."
            return
        }
        const list = playlist.slice()
        const known = list.map(url => url.toString())
        for (const url of found) {
            if (!known.includes(url.toString())) {
                known.push(url.toString())
                list.push(url)
            }
        }
        playlist = list
        playAt(known.indexOf(found[0].toString()))
    }

    // La liste boucle aux deux bouts
    function playAt(index) {
        if (playlist.length === 0)
            return
        notice = ""
        current = (index + playlist.length) % playlist.length
        player.stop()
        // Rouvrir le même fichier le relit depuis le début
        player.source = ""
        player.source = source
        player.play()
        wake()
    }

    function togglePlay() {
        if (!hasMedia)
            fileDialog.open()
        else if (playing)
            player.pause()
        else
            player.play()
        wake()
    }

    function seekTo(position) {
        if (!player.seekable)
            return
        player.position = Math.max(0, Math.min(player.duration, position))
        mpris.seeked(player.position)
        wake()
    }

    function setVolume(volume) {
        settings.muted = false
        settings.volume = Math.max(0, Math.min(1, volume))
        wake()
    }

    function toggleFullScreen() {
        if (fullScreen)
            showNormal()
        else
            showFullScreen()
    }

    function wake() {
        idle.expired = false
        idle.restart()
    }

    function format(milliseconds) {
        const total = Math.floor(milliseconds / 1000)
        const hours = Math.floor(total / 3600)
        const minutes = Math.floor(total / 60) % 60
        const seconds = String(total % 60).padStart(2, "0")
        return hours > 0 ? hours + ":" + String(minutes).padStart(2, "0") + ":" + seconds
            : minutes + ":" + seconds
    }

    function toggleMenu(button) {
        if (menu.visible) {
            menu.close()
            return
        }
        menu.parent = button
        menu.x = button.width - menu.width
        menu.y = button.height + 8
        menu.open()
    }

    title: hasMedia ? trackTitle + " — Nashi Media" : "Nashi Media"
    iconSource: "qrc:/nashi/icons/org.nashi.Media.svg"
    glyphSource: "qrc:/qt/qml/NashiKit/icons/app-media.svg"
    width: 920
    height: 620
    minimumWidth: 480
    minimumHeight: 360
    visible: true

    Component.onCompleted: open(initialMedia)

    Settings {
        id: settings

        category: "Media"
        property real volume: 1
        property bool muted: false
    }

    MediaFolder { id: folders }

    MediaPlayer {
        id: player

        videoOutput: video
        audioOutput: AudioOutput {
            volume: settings.volume
            muted: settings.muted
        }
        onErrorOccurred: window.notice = "Impossible de lire ce fichier."
        // Enchaîne la suite ; s'arrête après le dernier
        onMediaStatusChanged: {
            if (mediaStatus === MediaPlayer.EndOfMedia && window.current < window.playlist.length - 1)
                Qt.callLater(window.playAt, window.current + 1)
        }
    }

    Mpris {
        id: mpris

        status: window.playing ? "Playing"
            : player.playbackState === MediaPlayer.PausedState ? "Paused" : "Stopped"
        title: window.trackTitle
        artist: window.artist
        url: window.source
        cover: window.hasMedia ? player.metaData.value(MediaMetaData.ThumbnailImage)
            || player.metaData.value(MediaMetaData.CoverArtImage) : undefined
        duration: player.duration
        position: player.position
        volume: settings.volume
        hasMedia: window.hasMedia
        canSkip: window.playlist.length > 1
        keepAwake: window.playing && player.hasVideo

        onPlayRequested: if (window.hasMedia) player.play()
        onPauseRequested: player.pause()
        onPlayPauseRequested: if (window.hasMedia) window.togglePlay()
        onStopRequested: player.stop()
        onNextRequested: window.playAt(window.current + 1)
        onPreviousRequested: window.playAt(window.current - 1)
        onSeekRequested: position => window.seekTo(position)
        onVolumeRequested: volume => window.setVolume(volume)
        onOpenRequested: url => window.open([url])
        onRaiseRequested: {
            window.show()
            window.requestActivate()
        }
        onQuitRequested: window.close()
    }

    Timer {
        id: idle

        property bool expired: false

        interval: 2500
        onTriggered: expired = true
    }

    MediaOpenDialog {
        id: fileDialog

        anchors.centerIn: Overlay.overlay
        width: Math.min(640, window.width - 40)
        height: Math.min(500, window.height - 40)
        onChosen: file => window.open([file])
    }

    component Key: Shortcut {
        enabled: !fileDialog.visible && !menu.visible
    }

    Shortcut { sequences: [StandardKey.Open]; onActivated: fileDialog.open() }
    Shortcut { sequences: [StandardKey.Quit, StandardKey.Close]; onActivated: window.close() }
    Key { sequence: "Space"; onActivated: window.togglePlay() }
    Key { sequence: "Left"; onActivated: window.seekTo(player.position - 5000) }
    Key { sequence: "Right"; onActivated: window.seekTo(player.position + 5000) }
    Key { sequence: "Up"; onActivated: window.setVolume(settings.volume + 0.05) }
    Key { sequence: "Down"; onActivated: window.setVolume(settings.volume - 0.05) }
    Key { sequence: "M"; onActivated: settings.muted = !settings.muted }
    Key { sequence: "N"; onActivated: window.playAt(window.current + 1) }
    Key { sequence: "P"; onActivated: window.playAt(window.current - 1) }
    Key { sequences: ["F", "F11"]; onActivated: window.toggleFullScreen() }
    Key {
        sequence: "Escape"
        enabled: !fileDialog.visible && !menu.visible && window.fullScreen
        onActivated: window.showNormal()
    }

    headerItems: NWindowButton {
        id: menuButton

        iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
        flat: true
        Accessible.name: "Menu de Nashi Media"
        onClicked: window.toggleMenu(menuButton)
    }

    Popup {
        id: menu

        width: 280
        margins: 8
        padding: 10
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        background: Rectangle {
            radius: Theme.radiusMenu
            color: Theme.panelColor
            border.color: Theme.withAlpha(Theme.textColor, 0.12)
        }

        contentItem: ColumnLayout {
            spacing: 6

            NButton {
                Layout.fillWidth: true
                primary: true
                text: "＋ Ouvrir un média"
                onClicked: {
                    menu.close()
                    fileDialog.open()
                }
            }
            Text {
                text: "Playlist"
                color: Theme.textColor
                font.pixelSize: Theme.fontBody
                font.bold: true
            }
            Text {
                visible: window.playlist.length === 0
                text: "Vide pour l’instant"
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }
            ListView {
                id: playlistView

                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(contentHeight, window.height - 220)
                visible: count > 0
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                model: window.playlist
                ScrollBar.vertical: NScrollBar {}

                delegate: NMenuItem {
                    required property int index
                    required property url modelData

                    width: playlistView.width
                    text: (index === window.current ? "▸ " : "") + folders.name(modelData)
                    onClicked: {
                        menu.close()
                        window.playAt(index)
                    }
                }
            }
            NButton {
                Layout.fillWidth: true
                visible: window.playlist.length > 0
                text: "Vider la playlist"
                onClicked: {
                    menu.close()
                    player.stop()
                    player.source = ""
                    window.current = -1
                    window.playlist = []
                    window.notice = ""
                }
            }
        }
    }

    // Écran, sombre dans les deux thèmes
    Rectangle {
        id: stage

        anchors {
            fill: parent
            margins: window.fullScreen ? 0 : 10
            topMargin: 0
        }
        radius: window.fullScreen ? 0 : 22
        color: "#08090d"
        clip: true

        VideoOutput {
            id: video

            anchors.fill: parent
            visible: window.hasMedia && player.hasVideo
        }

        HoverHandler {
            cursorShape: window.controlsShown ? Qt.ArrowCursor : Qt.BlankCursor
            onPointChanged: window.wake()
        }

        // Clic : lecture ou pause ; double-clic : plein écran
        TapHandler {
            onSingleTapped: if (window.hasMedia) window.togglePlay()
            onDoubleTapped: window.toggleFullScreen()
        }

        // Accueil, et écran des morceaux sans image
        Column {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: -50
            width: parent.width - 48
            visible: !video.visible || window.notice !== ""
            spacing: 12

            Image {
                id: cover

                // Place restante au-dessus des commandes, sous le titre
                readonly property real side: Math.max(82, Math.min(360, stage.width - 48, stage.height - 220))

                anchors.horizontalCenter: parent.horizontalCenter
                width: side
                height: side
                visible: status === Image.Ready
                source: mpris.coverUrl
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
                    source: "qrc:/qt/qml/NashiKit/icons/" + (window.hasMedia ? "file-audio" : "app-media") + ".svg"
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
                text: window.hasMedia ? window.trackTitle : "Nashi Media"
                color: "#ffffff"
                font.pixelSize: Theme.fontTitle
                font.bold: true
            }
            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
                text: window.notice !== "" ? window.notice
                    : window.hasMedia ? window.artist || "Lecture audio"
                    : "Ouvrez une vidéo ou un fichier audio."
                color: "#bcbcc8"
                font.pixelSize: Theme.fontBody
            }
            NButton {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: !window.hasMedia
                primary: true
                text: "＋ Ouvrir un média"
                onClicked: fileDialog.open()
            }
        }

        // ========================================================
        // Commandes flottantes
        // ========================================================

        Rectangle {
            anchors {
                left: parent.left
                right: parent.right
                bottom: parent.bottom
            }
            height: controls.height + 56
            radius: stage.radius
            opacity: controls.opacity
            gradient: Gradient {
                GradientStop { position: 0; color: "transparent" }
                GradientStop { position: 0.55; color: "#99000000" }
                GradientStop { position: 1; color: "#bb000000" }
            }
        }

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

        ColumnLayout {
            id: controls

            anchors {
                left: parent.left
                right: parent.right
                bottom: parent.bottom
                margins: window.fullScreen ? 24 : 14
            }
            spacing: 8
            opacity: window.controlsShown ? 1 : 0
            enabled: window.controlsShown

            Behavior on opacity {
                NumberAnimation { duration: Theme.motionFast }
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
                enabled: window.hasMedia && player.seekable && player.duration > 0
                opacity: enabled ? 1 : 0.45
                from: 0
                to: Math.max(1, player.duration)
                Accessible.name: "Position de lecture"
                onMoved: window.seekTo(value)

                Binding on value {
                    when: !seek.pressed
                    value: player.position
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
                        text: window.format(Math.max(0, Math.min(1, parent.at / seek.width)) * player.duration)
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
                        label: "Précédent (P)"
                        enabled: window.playlist.length > 1
                        onClicked: window.playAt(window.current - 1)
                    }
                    MediaButton {
                        glyph: window.playing ? "pause" : "play"
                        label: window.playing ? "Pause (Espace)" : "Lecture (Espace)"
                        highlighted: true
                        onClicked: window.togglePlay()
                    }
                    MediaButton {
                        glyph: "next"
                        label: "Suivant (N)"
                        enabled: window.playlist.length > 1
                        onClicked: window.playAt(window.current + 1)
                    }
                }

                Pill {
                    MediaButton {
                        glyph: settings.muted || settings.volume === 0 ? "mute" : "volume"
                        label: settings.muted ? "Réactiver le son (M)" : "Couper le son (M)"
                        onClicked: settings.muted = !settings.muted
                    }
                    Slider {
                        id: volume

                        anchors.verticalCenter: parent.verticalCenter
                        visible: !window.compact
                        width: 70
                        height: 24
                        padding: 0
                        rightInset: 0
                        focusPolicy: Qt.TabFocus
                        Accessible.name: "Volume"
                        onMoved: window.setVolume(value)

                        Binding on value {
                            when: !volume.pressed
                            value: settings.muted ? 0 : settings.volume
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
                        visible: !window.compact
                        width: 8
                        height: 1
                    }
                }

                Pill {
                    implicitWidth: time.implicitWidth + 24

                    Text {
                        id: time

                        text: window.format(player.position) + " / " + window.format(player.duration)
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
                    opacity: window.compact ? 0 : 1
                    text: window.hasMedia ? window.trackTitle : "Aucun média"
                    color: "#dddddd"
                    font.pixelSize: Theme.fontSmall
                }

                Pill {
                    MediaButton {
                        glyph: "add"
                        label: "Ouvrir un média (Ctrl+O)"
                        onClicked: fileDialog.open()
                    }
                    MediaButton {
                        glyph: "fullscreen"
                        label: window.fullScreen ? "Quitter le plein écran (F)" : "Plein écran (F)"
                        onClicked: window.toggleFullScreen()
                    }
                }
            }
        }
    }

    DropArea {
        anchors.fill: parent
        keys: ["text/uri-list"]
        onDropped: drop => {
            if (drop.urls.length > 0) {
                window.open(Array.from(drop.urls))
                drop.accept()
            }
        }
    }
}
