import QtMultimedia
import QtQuick
import NashiReader

// Les pistes audio, la sortie du son et les sous-titres d'un média : ce qu'il y
// a, ce qui est choisi
Item {
    required property MediaPlayer mediaPlayer
    required property MediaFolder mediaFolder
    // Les réglages gardés : audioDevice
    required property var playerSettings

    // Quelques mots à montrer sur l'écran
    signal said(string text)

    readonly property var audioList: {
        const tracks = mediaPlayer.audioTracks
        const names = []
        for (let i = 0; i < tracks.length; ++i)
            names.push(trackLabel(tracks[i], i, qsTr("Piste audio")))
        return names
    }
    // Piste choisie ici : le lecteur ne signale pas toujours le changement
    property int chosenAudio: -1
    readonly property int activeAudio: chosenAudio >= 0 ? chosenAudio : Math.max(0, mediaPlayer.activeAudioTrack)
    readonly property var audioDevices: devices.audioOutputs.map(device => ({
        id: device.description,
        description: device.description + (device.isDefault ? " " + qsTr("(par défaut)") : "")
    }))
    readonly property string audioDeviceId: {
        if (playerSettings.audioDevice !== "" && devices.audioOutputs.some(d => d.description === playerSettings.audioDevice))
            return playerSettings.audioDevice
        const found = devices.audioOutputs.find(d => d.isDefault)
        return found ? found.description : ""
    }

    // Celle qu'on entend
    readonly property var output: devices.audioOutputs.find(d => d.description === audioDeviceId)
        ?? devices.defaultAudioOutput

    // Sous-titres : « off », « embedded » (dans le fichier) ou « external »
    property string subtitleKind: "off"
    property int subtitleIndex: 0
    property var externalSubtitles: []
    property int subtitleDelay: 0
    readonly property var embeddedSubtitles: {
        const tracks = mediaPlayer.subtitleTracks
        const names = []
        for (let i = 0; i < tracks.length; ++i)
            names.push(trackLabel(tracks[i], i, qsTr("Sous-titres")))
        return names
    }
    readonly property string subtitleText: subs.loaded && subtitleKind === "external"
        ? subs.textAt(mediaPlayer.position - subtitleDelay) : ""

    function trackLabel(meta, index, fallback) {
        const language = mediaFolder.languageName(meta.value(MediaMetaData.Language) || 0)
        const title = meta.stringValue(MediaMetaData.Title)
        const parts = []
        if (language !== "")
            parts.push(language.charAt(0).toUpperCase() + language.slice(1))
        if (title !== "" && title.toLowerCase() !== language.toLowerCase())
            parts.push(title)
        return (index + 1) + ". " + (parts.length > 0 ? parts.join(" — ") : fallback)
    }

    function selectAudio(index) {
        chosenAudio = index
        mediaPlayer.activeAudioTrack = index
        said(qsTr("Audio : %1").arg(audioList[index] ?? ""))
    }

    function cycleAudio() {
        if (audioList.length < 2) {
            said(qsTr("Une seule piste audio"))
            return
        }
        selectAudio((activeAudio + 1) % audioList.length)
    }

    function selectAudioDevice(id) {
        playerSettings.audioDevice = id
        said(qsTr("Sortie : %1").arg(id))
    }

    function selectSubtitle(kind, index) {
        subtitleKind = kind
        subtitleIndex = index
        if (kind === "embedded") {
            subs.clear()
            mediaPlayer.activeSubtitleTrack = index
            said(qsTr("Sous-titres : %1").arg(embeddedSubtitles[index]))
        } else if (kind === "external") {
            mediaPlayer.activeSubtitleTrack = -1
            if (!subs.load(externalSubtitles[index].url)) {
                subtitleKind = "off"
                said(qsTr("Sous-titres illisibles"))
                return
            }
            said(qsTr("Sous-titres : %1").arg(externalSubtitles[index].name))
        } else {
            mediaPlayer.activeSubtitleTrack = -1
            subs.clear()
            said(qsTr("Sous-titres désactivés"))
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
        said(qsTr("Décalage des sous-titres : %1 s").arg((subtitleDelay / 1000).toFixed(1)))
    }

    function addSubtitleFile(file) {
        const list = externalSubtitles.slice()
        let index = list.findIndex(entry => entry.url.toString() === file.toString())
        if (index < 0) {
            list.push({ name: mediaFolder.name(file), url: file })
            index = list.length - 1
            externalSubtitles = list
        }
        selectSubtitle("external", index)
    }

    // Sous-titres rangés à côté du média : le premier est affiché
    function loadSubtitlesFor(url) {
        subs.clear()
        mediaPlayer.activeSubtitleTrack = -1
        subtitleKind = "off"
        subtitleIndex = 0
        externalSubtitles = Array.from(mediaFolder.subtitlesFor(url))
        if (externalSubtitles.length > 0) {
            const french = externalSubtitles.findIndex(entry => /(^|[^a-z])(fr|fre|fra|french|fran)/i.test(entry.name))
            selectSubtitle("external", Math.max(0, french))
        }
    }

    function forget() {
        subs.clear()
        externalSubtitles = []
        subtitleKind = "off"
    }

    SubtitleFile { id: subs }

    MediaDevices { id: devices }
}
