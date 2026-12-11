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
        ? player.metaData.stringValue(MediaMetaData.Title) || folders.baseName(source) : ""
    readonly property string artist: hasMedia
        ? player.metaData.stringValue(MediaMetaData.ContributingArtist) : ""
    readonly property bool playing: player.playbackState === MediaPlayer.PlayingState
    readonly property bool fullScreen: visibility === Window.FullScreen
    readonly property bool compact: width < 600
    // Pendant une vidéo, les commandes s'effacent quand la souris se repose
    readonly property bool controlsShown: !playing || !player.hasVideo || !idle.expired
        || controlsHover.hovered || menu.visible || seek.pressed || panelOpen

    // Panneau latéral
    property bool panelOpen: false
    property string panelTab: "playlist"
    readonly property bool typing: panelLoader.item ? panelLoader.item.typing : false

    // Lecture
    property bool shuffle: settings.shuffle
    readonly property string repeatMode: settings.repeatMode
    property var played: []
    readonly property real speed: player.playbackRate
    property string fitMode: "fit"
    property int videoRotation: 0
    property real loopA: -1
    property real loopB: -1

    // Pistes audio
    readonly property var audioList: {
        const tracks = player.audioTracks
        const names = []
        for (let i = 0; i < tracks.length; ++i)
            names.push(trackLabel(tracks[i], i, qsTr("Piste audio")))
        return names
    }
    // Piste choisie ici : le lecteur ne signale pas toujours le changement
    property int chosenAudio: -1
    readonly property int activeAudio: chosenAudio >= 0 ? chosenAudio : Math.max(0, player.activeAudioTrack)
    readonly property var audioDevices: devices.audioOutputs.map(device => ({
        id: device.description,
        description: device.description + (device.isDefault ? " " + qsTr("(par défaut)") : "")
    }))
    readonly property string audioDeviceId: {
        if (settings.audioDevice !== "" && devices.audioOutputs.some(d => d.description === settings.audioDevice))
            return settings.audioDevice
        const found = devices.audioOutputs.find(d => d.isDefault)
        return found ? found.description : ""
    }

    // Sous-titres : « off », « embedded » (dans le fichier) ou « external »
    property string subtitleKind: "off"
    property int subtitleIndex: 0
    property var externalSubtitles: []
    property int subtitleDelay: 0
    property alias subtitleScale: settings.subtitleScale
    readonly property var embeddedSubtitles: {
        const tracks = player.subtitleTracks
        const names = []
        for (let i = 0; i < tracks.length; ++i)
            names.push(trackLabel(tracks[i], i, qsTr("Sous-titres")))
        return names
    }
    readonly property string subtitleText: subs.loaded && subtitleKind === "external"
        ? subs.textAt(player.position - subtitleDelay) : ""

    readonly property var mediaInfo: {
        if (!hasMedia)
            return []
        const data = player.metaData
        const rows = []
        const add = (name, value) => { if (value) rows.push({ name: name, value: String(value) }) }
        add(qsTr("Fichier"), fileName)
        add(qsTr("Titre"), data.stringValue(MediaMetaData.Title))
        add(qsTr("Artiste"), data.stringValue(MediaMetaData.ContributingArtist))
        add(qsTr("Album"), data.stringValue(MediaMetaData.AlbumTitle))
        add(qsTr("Genre"), data.stringValue(MediaMetaData.Genre))
        add(qsTr("Durée"), player.duration > 0 ? format(player.duration) : "")
        const size = data.value(MediaMetaData.Resolution)
        add(qsTr("Résolution"), size && size.width > 0 ? size.width + " × " + size.height : "")
        const rate = data.value(MediaMetaData.VideoFrameRate)
        add(qsTr("Images/s"), rate > 0 ? Math.round(rate * 100) / 100 : "")
        add(qsTr("Format"), data.stringValue(MediaMetaData.FileFormat))
        add(qsTr("Codec vidéo"), player.hasVideo ? data.stringValue(MediaMetaData.VideoCodec) : "")
        add(qsTr("Codec audio"), data.stringValue(MediaMetaData.AudioCodec))
        const audioRate = data.value(MediaMetaData.AudioBitRate)
        add(qsTr("Débit audio"), audioRate > 0 ? qsTr("%1 kb/s").arg(Math.round(audioRate / 1000)) : "")
        return rows
    }

    function trackLabel(meta, index, fallback) {
        const language = folders.languageName(meta.value(MediaMetaData.Language) || 0)
        const title = meta.stringValue(MediaMetaData.Title)
        const parts = []
        if (language !== "")
            parts.push(language.charAt(0).toUpperCase() + language.slice(1))
        if (title !== "" && title.toLowerCase() !== language.toLowerCase())
            parts.push(title)
        return (index + 1) + ". " + (parts.length > 0 ? parts.join(" — ") : fallback)
    }

    function itemTitle(url) {
        return folders.baseName(url)
    }

    // Ajoute à la playlist et lit le premier fichier demandé
    function open(urls) {
        if (urls.length === 0)
            return
        const subtitleFiles = urls.filter(url => folders.isSubtitle(url))
        if (subtitleFiles.length > 0) {
            for (const file of subtitleFiles)
                addSubtitleFile(file)
            urls = urls.filter(url => !folders.isSubtitle(url))
            if (urls.length === 0)
                return
        }
        const found = Array.from(folders.expand(urls))
        if (found.length === 0) {
            notice = qsTr("Aucun fichier audio ou vidéo à ouvrir ici.")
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

    function openDialog() {
        fileDialog.subtitles = false
        fileDialog.open()
    }

    function openSubtitleDialog() {
        fileDialog.subtitles = true
        if (hasMedia && source.toString().startsWith("file:"))
            fileDialog.folder = folders.parentFolder(source.toString() + "/x")
        fileDialog.open()
    }

    // La liste boucle aux deux bouts
    function playAt(index) {
        if (playlist.length === 0)
            return
        notice = ""
        current = (index + playlist.length) % playlist.length
        if (shuffle && !played.includes(current))
            played.push(current)
        chosenAudio = -1
        player.stop()
        // Rouvrir le même fichier le relit depuis le début
        player.source = ""
        player.source = source
        clearLoop()
        subtitleDelay = 0
        loadSubtitlesFor(source)
        player.play()
        wake()
    }

    // Suivant ou précédent, au hasard si la lecture est aléatoire
    function skip(step) {
        if (playlist.length === 0)
            return
        if (shuffle && step > 0 && playlist.length > 1) {
            const choices = []
            for (let i = 0; i < playlist.length; ++i) {
                if (i !== current)
                    choices.push(i)
            }
            playAt(choices[Math.floor(Math.random() * choices.length)])
        } else {
            playAt(current + step)
        }
    }

    // Fin d'un média : répétition, hasard ou suite de la liste
    function advance() {
        if (repeatMode === "one") {
            playAt(current)
        } else if (shuffle && playlist.length > 1) {
            const left = []
            for (let i = 0; i < playlist.length; ++i) {
                if (!played.includes(i))
                    left.push(i)
            }
            if (left.length === 0 && repeatMode === "all") {
                played = [current]
                skip(1)
            } else if (left.length > 0) {
                playAt(left[Math.floor(Math.random() * left.length)])
            }
        } else if (current < playlist.length - 1) {
            playAt(current + 1)
        } else if (repeatMode === "all") {
            playAt(0)
        }
    }

    function toggleShuffle() {
        settings.shuffle = !settings.shuffle
        played = hasMedia ? [current] : []
        osd(settings.shuffle ? qsTr("Lecture aléatoire") : qsTr("Lecture dans l’ordre"))
    }

    function cycleRepeat() {
        settings.repeatMode = repeatMode === "off" ? "all" : repeatMode === "all" ? "one" : "off"
        osd(repeatMode === "off" ? qsTr("Répétition désactivée")
            : repeatMode === "all" ? qsTr("Répéter la playlist") : qsTr("Répéter le média"))
    }

    function clearPlaylist() {
        player.stop()
        player.source = ""
        subs.clear()
        externalSubtitles = []
        subtitleKind = "off"
        current = -1
        playlist = []
        played = []
        notice = ""
    }

    function removeItem(index) {
        const list = playlist.slice()
        list.splice(index, 1)
        played = []
        if (list.length === 0) {
            clearPlaylist()
        } else if (index === current) {
            playlist = list
            playAt(Math.min(index, list.length - 1))
        } else {
            playlist = list
            if (index < current)
                --current
        }
    }

    function moveItem(from, to) {
        if (to < 0 || to >= playlist.length)
            return
        const list = playlist.slice()
        list.splice(to, 0, list.splice(from, 1)[0])
        if (current === from)
            current = to
        else if (from < current && to >= current)
            --current
        else if (from > current && to <= current)
            ++current
        playlist = list
        played = []
    }

    function togglePlay() {
        if (!hasMedia)
            openDialog()
        else if (playing)
            player.pause()
        else
            player.play()
        wake()
    }

    function stopPlayback() {
        player.stop()
        osd(qsTr("Arrêt"))
        wake()
    }

    function seekTo(position) {
        if (!player.seekable)
            return
        player.position = Math.max(0, Math.min(player.duration, position))
        mpris.seeked(player.position)
        wake()
    }

    // Saut relatif avec indication à l'écran
    function jump(milliseconds) {
        seekTo(player.position + milliseconds)
        osd(format(player.position) + " / " + format(player.duration))
    }

    function setVolume(volume) {
        settings.muted = false
        settings.volume = Math.max(0, Math.min(1, volume))
        osd(qsTr("Volume %1 %").arg(Math.round(settings.volume * 100)))
        wake()
    }

    function toggleMute() {
        settings.muted = !settings.muted
        osd(settings.muted ? qsTr("Son coupé") : qsTr("Son rétabli"))
    }

    function setSpeed(rate) {
        player.playbackRate = Math.max(0.25, Math.min(4, rate))
        osd(qsTr("Vitesse %1×").arg(Math.round(player.playbackRate * 100) / 100))
    }

    function stepSpeed(direction) {
        const steps = [0.25, 0.5, 0.75, 1, 1.25, 1.5, 2, 3, 4]
        let index = steps.findIndex(step => step >= player.playbackRate - 0.001)
        if (index < 0)
            index = steps.length - 1
        setSpeed(steps[Math.max(0, Math.min(steps.length - 1, index + direction))])
    }

    function setFit(mode) {
        fitMode = mode
        osd(mode === "fit" ? qsTr("Image ajustée") : mode === "fill" ? qsTr("Image remplie") : qsTr("Image étirée"))
    }

    function cycleFit() {
        setFit(fitMode === "fit" ? "fill" : fitMode === "fill" ? "stretch" : "fit")
    }

    function setRotation(degrees) {
        videoRotation = degrees
        osd(qsTr("Rotation %1°").arg(degrees))
    }

    // Répétition d'une portion : début, puis fin, puis effacée
    function cycleLoop() {
        if (loopA < 0) {
            loopA = player.position
            osd(qsTr("Début de la portion : %1").arg(format(loopA)))
        } else if (loopB < 0) {
            if (player.position <= loopA + 500) {
                osd(qsTr("La fin doit suivre le début"))
                return
            }
            loopB = player.position
            osd(qsTr("Portion répétée : %1 → %2").arg(format(loopA)).arg(format(loopB)))
        } else {
            clearLoop()
            osd(qsTr("Portion effacée"))
        }
    }

    function clearLoop() {
        loopA = -1
        loopB = -1
    }

    // ---- Pistes ----

    function selectAudio(index) {
        chosenAudio = index
        player.activeAudioTrack = index
        osd(qsTr("Audio : %1").arg(audioList[index] ?? ""))
    }

    function cycleAudio() {
        if (audioList.length < 2) {
            osd(qsTr("Une seule piste audio"))
            return
        }
        selectAudio((activeAudio + 1) % audioList.length)
    }

    function selectAudioDevice(id) {
        settings.audioDevice = id
        osd(qsTr("Sortie : %1").arg(id))
    }

    function selectSubtitle(kind, index) {
        subtitleKind = kind
        subtitleIndex = index
        if (kind === "embedded") {
            subs.clear()
            player.activeSubtitleTrack = index
            osd(qsTr("Sous-titres : %1").arg(embeddedSubtitles[index]))
        } else if (kind === "external") {
            player.activeSubtitleTrack = -1
            if (!subs.load(externalSubtitles[index].url)) {
                subtitleKind = "off"
                osd(qsTr("Sous-titres illisibles"))
                return
            }
            osd(qsTr("Sous-titres : %1").arg(externalSubtitles[index].name))
        } else {
            player.activeSubtitleTrack = -1
            subs.clear()
            osd(qsTr("Sous-titres désactivés"))
        }
    }

    function cycleSubtitles() {
        const all = [{ kind: "off", index: 0 }]
        for (let i = 0; i < embeddedSubtitles.length; ++i)
            all.push({ kind: "embedded", index: i })
        for (let i = 0; i < externalSubtitles.length; ++i)
            all.push({ kind: "external", index: i })
        const at = all.findIndex(entry => entry.kind === subtitleKind && entry.index === subtitleIndex)
        const next = all[(at + 1) % all.length]
        selectSubtitle(next.kind, next.index)
    }

    function shiftSubtitles(delta) {
        subtitleDelay = delta === 0 ? 0 : subtitleDelay + delta
        osd(qsTr("Décalage des sous-titres : %1 s").arg((subtitleDelay / 1000).toFixed(1)))
    }

    function addSubtitleFile(file) {
        const list = externalSubtitles.slice()
        let index = list.findIndex(entry => entry.url.toString() === file.toString())
        if (index < 0) {
            list.push({ name: folders.name(file), url: file })
            index = list.length - 1
            externalSubtitles = list
        }
        selectSubtitle("external", index)
    }

    // Sous-titres rangés à côté du média : le premier est affiché
    function loadSubtitlesFor(url) {
        subs.clear()
        player.activeSubtitleTrack = -1
        subtitleKind = "off"
        subtitleIndex = 0
        externalSubtitles = Array.from(folders.subtitlesFor(url))
        if (externalSubtitles.length > 0) {
            const french = externalSubtitles.findIndex(entry => /(^|[^a-z])(fr|fre|fra|french|fran)/i.test(entry.name))
            selectSubtitle("external", Math.max(0, french))
        }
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

    // Message bref sur l'écran
    function osd(text) {
        message.text = text
        messageTimer.restart()
    }

    function showPanel(tab) {
        panelTab = tab
        panelOpen = true
        wake()
    }

    function togglePanel(tab) {
        if (panelOpen && panelTab === tab)
            panelOpen = false
        else
            showPanel(tab)
    }

    function format(milliseconds) {
        const total = Math.max(0, Math.floor(milliseconds / 1000))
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
    // Plein écran : l'image seule, sans barre de titre
    chrome: !fullScreen

    Component.onCompleted: open(initialMedia)

    onFullScreenChanged: wake()

    Settings {
        id: settings

        category: "Media"
        property real volume: 1
        property bool muted: false
        property string repeatMode: "off"
        property bool shuffle: false
        property real subtitleScale: 1
        property string audioDevice: ""
    }

    MediaFolder { id: folders }

    SubtitleFile { id: subs }

    MediaDevices { id: devices }

    MediaPlayer {
        id: player

        videoOutput: video
        audioOutput: AudioOutput {
            volume: settings.volume
            muted: settings.muted
            device: devices.audioOutputs.find(d => d.description === window.audioDeviceId)
                ?? devices.defaultAudioOutput
        }
        onErrorOccurred: (error, errorString) => window.notice = qsTr("Impossible de lire ce fichier.")
            + (errorString !== "" ? "\n" + errorString : "")
        onMediaStatusChanged: {
            if (mediaStatus === MediaPlayer.EndOfMedia)
                Qt.callLater(window.advance)
        }
        // Portion répétée
        onPositionChanged: {
            if (window.loopB >= 0 && position >= window.loopB)
                position = window.loopA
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
        onNextRequested: window.skip(1)
        onPreviousRequested: window.skip(-1)
        onSeekRequested: position => window.seekTo(position)
        onVolumeRequested: volume => window.setVolume(volume)
        onOpenRequested: url => window.open([url])
        onRaiseRequested: {
            window.show()
            window.requestActivate()
        }
        onQuitRequested: window.close()
        onFullscreenToggleRequested: window.toggleFullScreen()
        onSubtitlesCycleRequested: window.cycleSubtitles()
    }

    Timer {
        id: idle

        property bool expired: false

        interval: 2500
        onTriggered: expired = true
    }

    Timer {
        id: messageTimer

        interval: 1600
        onTriggered: message.text = ""
    }

    MediaOpenDialog {
        id: fileDialog

        anchors.centerIn: Overlay.overlay
        width: Math.min(640, window.width - 40)
        height: Math.min(500, window.height - 40)
        onChosen: file => {
            if (subtitles)
                window.addSubtitleFile(file)
            else
                window.open([file])
        }
    }

    NDialog {
        id: addressDialog

        anchors.centerIn: Overlay.overlay
        width: Math.min(520, window.width - 40)
        title: qsTr("Ouvrir une adresse réseau")
        modal: true
        standardButtons: Dialog.Open | Dialog.Cancel
        onOpened: {
            address.text = ""
            address.forceActiveFocus()
        }
        onAccepted: {
            const text = address.text.trim()
            if (text !== "")
                window.open([text.startsWith("/") ? "file://" + text : text])
        }

        contentItem: NTextField {
            id: address

            placeholderText: qsTr("https://… ou rtsp://… (flux, radio, vidéo)")
            Accessible.name: qsTr("Adresse du média")
            onAccepted: addressDialog.accept()
        }
    }

    readonly property bool dialogOpen: fileDialog.visible || addressDialog.visible

    component Key: Shortcut {
        enabled: !window.dialogOpen && !menu.visible && !window.typing
    }

    Shortcut { sequences: [StandardKey.Open]; enabled: !window.dialogOpen; onActivated: window.openDialog() }
    Shortcut { sequence: "Ctrl+U"; enabled: !window.dialogOpen; onActivated: addressDialog.open() }
    Shortcut { sequences: [StandardKey.Quit, StandardKey.Close]; onActivated: window.close() }
    Key { sequence: "Space"; onActivated: window.togglePlay() }
    Key { sequence: "S"; onActivated: window.stopPlayback() }
    Key { sequence: "Left"; onActivated: window.jump(-5000) }
    Key { sequence: "Right"; onActivated: window.jump(5000) }
    Key { sequence: "Shift+Left"; onActivated: window.jump(-1000) }
    Key { sequence: "Shift+Right"; onActivated: window.jump(1000) }
    Key { sequence: "Ctrl+Left"; onActivated: window.jump(-30000) }
    Key { sequence: "Ctrl+Right"; onActivated: window.jump(30000) }
    Key { sequence: "Up"; onActivated: window.setVolume(settings.volume + 0.05) }
    Key { sequence: "Down"; onActivated: window.setVolume(settings.volume - 0.05) }
    Key { sequence: "M"; onActivated: window.toggleMute() }
    Key { sequence: "N"; onActivated: window.skip(1) }
    Key { sequence: "P"; onActivated: window.skip(-1) }
    Key { sequence: "]"; onActivated: window.stepSpeed(1) }
    Key { sequence: "["; onActivated: window.stepSpeed(-1) }
    Key { sequence: "="; onActivated: window.setSpeed(1) }
    Key { sequence: "V"; onActivated: window.cycleSubtitles() }
    Key { sequence: "B"; onActivated: window.cycleAudio() }
    Key { sequence: "G"; onActivated: window.shiftSubtitles(-100) }
    Key { sequence: "H"; onActivated: window.shiftSubtitles(100) }
    Key { sequence: "A"; onActivated: window.cycleFit() }
    Key { sequence: "L"; onActivated: window.cycleLoop() }
    Key { sequence: "R"; onActivated: window.cycleRepeat() }
    Key { sequence: "Ctrl+R"; onActivated: window.setRotation((window.videoRotation + 90) % 360) }
    Key { sequence: "Ctrl+L"; onActivated: window.togglePanel("playlist") }
    Key { sequence: "I"; onActivated: window.togglePanel("video") }
    Key { sequences: ["F", "F11"]; onActivated: window.toggleFullScreen() }
    Key {
        sequence: "Escape"
        enabled: !window.dialogOpen && !menu.visible && (window.fullScreen || window.panelOpen)
        onActivated: {
            if (window.panelOpen)
                window.panelOpen = false
            else
                window.showNormal()
        }
    }
    // Chiffres : saut à 0 %, 10 % … 90 % de la durée
    Instantiator {
        model: 10

        delegate: Key {
            required property int index

            sequence: String(index)
            onActivated: window.seekTo(player.duration * index / 10)
        }
    }

    headerItems: NWindowButton {
        id: menuButton

        iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
        flat: true
        Accessible.name: qsTr("Menu de Nashi Media")
        onClicked: window.toggleMenu(menuButton)
    }

    // Menu de l'app : ouvrir et accès aux réglages du lecteur
    Popup {
        id: menu

        width: 270
        margins: 8
        padding: 10
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        background: Rectangle {
            radius: Theme.radiusMenu
            color: Theme.panelColor
            border.color: Theme.withAlpha(Theme.textColor, 0.12)
        }

        component Entry: NMenuItem {
            Layout.fillWidth: true
        }

        contentItem: ColumnLayout {
            spacing: 2

            NButton {
                Layout.fillWidth: true
                Layout.bottomMargin: 4
                primary: true
                text: qsTr("+ Ouvrir un média")
                onClicked: {
                    menu.close()
                    window.openDialog()
                }
            }
            Entry {
                text: qsTr("Ouvrir une adresse réseau…")
                onClicked: {
                    menu.close()
                    addressDialog.open()
                }
            }
            Entry {
                text: qsTr("Ajouter des sous-titres…")
                onClicked: {
                    menu.close()
                    window.openSubtitleDialog()
                }
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.topMargin: 4
                Layout.bottomMargin: 4
                implicitHeight: 1
                color: Theme.borderColor
            }
            Entry {
                text: qsTr("Playlist (%1)").arg(window.playlist.length)
                onClicked: {
                    menu.close()
                    window.showPanel("playlist")
                }
            }
            Entry {
                text: qsTr("Piste audio")
                onClicked: {
                    menu.close()
                    window.showPanel("audio")
                }
            }
            Entry {
                text: qsTr("Sous-titres")
                onClicked: {
                    menu.close()
                    window.showPanel("subtitles")
                }
            }
            Entry {
                text: qsTr("Vitesse, image et informations")
                onClicked: {
                    menu.close()
                    window.showPanel("video")
                }
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.topMargin: 4
                Layout.bottomMargin: 4
                implicitHeight: 1
                color: Theme.borderColor
            }
            Entry {
                text: qsTr("Lecture aléatoire")
                checkable: true
                checked: window.shuffle
                onClicked: window.toggleShuffle()
            }
            Entry {
                text: window.repeatMode === "off" ? qsTr("Répéter : non")
                    : window.repeatMode === "all" ? qsTr("Répéter : la playlist") : qsTr("Répéter : le média")
                onClicked: window.cycleRepeat()
            }
            Entry {
                text: window.fullScreen ? qsTr("Quitter le plein écran") : qsTr("Plein écran")
                onClicked: {
                    menu.close()
                    window.toggleFullScreen()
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
        color: window.fullScreen ? "#000000" : "#08090d"
        clip: true

        VideoOutput {
            id: video

            anchors.fill: parent
            visible: window.hasMedia && player.hasVideo
            orientation: window.videoRotation
            fillMode: window.fitMode === "fill" ? VideoOutput.PreserveAspectCrop
                : window.fitMode === "stretch" ? VideoOutput.Stretch : VideoOutput.PreserveAspectFit
        }

        HoverHandler {
            // Pendant une vidéo, Qt redonne le survol à chaque image même si
            // la souris ne bouge pas : seul un vrai déplacement réveille les
            // commandes
            property point last

            cursorShape: window.controlsShown ? Qt.ArrowCursor : Qt.BlankCursor
            onPointChanged: {
                const at = point.scenePosition
                if (Math.abs(at.x - last.x) < 1 && Math.abs(at.y - last.y) < 1)
                    return
                last = at
                window.wake()
            }
        }

        // Clic : lecture ou pause ; double-clic : plein écran
        TapHandler {
            onSingleTapped: {
                if (window.panelOpen)
                    window.panelOpen = false
                else if (window.hasMedia)
                    window.togglePlay()
            }
            onDoubleTapped: window.toggleFullScreen()
        }

        // Molette : volume
        WheelHandler {
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            onWheel: event => window.setVolume(settings.volume + (event.angleDelta.y > 0 ? 0.05 : -0.05))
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
                    : window.hasMedia ? window.artist || qsTr("Lecture audio")
                    : qsTr("Ouvrez une vidéo ou un fichier audio.")
                color: "#bcbcc8"
                font.pixelSize: Theme.fontBody
            }
            NButton {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: !window.hasMedia
                primary: true
                text: qsTr("+ Ouvrir un média")
                onClicked: window.openDialog()
            }
        }

        // Sous-titres des fichiers externes (ceux des fichiers vidéo sont
        // dessinés par VideoOutput) et paroles
        Text {
            visible: text !== ""
            anchors {
                horizontalCenter: parent.horizontalCenter
                bottom: parent.bottom
                bottomMargin: window.controlsShown ? controls.height + 40 : 36
            }
            width: Math.min(parent.width - 48, implicitWidth)
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            textFormat: Text.StyledText
            text: window.subtitleText
            color: "#ffffff"
            style: Text.Outline
            styleColor: "#000000"
            font.pixelSize: Math.max(16, Math.round(stage.height / 24 * settings.subtitleScale))
            font.bold: true

            Behavior on anchors.bottomMargin {
                NumberAnimation { duration: Theme.motionFast }
            }
        }

        // Retour d'une action (volume, vitesse, piste…)
        Rectangle {
            anchors {
                left: parent.left
                top: parent.top
                margins: 18
            }
            visible: message.text !== ""
            width: message.implicitWidth + 28
            height: message.implicitHeight + 16
            radius: height / 2
            color: "#d929292d"
            border.color: "#16ffffff"

            Text {
                id: message

                anchors.centerIn: parent
                color: "#ffffff"
                font.pixelSize: Theme.fontBody
            }
        }

        // ========================================================
        // Plein écran : titre et sortie en haut
        // ========================================================

        Rectangle {
            id: topBar

            visible: window.fullScreen
            anchors {
                left: parent.left
                right: parent.right
                top: parent.top
            }
            height: 90
            opacity: window.controlsShown ? 1 : 0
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
                text: window.hasMedia ? window.trackTitle : "Nashi Media"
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
                onClicked: window.showNormal()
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

        // Panneau latéral, au-dessus des commandes
        Loader {
            id: panelLoader

            anchors {
                right: parent.right
                top: parent.top
                bottom: controls.top
                topMargin: window.fullScreen ? 70 : 14
                rightMargin: 14
                bottomMargin: 14
            }
            width: Math.min(380, stage.width - 28)
            active: window.panelOpen || opacity > 0
            opacity: window.panelOpen && window.controlsShown ? 1 : 0
            visible: opacity > 0

            Behavior on opacity {
                NumberAnimation { duration: Theme.motionFast }
            }

            sourceComponent: MediaPanel {
                host: window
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
                Accessible.name: qsTr("Position de lecture")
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

                    // Portion répétée
                    Rectangle {
                        visible: window.loopA >= 0 && player.duration > 0
                        x: window.loopA / Math.max(1, player.duration) * parent.width
                        width: (window.loopB >= 0 ? window.loopB : window.loopA + 400)
                            / Math.max(1, player.duration) * parent.width - x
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
                        label: qsTr("Précédent (P)")
                        enabled: window.playlist.length > 1
                        onClicked: window.skip(-1)
                    }
                    MediaButton {
                        glyph: window.playing ? "pause" : "play"
                        label: window.playing ? qsTr("Pause (Espace)") : qsTr("Lecture (Espace)")
                        highlighted: true
                        onClicked: window.togglePlay()
                    }
                    MediaButton {
                        glyph: "next"
                        label: qsTr("Suivant (N)")
                        enabled: window.playlist.length > 1
                        onClicked: window.skip(1)
                    }
                }

                Pill {
                    MediaButton {
                        glyph: settings.muted || settings.volume === 0 ? "mute" : "volume"
                        label: settings.muted ? qsTr("Réactiver le son (M)") : qsTr("Couper le son (M)")
                        onClicked: window.toggleMute()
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
                        Accessible.name: qsTr("Volume")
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
                    opacity: window.compact || window.fullScreen ? 0 : 1
                    text: window.hasMedia ? window.trackTitle : qsTr("Aucun média")
                    color: "#dddddd"
                    font.pixelSize: Theme.fontSmall
                }

                Pill {
                    MediaButton {
                        visible: window.speed !== 1
                        implicitWidth: speedLabel.implicitWidth + 16
                        label: qsTr("Vitesse %1× — rétablir (=)").arg(window.speed)
                        onClicked: window.setSpeed(1)

                        Text {
                            id: speedLabel

                            anchors.centerIn: parent
                            text: window.speed + "×"
                            color: Theme.accentColor
                            font.pixelSize: Theme.fontSmall
                            font.bold: true
                        }
                    }
                    MediaButton {
                        glyph: "subtitles"
                        active: window.subtitleKind !== "off"
                        label: qsTr("Sous-titres (V)")
                        onClicked: window.togglePanel("subtitles")
                    }
                    MediaButton {
                        glyph: "tracks"
                        active: window.audioList.length > 1
                        label: qsTr("Pistes audio (B)")
                        onClicked: window.togglePanel("audio")
                    }
                    MediaButton {
                        glyph: "speed"
                        visible: !window.compact
                        active: window.loopA >= 0
                        label: qsTr("Vitesse, image, informations (I)")
                        onClicked: window.togglePanel("video")
                    }
                    MediaButton {
                        glyph: "playlist"
                        active: window.panelOpen && window.panelTab === "playlist"
                        label: qsTr("Playlist (Ctrl+L)")
                        onClicked: window.togglePanel("playlist")
                    }
                    MediaButton {
                        glyph: "add"
                        visible: !window.compact
                        label: qsTr("Ouvrir un média (Ctrl+O)")
                        onClicked: window.openDialog()
                    }
                    MediaButton {
                        glyph: window.fullScreen ? "exit-fullscreen" : "fullscreen"
                        label: window.fullScreen ? qsTr("Quitter le plein écran (F)") : qsTr("Plein écran (F)")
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
