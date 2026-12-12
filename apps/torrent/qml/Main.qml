pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

NWindow {
    id: window

    required property var session
    required property var remote
    required property var startSources

    property string filter: "all"
    // La scène Orbite, ou la vue d'origine
    property bool classic: false
    property string problem: ""
    // Venus d'un navigateur ou du gestionnaire de fichiers : à confirmer
    property var pending: []
    property int removeId: 0
    property string removeName: ""

    function add(source) {
        problem = session.add(source)
        return problem === ""
    }

    function receive(sources) {
        const known = []
        for (const source of sources) {
            if (session.describe(source) === "")
                add(source)
            else
                known.push(source)
        }
        pending = pending.concat(known)
        askNext()
    }

    function askNext() {
        if (pending.length === 0 || incoming.visible)
            return
        incoming.name = session.describe(pending[0])
        incoming.open()
    }

    title: qsTr("Torrent")
    iconSource: "qrc:/nashi/icons/org.nashi.Torrent.svg"
    glyphSource: "qrc:/qt/qml/NashiKit/icons/app-torrent.svg"
    width: 760
    height: 560
    minimumWidth: 520
    minimumHeight: 400
    visible: true

    Component.onCompleted: receive(startSources)

    Connections {
        target: window.remote
        function onOpened(sources) {
            window.show()
            window.raise()
            window.requestActivate()
            window.receive(sources)
        }
    }

    NFileDialog {
        id: torrentDialog
        title: qsTr("Ouvrir un torrent")
        patterns: ["*.torrent"]
        onChosen: paths => paths.forEach(path => window.add(path))
    }
    NFileDialog {
        id: folderDialog
        title: qsTr("Dossier des téléchargements")
        onChosen: paths => window.session.savePath = paths[0]
    }

    NDialog {
        id: incoming

        property string name: ""

        title: qsTr("Ajouter ce torrent ?")
        anchors.centerIn: Overlay.overlay
        width: Math.min(460, window.width - 40)
        modal: true
        standardButtons: Dialog.Yes | Dialog.No
        onAccepted: window.add(window.pending[0])
        onClosed: {
            window.pending = window.pending.slice(1)
            Qt.callLater(window.askNext)
        }

        contentItem: Text {
            textFormat: Text.PlainText
            text: incoming.name + "\n\n" + window.session.savePath
            color: Theme.textColor
            font.pixelSize: 13
            wrapMode: Text.Wrap
        }
    }

    NDialog {
        id: removal

        title: qsTr("Retirer ce transfert ?")
        anchors.centerIn: Overlay.overlay
        width: Math.min(440, window.width - 40)
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: window.session.remove(window.removeId, erase.checked)
        onAboutToShow: erase.checked = false

        contentItem: ColumnLayout {
            spacing: 14

            Text {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                text: window.removeName
                color: Theme.textColor
                font.pixelSize: 13
                wrapMode: Text.Wrap
            }
            RowLayout {
                spacing: 10
                NSwitch {
                    id: erase
                    Accessible.name: eraseLabel.text
                }
                Text {
                    id: eraseLabel
                    text: qsTr("Supprimer aussi les fichiers téléchargés")
                    color: Theme.textColor
                    font.pixelSize: 13
                }
            }
        }
    }

    headerItems: [
        NViewButton {
            classic: window.classic
            onClicked: window.classic = !window.classic
        },
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu de Torrent")
            onClicked: appMenu.visible ? appMenu.close() : appMenu.popup(menuButton, width - appMenu.width, height + 8)
        }
    ]

    OrbitView {
        anchors.fill: parent
        visible: !window.classic
        session: window.session
        problem: window.problem
        onAdd: source => window.add(source)
        onBrowse: torrentDialog.openFor("openMany", "")
        onRemoveRequested: (id, name) => {
            window.removeId = id
            window.removeName = name
            removal.open()
        }
    }

    NMenu {
        id: appMenu

        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        NMenuItem { text: qsTr("Ouvrir un torrent…"); onTriggered: torrentDialog.openFor("openMany", "") }
        NMenuItem { text: qsTr("Tout suspendre"); onTriggered: window.session.pauseAll() }
        NMenuItem {
            text: qsTr("Dossier des téléchargements…")
            onTriggered: folderDialog.openFor("folder", window.session.savePath)
        }
        NMenuItem {
            text: qsTr("Partager après le téléchargement")
            checkable: true
            checked: window.session.seedAfter
            onTriggered: window.session.seedAfter = !window.session.seedAfter
        }
    }

    Shortcut {
        sequences: [StandardKey.Open]
        onActivated: torrentDialog.openFor("openMany", "")
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: window.contentMargin
        anchors.topMargin: WindowMetrics.ContentTopMargin
        spacing: 10
        visible: window.classic

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            NButton {
                text: qsTr("＋ Torrent")
                primary: true
                onClicked: torrentDialog.openFor("openMany", "")
            }
            NTextField {
                id: magnet
                Layout.fillWidth: true
                placeholderText: qsTr("Lien magnet")
                onAccepted: addButton.clicked()
            }
            NButton {
                id: addButton
                text: qsTr("Ajouter")
                enabled: magnet.text.trim() !== ""
                onClicked: {
                    if (window.add(magnet.text))
                        magnet.clear()
                }
            }
        }

        Text {
            Layout.fillWidth: true
            visible: window.problem !== ""
            textFormat: Text.PlainText
            text: window.problem
            color: Theme.dangerColor
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.Wrap
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 10

            Rectangle {
                Layout.preferredWidth: 165
                Layout.fillHeight: true
                radius: 22
                color: Theme.veilColor

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 6

                    Text {
                        text: qsTr("TRANSFERTS")
                        color: Theme.mutedTextColor
                        font.pixelSize: 11
                        leftPadding: 6
                    }
                    Repeater {
                        model: [
                            { value: "all", text: qsTr("Tous") },
                            { value: "active", text: qsTr("En cours") },
                            { value: "paused", text: qsTr("En pause") },
                            { value: "done", text: qsTr("Terminés") }
                        ]
                        NButton {
                            required property var modelData
                            Layout.fillWidth: true
                            text: modelData.text
                            primary: window.filter === modelData.value
                            onClicked: window.filter = modelData.value
                        }
                    }
                    Item { Layout.fillHeight: true }
                    NButton {
                        Layout.fillWidth: true
                        text: qsTr("▶ Tout reprendre")
                        onClicked: window.session.resumeAll()
                    }
                    NButton {
                        Layout.fillWidth: true
                        text: qsTr("Ⅱ Tout suspendre")
                        onClicked: window.session.pauseAll()
                    }
                }
            }

            ListView {
                id: list

                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                // L'espacement est dans la délégation : les lignes filtrées
                // ne doivent pas laisser de trou
                spacing: 0
                boundsBehavior: Flickable.StopAtBounds
                model: window.session
                ScrollBar.vertical: NScrollBar {}

                delegate: Item {
                    id: slot

                    required property int torrentId
                    required property string name
                    required property string status
                    required property bool paused
                    required property bool finished
                    required property real progress
                    required property real size
                    required property real done
                    required property real downRate
                    required property real upRate
                    required property int peers
                    required property string error

                    width: list.width - 10
                    height: line.matches ? line.height + 9 : 0

                    TorrentRow {
                        id: line
                        width: parent.width
                        session: window.session
                        filter: window.filter
                        torrentId: slot.torrentId
                        name: slot.name
                        status: slot.status
                        paused: slot.paused
                        finished: slot.finished
                        progress: slot.progress
                        size: slot.size
                        done: slot.done
                        downRate: slot.downRate
                        upRate: slot.upRate
                        peers: slot.peers
                        error: slot.error
                        onRemoveRequested: (id, name) => {
                            window.removeId = id
                            window.removeName = name
                            removal.open()
                        }
                    }
                }

                Text {
                    anchors.centerIn: parent
                    width: parent.width - 40
                    visible: window.session.count === 0
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    text: qsTr("Aucun transfert. Colle un lien magnet ou dépose un fichier .torrent.")
                    color: Theme.mutedTextColor
                    font.pixelSize: 13
                }
            }
        }

        Text {
            Layout.fillWidth: true
            text: qsTr("%n transfert(s)", "", window.session.count)
                + " · ↓ " + window.session.formatSize(window.session.downloadRate) + "/s"
                + " · ↑ " + window.session.formatSize(window.session.uploadRate) + "/s"
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }
    }

    DropArea {
        anchors.fill: parent
        keys: ["text/uri-list", "text/plain"]
        onDropped: drop => {
            if (drop.hasUrls)
                drop.urls.forEach(url => window.add(url.toString()))
            else if (drop.hasText)
                window.add(drop.text)
        }
    }
}
