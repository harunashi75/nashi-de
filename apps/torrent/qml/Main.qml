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

    function askRemoval(id, name) {
        removeId = id
        removeName = name
        removal.open()
    }

    function askNext() {
        if (pending.length === 0 || incoming.visible)
            return
        incoming.name = session.describe(pending[0])
        incoming.open()
    }

    title: qsTr("Torrent")
    headerTitle: false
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
            font.pixelSize: Theme.scaled(13)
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
                font.pixelSize: Theme.scaled(13)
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
                    font.pixelSize: Theme.scaled(13)
                }
            }
        }
    }

    headerItems: [
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu de Torrent")
            onClicked: appMenu.visible ? appMenu.close() : appMenu.popup(menuButton, width - appMenu.width, height + 8)
        }
    ]


    NMenu {
        id: appMenu

        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        NMenuItem { text: qsTr("Ouvrir un torrent…"); onTriggered: torrentDialog.openFor("openMany", "") }
        NMenuItem { text: qsTr("Tout reprendre"); onTriggered: window.session.resumeAll() }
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

    // Un moment des transferts, nommé dans la marge
    component Band: Item {
        id: band

        property string title
        property bool shown: true
        default property alias content: inside.data

        visible: shown
        width: parent?.width ?? 0
        height: shown ? inside.y + inside.height + 38 : 0

        NMarginNote {
            id: note
            y: aside ? 4 : 0
            text: band.title
        }
        Column {
            id: inside
            y: note.room
            width: parent.width
            spacing: 26
        }
    }

    ColumnLayout {
        anchors {
            top: parent.top
            bottom: parent.bottom
            horizontalCenter: parent.horizontalCenter
            topMargin: 24
            bottomMargin: 18
        }
        width: window.pageWidth
        spacing: 0

        Text {
            Layout.bottomMargin: 4
            text: qsTr("Transferts")
            color: Theme.textColor
            font.pixelSize: Theme.scaled(30)
            font.weight: Font.Light
        }

        // Une phrase : ce qui se passe
        Text {
            Layout.fillWidth: true
            Layout.bottomMargin: 22
            textFormat: Text.PlainText
            elide: Text.ElideRight
            color: window.problem !== "" ? Theme.dangerColor : Theme.mutedTextColor
            font.pixelSize: Theme.fontBody
            text: {
                if (window.problem !== "")
                    return window.problem
                const s = window.session
                if (s.count === 0)
                    return qsTr("Rien ne se télécharge. Colle un lien magnet, ou dépose un fichier .torrent.")
                let words = qsTr("%n transfert(s)", "", s.count)
                if (s.downloadRate > 0)
                    words += " · ↓ " + s.formatSize(s.downloadRate) + "/s"
                if (s.uploadRate > 0)
                    words += " · ↑ " + s.formatSize(s.uploadRate) + "/s"
                return words + " · " + qsTr("dans %1").arg(s.savePath)
            }
        }

        // Coller un lien : une ligne soulignée, rien de plus
        TextInput {
            id: magnet

            Layout.fillWidth: true
            Layout.maximumWidth: 560
            Layout.bottomMargin: 26
            Layout.preferredHeight: implicitHeight
            clip: true
            color: Theme.textColor
            selectionColor: Theme.withAlpha(Theme.accentColor, 0.35)
            selectedTextColor: Theme.textColor
            font.pixelSize: Theme.scaled(13)
            selectByMouse: true
            Accessible.name: qsTr("Lien magnet")
            onAccepted: {
                if (text.trim() !== "" && window.add(text))
                    clear()
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                visible: magnet.text === ""
                text: qsTr("colle un lien magnet, puis Entrée")
                color: Theme.subtleTextColor
                font: magnet.font
            }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.maximumWidth: 560
            Layout.topMargin: -21
            Layout.bottomMargin: 20
            implicitHeight: 1
            color: magnet.activeFocus ? Theme.withAlpha(Theme.textColor, 0.6) : Theme.trackColor
        }

        // Ce qui descend prend de la place ; ce qui est arrivé se tasse. La vue
        // occupe toute la largeur, pour que la marge ne soit pas coupée
        Item {
            id: place

            readonly property real side: (window.width - width) / 2

            Layout.fillWidth: true
            Layout.fillHeight: true

            Flickable {
                id: view

                x: -place.side
                width: window.width
                height: parent.height
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                contentHeight: bands.height + 30
                ScrollBar.vertical: NScrollBar {}

                Column {
                    id: bands

                    x: place.side
                    width: place.width

                    Band {
                        title: qsTr("en route")
                        shown: underway.count > 0

                        Repeater {
                            id: underway

                            model: window.session.underway
                            delegate: TorrentRow {
                                width: bands.width
                                session: window.session
                                onRemoveRequested: (id, name) => window.askRemoval(id, name)
                            }
                        }
                    }
                    Band {
                        title: qsTr("en pause")
                        shown: waiting.count > 0

                        Repeater {
                            id: waiting

                            model: window.session.waiting
                            delegate: TorrentRow {
                                width: bands.width
                                session: window.session
                                onRemoveRequested: (id, name) => window.askRemoval(id, name)
                            }
                        }
                    }
                    Band {
                        title: qsTr("arrivés")
                        shown: arrived.count > 0

                        Grid {
                            id: shelf

                            columns: width >= Theme.scaled(560) ? 2 : 1
                            width: bands.width
                            columnSpacing: 40
                            rowSpacing: 16

                            Repeater {
                                id: arrived

                                model: window.session.arrived
                                delegate: ArrivedTorrent {
                                    width: (shelf.width - (shelf.columns - 1) * shelf.columnSpacing) / shelf.columns
                                    session: window.session
                                    onRemoveRequested: (id, name) => window.askRemoval(id, name)
                                }
                            }
                        }
                    }
                }
            }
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
