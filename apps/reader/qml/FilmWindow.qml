pragma ComponentBehavior: Bound

import QtCore
import QtMultimedia
import QtQuick
import QtQuick.Controls
import QtQuick.Effects
import QtQuick.Layouts
import QtQuick.Window
import NashiKit
import NashiReader

// Maquette Nashi DE : écran sombre arrondi, commandes flottantes en
// pastilles, « Ouvrir » et playlist dans le menu de l'app
NWindow {
    id: window

    required property var initialMedia
    // La liste de lecture, à partir de ce qui joue
    readonly property var openItems: hasMedia
        ? Array.from(playlist).slice(current).concat(Array.from(playlist).slice(0, current)) : []

    // L'anneau de temps plutôt que l'écran du lecteur ; une vidéo garde l'écran
    readonly property bool ringShown: false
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
        || controls.hovered || menu.visible || controls.seeking || panelOpen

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
        // Pages et images : chacune dans sa propre surface
        const others = ReaderFiles.others(urls, "film")
        if (others.length > 0) {
            ReaderFiles.route(others)
            const kept = others.map(url => url.toString())
            urls = Array.from(urls).filter(url => !kept.includes(url.toString()))
        }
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

    function openAddressDialog() {
        addressDialog.open()
    }

    function openSubtitleDialog() {
        fileDialog.subtitles = true
        if (hasMedia && source.toString().startsWith("file:"))
            fileDialog.folder = folders.parentFolder(source.toString() + "/x")
        fileDialog.open()
    }

    // ---- Reprendre où l'on en était ----

    // L'instant à retrouver dès que le fichier le permet
    property real resumeAt: 0

    function rememberPosition() {
        if (resumeAt === 0 && player.source.toString() !== "")
            Positions.setTime(player.source, player.position, player.duration)
    }

    function applyResume() {
        if (resumeAt <= 0 || !player.seekable || player.duration <= 0)
            return
        const at = resumeAt
        resumeAt = 0
        seekTo(at)
        osd(qsTr("Reprise à %1").arg(format(at)))
    }

    Timer {
        interval: 5000
        repeat: true
        running: window.playing
        onTriggered: window.rememberPosition()
    }

    onClosing: rememberPosition()

    // La liste boucle aux deux bouts
    function playAt(index) {
        if (playlist.length === 0)
            return
        rememberPosition()
        notice = ""
        current = (index + playlist.length) % playlist.length
        if (shuffle && !played.includes(current))
            played.push(current)
        chosenAudio = -1
        player.stop()
        // Rouvrir le même fichier le relit depuis le début
        player.source = ""
        resumeAt = Positions.time(source)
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
        rememberPosition()
        resumeAt = 0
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

    title: hasMedia ? qsTr("%1 — Lecteur").arg(trackTitle) : qsTr("Lecteur")
    iconSource: "qrc:/nashi/icons/org.nashi.Reader.svg"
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
            if (mediaStatus === MediaPlayer.EndOfMedia) {
                // Fini : la prochaine fois, depuis le début
                Positions.setTime(source, duration, duration)
                Qt.callLater(window.advance)
            }
        }
        onSeekableChanged: Qt.callLater(window.applyResume)
        onDurationChanged: Qt.callLater(window.applyResume)
        onPlaybackStateChanged: if (playbackState === MediaPlayer.PausedState) window.rememberPosition()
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

    // Le contrôle éphémère du bureau (« lecture ») : la position dans le film,
    // et deux sauts. Le bureau les ajoute à la lecture en cours.
    AppControls {
        name: "lecture"
        title: qsTr("Lecture")
        active: window.active
        parts: window.hasMedia && player.duration > 0 && player.seekable ? [
            {
                type: "level",
                id: "position",
                label: qsTr("Position"),
                value: Math.round(100 * player.position / player.duration),
                text: window.format(player.position) + " / " + window.format(player.duration),
                set: "seek"
            },
            {
                type: "info",
                id: "jump",
                label: qsTr("saut"),
                text: qsTr("encore %1").arg(window.format(player.duration - player.position)),
                actions: [
                    { label: qsTr("− 10 s"), kind: "jump", value: "-10000" },
                    { label: qsTr("+ 10 s"), kind: "jump", value: "10000" }
                ]
            }
        ] : []
        onActivated: (kind, value) => {
            if (kind === "seek")
                window.seekTo(Math.round(player.duration * Number(value) / 100))
            else if (kind === "jump")
                window.jump(Number(value))
        }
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
    Shortcut { sequence: "Ctrl+U"; enabled: !window.dialogOpen; onActivated: window.openAddressDialog() }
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

    headerItems: [
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu du Lecteur")
            onClicked: window.toggleMenu(menuButton)
        }
    ]

    // Menu de l'app : ouvrir et accès aux réglages du lecteur
    MediaMenu {
        id: menu

        host: window
    }


    // Écran, sombre dans les deux thèmes
    Rectangle {
        id: stage

        visible: !window.ringShown

        anchors.fill: parent
        color: window.fullScreen ? "#000000" : "#060606"
        clip: true

        // Les coins du bas suivent les arrondis de la fenêtre ; le haut,
        // sous la barre de titre, reste droit
        layer.enabled: window.cornerRadius > 0
        layer.effect: MultiEffect {
            maskEnabled: true
            maskSource: cornerMask
        }

        Item {
            id: cornerMask

            visible: false
            layer.enabled: true
            width: stage.width
            height: stage.height

            // Rentré de 1 px : le noir reste sous le liseré de la fenêtre, sans
            // frange au bord des coins
            Rectangle {
                x: 1
                y: -window.cornerRadius * 2
                width: parent.width - 2
                height: parent.height + window.cornerRadius * 2 - 1
                radius: window.cornerRadius - 1
            }
        }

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
        MediaWelcome {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: -50
            width: parent.width - 48
            visible: !video.visible || window.notice !== ""
            host: window
            coverUrl: mpris.coverUrl
            area: Qt.size(stage.width, stage.height)
        }

        // Sous-titres des fichiers externes (ceux des fichiers vidéo sont
        // dessinés par VideoOutput) et paroles
        Text {
            visible: text !== ""
            anchors {
                horizontalCenter: parent.horizontalCenter
                bottom: parent.bottom
                bottomMargin: window.controlsShown ? controls.height + 64 : stage.height * 0.12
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

        // Retour d'une action (volume, vitesse, piste…) : quelques mots
        // pâles dans le coin
        Text {
            id: message

            anchors {
                left: parent.left
                top: parent.top
                leftMargin: 24
                topMargin: window.fullScreen ? 24 : 16
            }
            visible: text !== ""
            color: "#cfcdc8"
            style: Text.Raised
            styleColor: "#66000000"
            font.pixelSize: Theme.fontBody
        }

        // ========================================================
        // Plein écran : titre et sortie en haut
        // ========================================================

        MediaTopBar {
            id: topBar

            visible: window.fullScreen
            anchors {
                left: parent.left
                right: parent.right
                top: parent.top
            }
            opacity: window.controlsShown ? 1 : 0
            host: window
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
            // Juste assez d'ombre pour lire les mots sur une image claire
            height: controls.height + 90
            opacity: controls.opacity
            gradient: Gradient {
                GradientStop { position: 0; color: "transparent" }
                GradientStop { position: 1; color: "#88000000" }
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

        MediaControls {
            id: controls

            // Comme la maquette : au milieu, à distance des bords
            anchors {
                left: parent.left
                right: parent.right
                bottom: parent.bottom
                leftMargin: Math.max(24, stage.width * 0.12)
                rightMargin: Math.max(24, stage.width * 0.12)
                bottomMargin: window.fullScreen ? 56 : 36
            }
            opacity: window.controlsShown ? 1 : 0
            enabled: window.controlsShown
            host: window
            mediaPlayer: player
            playerSettings: settings

            Behavior on opacity {
                NumberAnimation { duration: Theme.motionSlow }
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
