pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

// Panneau latéral du lecteur : playlist, pistes audio, sous-titres,
// vitesse et affichage. Calme, et sombre dans les deux thèmes comme l'écran :
// du papier sombre, des mots ; le choisi à l'encre, souligné de lumière.
Rectangle {
    id: panel

    // La fenêtre (Main.qml) : l'état et les actions du lecteur
    required property var host

    // Un champ de saisie a le focus : les raccourcis lettres se taisent
    readonly property bool typing: filter.activeFocus

    readonly property var tabs: [
        { id: "playlist", text: qsTr("playlist") },
        { id: "audio", text: qsTr("audio") },
        { id: "subtitles", text: qsTr("sous-titres") },
        { id: "video", text: qsTr("vidéo") }
    ]
    readonly property color softText: "#9d9b95"
    readonly property color inkText: "#ecebe8"

    radius: Theme.radiusMenu
    color: "#f2131314"
    border.color: "#2a2a2b"

    // Un clic dans le panneau ne doit ni mettre en pause ni plein écran
    TapHandler { gesturePolicy: TapHandler.ReleaseWithinBounds }
    WheelHandler { acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad; onWheel: event => event.accepted = true }

    // Un mot qu'on touche ; « on » : à l'encre, souligné de lumière
    component Chip: AbstractButton {
        id: chip

        property bool on: false

        implicitHeight: 30
        implicitWidth: label.implicitWidth + 4
        hoverEnabled: true
        focusPolicy: Qt.TabFocus
        Accessible.name: text

        contentItem: Text {
            id: label

            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: chip.text
            color: chip.on || chip.hovered || chip.visualFocus ? panel.inkText : panel.softText
            font.pixelSize: Theme.fontSmall
        }
        background: Item {
            Rectangle {
                anchors { left: parent.left; right: parent.right; bottom: parent.bottom; bottomMargin: 3 }
                height: 1
                visible: chip.on
                color: Theme.accentColor
            }
        }
    }

    // Choix exclusif dans une liste : un point de lumière devant le choisi
    component Choice: AbstractButton {
        id: choice

        property bool on: false

        Layout.fillWidth: true
        implicitHeight: 34
        hoverEnabled: true
        focusPolicy: Qt.TabFocus
        Accessible.name: text

        contentItem: RowLayout {
            spacing: 10

            Rectangle {
                Layout.preferredWidth: 6
                Layout.preferredHeight: 6
                radius: 3
                color: choice.on ? Theme.accentColor : "transparent"
            }
            Text {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                elide: Text.ElideRight
                text: choice.text
                color: choice.on || choice.hovered || choice.visualFocus ? panel.inkText : panel.softText
                font.pixelSize: Theme.fontBody
            }
        }
        background: Item {}
    }

    component Section: Text {
        Layout.fillWidth: true
        Layout.topMargin: 10
        color: "#64625e"
        font.pixelSize: Theme.fontSmall
    }

    component Hint: Text {
        Layout.fillWidth: true
        wrapMode: Text.Wrap
        color: panel.softText
        font.pixelSize: Theme.fontSmall
    }

    ColumnLayout {
        anchors {
            fill: parent
            margins: 14
        }
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 4

            Repeater {
                model: panel.tabs

                delegate: Chip {
                    required property var modelData

                    Layout.fillWidth: true
                    implicitWidth: 0
                    text: modelData.text
                    on: panel.host.panelTab === modelData.id
                    onClicked: panel.host.panelTab = modelData.id
                }
            }
            MediaButton {
                glyph: "close"
                glyphSize: 16
                label: qsTr("Fermer le panneau (Échap)")
                onClicked: panel.host.panelOpen = false
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: panel.tabs.findIndex(tab => tab.id === panel.host.panelTab)

            // ====================================================
            // Playlist
            // ====================================================

            ColumnLayout {
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Chip {
                        text: qsTr("ajoute")
                        onClicked: panel.host.openDialog()
                    }
                    Item { Layout.fillWidth: true }
                    MediaButton {
                        glyph: "shuffle"
                        active: panel.host.shuffle
                        label: panel.host.shuffle ? qsTr("Lecture aléatoire : oui (S)") : qsTr("Lecture aléatoire : non (S)")
                        onClicked: panel.host.toggleShuffle()
                    }
                    MediaButton {
                        glyph: panel.host.repeatMode === "one" ? "repeat-one" : "repeat"
                        active: panel.host.repeatMode !== "off"
                        label: panel.host.repeatMode === "off" ? qsTr("Répéter : non (R)")
                            : panel.host.repeatMode === "all" ? qsTr("Répéter la playlist (R)") : qsTr("Répéter le média (R)")
                        onClicked: panel.host.cycleRepeat()
                    }
                    MediaButton {
                        glyph: "trash"
                        enabled: panel.host.playlist.length > 0
                        label: qsTr("Vider la playlist")
                        onClicked: panel.host.clearPlaylist()
                    }
                }

                NTextField {
                    id: filter

                    Layout.fillWidth: true
                    implicitHeight: 36
                    placeholderText: qsTr("Filtrer la playlist")
                    visible: panel.host.playlist.length > 6 || text !== ""
                    Accessible.name: qsTr("Filtrer la playlist")
                    Keys.onEscapePressed: {
                        text = ""
                        focus = false
                    }
                }

                ListView {
                    id: list

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    spacing: 2
                    ScrollBar.vertical: NScrollBar {}
                    model: {
                        const needle = filter.text.toLowerCase()
                        const rows = panel.host.playlist.map((url, index) => ({
                            url: url, index: index, title: panel.host.itemTitle(url)
                        }))
                        return needle === "" ? rows : rows.filter(row => row.title.toLowerCase().includes(needle))
                    }

                    onCountChanged: positionViewAtIndex(Math.max(0, panel.host.current), ListView.Contain)

                    delegate: Rectangle {
                        id: row

                        required property var modelData
                        readonly property bool playing: modelData.index === panel.host.current
                        readonly property bool hot: rowHover.hovered || Theme.within(Window.activeFocusItem, row)

                        width: list.width
                        height: 40
                        radius: Theme.radiusSmall
                        color: hot ? "#0cffffff" : "transparent"

                        HoverHandler { id: rowHover }
                        NPress {
                            reach: 0
                            name: row.modelData.title
                            onClicked: panel.host.playAt(row.modelData.index)
                        }

                        RowLayout {
                            anchors {
                                fill: parent
                                leftMargin: 10
                                rightMargin: 6
                            }
                            spacing: 8

                            Text {
                                Layout.preferredWidth: 22
                                horizontalAlignment: Text.AlignRight
                                text: row.playing ? "•" : row.modelData.index + 1
                                color: row.playing ? Theme.accentColor : "#64625e"
                                font.pixelSize: Theme.fontSmall
                                font.features: ({ "tnum": 1 })
                            }
                            Text {
                                Layout.fillWidth: true
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                text: row.modelData.title
                                color: row.playing || row.hot ? panel.inkText : panel.softText
                                font.pixelSize: Theme.fontBody
                            }
                            Row {
                                visible: row.hot
                                spacing: 0

                                MediaButton {
                                    glyph: "up"
                                    glyphSize: 16
                                    implicitWidth: 28
                                    implicitHeight: 28
                                    enabled: row.modelData.index > 0 && filter.text === ""
                                    label: qsTr("Monter")
                                    onClicked: panel.host.moveItem(row.modelData.index, row.modelData.index - 1)
                                }
                                MediaButton {
                                    glyph: "down"
                                    glyphSize: 16
                                    implicitWidth: 28
                                    implicitHeight: 28
                                    enabled: row.modelData.index < panel.host.playlist.length - 1 && filter.text === ""
                                    label: qsTr("Descendre")
                                    onClicked: panel.host.moveItem(row.modelData.index, row.modelData.index + 1)
                                }
                                MediaButton {
                                    glyph: "close"
                                    glyphSize: 16
                                    implicitWidth: 28
                                    implicitHeight: 28
                                    label: qsTr("Retirer de la playlist")
                                    onClicked: panel.host.removeItem(row.modelData.index)
                                }
                            }
                        }
                    }

                    Text {
                        anchors.centerIn: parent
                        width: parent.width - 30
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.Wrap
                        visible: list.count === 0
                        text: panel.host.playlist.length === 0
                            ? qsTr("La playlist est vide.\nGlissez des fichiers ici ou ajoutez-en.")
                            : qsTr("Aucun résultat")
                        color: panel.softText
                        font.pixelSize: Theme.fontSmall
                    }
                }

                Text {
                    Layout.fillWidth: true
                    visible: panel.host.playlist.length > 0
                    text: qsTr("%n élément(s)", "", panel.host.playlist.length)
                    color: panel.softText
                    font.pixelSize: Theme.fontSmall
                }
            }

            // ====================================================
            // Audio
            // ====================================================

            Flickable {
                contentHeight: audioColumn.implicitHeight
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: NScrollBar {}

                ColumnLayout {
                    id: audioColumn

                    width: parent.width
                    spacing: 2

                    Section { text: qsTr("Piste audio (B)") }
                    Hint {
                        visible: panel.host.tracks.audioList.length === 0
                        text: panel.host.hasMedia ? qsTr("Ce média n’a qu’une seule piste audio.") : qsTr("Aucun média.")
                    }
                    Repeater {
                        model: panel.host.tracks.audioList

                        delegate: Choice {
                            required property string modelData
                            required property int index

                            text: modelData
                            on: panel.host.tracks.activeAudio === index
                            onClicked: panel.host.tracks.selectAudio(index)
                        }
                    }

                    Section { text: qsTr("Sortie audio") }
                    Repeater {
                        model: panel.host.tracks.audioDevices

                        delegate: Choice {
                            required property var modelData

                            text: modelData.description
                            on: panel.host.tracks.audioDeviceId === modelData.id
                            onClicked: panel.host.tracks.selectAudioDevice(modelData.id)
                        }
                    }
                }
            }

            // ====================================================
            // Sous-titres
            // ====================================================

            Flickable {
                contentHeight: subtitleColumn.implicitHeight
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: NScrollBar {}

                ColumnLayout {
                    id: subtitleColumn

                    width: parent.width
                    spacing: 2

                    Section { text: qsTr("Sous-titres (V)") }
                    Choice {
                        text: qsTr("Désactivés")
                        on: panel.host.tracks.subtitleKind === "off"
                        onClicked: panel.host.tracks.selectSubtitle("off", 0)
                    }
                    Repeater {
                        model: panel.host.tracks.embeddedSubtitles

                        delegate: Choice {
                            required property string modelData
                            required property int index

                            text: modelData
                            on: panel.host.tracks.subtitleKind === "embedded" && panel.host.tracks.subtitleIndex === index
                            onClicked: panel.host.tracks.selectSubtitle("embedded", index)
                        }
                    }
                    Repeater {
                        model: panel.host.tracks.externalSubtitles

                        delegate: Choice {
                            required property var modelData
                            required property int index

                            text: modelData.name
                            on: panel.host.tracks.subtitleKind === "external" && panel.host.tracks.subtitleIndex === index
                            onClicked: panel.host.tracks.selectSubtitle("external", index)
                        }
                    }
                    Chip {
                        Layout.topMargin: 6
                        text: qsTr("ajoute un fichier…")
                        onClicked: panel.host.openSubtitleDialog()
                    }

                    Section { text: qsTr("Fichiers externes : synchronisation (G / H)") }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6

                        MediaButton {
                            glyph: "previous"
                            glyphSize: 16
                            label: qsTr("Plus tôt de 100 ms (G)")
                            onClicked: panel.host.tracks.shiftSubtitles(-100)
                        }
                        Text {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            text: (panel.host.tracks.subtitleDelay > 0 ? "+" : "") + (panel.host.tracks.subtitleDelay / 1000).toFixed(1) + " s"
                            color: panel.inkText
                            font.pixelSize: Theme.fontBody
                            font.features: ({ "tnum": 1 })
                        }
                        MediaButton {
                            glyph: "next"
                            glyphSize: 16
                            label: qsTr("Plus tard de 100 ms (H)")
                            onClicked: panel.host.tracks.shiftSubtitles(100)
                        }
                        Chip {
                            text: "0"
                            onClicked: panel.host.tracks.shiftSubtitles(0)
                        }
                    }

                    Section { text: qsTr("Taille du texte") }
                    Row {
                        spacing: 6

                        Repeater {
                            model: [0.75, 1, 1.25, 1.5, 2]

                            delegate: Chip {
                                required property real modelData

                                text: Math.round(modelData * 100) + " %"
                                on: Math.abs(panel.host.subtitleScale - modelData) < 0.01
                                onClicked: panel.host.subtitleScale = modelData
                            }
                        }
                    }
                }
            }

            // ====================================================
            // Vidéo et lecture
            // ====================================================

            Flickable {
                contentHeight: videoColumn.implicitHeight
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: NScrollBar {}

                ColumnLayout {
                    id: videoColumn

                    width: parent.width
                    spacing: 6

                    Section { text: qsTr("Vitesse de lecture ([ et ])") }
                    Flow {
                        Layout.fillWidth: true
                        spacing: 6

                        Repeater {
                            model: [0.25, 0.5, 0.75, 1, 1.25, 1.5, 2, 3, 4]

                            delegate: Chip {
                                required property real modelData

                                text: modelData + "×"
                                on: Math.abs(panel.host.speed - modelData) < 0.01
                                onClicked: panel.host.setSpeed(modelData)
                            }
                        }
                    }

                    Section { text: qsTr("Affichage de l’image (A)") }
                    Flow {
                        Layout.fillWidth: true
                        spacing: 6

                        Repeater {
                            model: [
                                { id: "fit", text: qsTr("ajusté") },
                                { id: "fill", text: qsTr("remplir") },
                                { id: "stretch", text: qsTr("Étiré") }
                            ]

                            delegate: Chip {
                                required property var modelData

                                text: modelData.text
                                on: panel.host.fitMode === modelData.id
                                onClicked: panel.host.setFit(modelData.id)
                            }
                        }
                    }

                    Section { text: qsTr("Rotation (Ctrl+R)") }
                    Flow {
                        Layout.fillWidth: true
                        spacing: 6

                        Repeater {
                            model: [0, 90, 180, 270]

                            delegate: Chip {
                                required property int modelData

                                text: modelData + "°"
                                on: panel.host.videoRotation === modelData
                                onClicked: panel.host.setRotation(modelData)
                            }
                        }
                    }

                    Section { text: qsTr("Répéter une portion (L)") }
                    Flow {
                        Layout.fillWidth: true
                        spacing: 6

                        Chip {
                            text: panel.host.loopA >= 0 ? qsTr("Début : %1").arg(panel.host.format(panel.host.loopA)) : qsTr("début ici")
                            on: panel.host.loopA >= 0
                            onClicked: panel.host.cycleLoop()
                        }
                        Chip {
                            text: panel.host.loopB >= 0 ? qsTr("Fin : %1").arg(panel.host.format(panel.host.loopB)) : qsTr("fin ici")
                            on: panel.host.loopB >= 0
                            enabled: panel.host.loopA >= 0
                            onClicked: panel.host.cycleLoop()
                        }
                        Chip {
                            text: qsTr("efface")
                            enabled: panel.host.loopA >= 0
                            onClicked: panel.host.clearLoop()
                        }
                    }

                    Section { text: qsTr("Informations") }
                    Repeater {
                        model: panel.host.mediaInfo

                        delegate: RowLayout {
                            id: info

                            required property var modelData

                            Layout.fillWidth: true
                            spacing: 10

                            Text {
                                Layout.preferredWidth: 90
                                Layout.alignment: Qt.AlignTop
                                text: info.modelData.name
                                color: panel.softText
                                font.pixelSize: Theme.fontSmall
                            }
                            Text {
                                Layout.fillWidth: true
                                wrapMode: Text.Wrap
                                textFormat: Text.PlainText
                                text: info.modelData.value
                                color: panel.inkText
                                font.pixelSize: Theme.fontSmall
                            }
                        }
                    }
                    Hint {
                        visible: panel.host.mediaInfo.length === 0
                        text: qsTr("Aucun média.")
                    }
                }
            }
        }
    }
}
