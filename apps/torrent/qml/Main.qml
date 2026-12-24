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

    component Word: Text {
        id: word

        signal clicked()
        property bool on: false

        color: on || wordHover.hovered ? Theme.textColor : Theme.subtleTextColor
        font.pixelSize: Theme.fontSmall + 1
        Accessible.role: Accessible.Button
        Accessible.name: text

        HoverHandler { id: wordHover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: word.clicked() }

        Rectangle {
            anchors { left: parent.left; right: parent.right; top: parent.bottom; topMargin: 3 }
            height: 1
            visible: word.on
            color: Theme.accentColor
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: window.width < 700 ? 28 : 56
        anchors.rightMargin: window.width < 700 ? 28 : 56
        anchors.topMargin: 24
        anchors.bottomMargin: 18
        spacing: 0

        Text {
            Layout.bottomMargin: 4
            text: qsTr("Transferts")
            color: Theme.textColor
            font.pixelSize: 30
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
            font.pixelSize: 13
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
            Layout.preferredWidth: magnet.width
            Layout.topMargin: -21
            Layout.bottomMargin: 20
            implicitHeight: 1
            color: magnet.activeFocus ? Theme.withAlpha(Theme.textColor, 0.6) : Theme.trackColor
        }

        // Les filtres, en mots
        Row {
            Layout.bottomMargin: 10
            visible: window.session.count > 0
            spacing: 22

            Repeater {
                model: [
                    { value: "all", text: qsTr("tous") },
                    { value: "active", text: qsTr("en cours") },
                    { value: "paused", text: qsTr("en pause") },
                    { value: "done", text: qsTr("terminés") }
                ]
                delegate: Word {
                    required property var modelData
                    text: modelData.text
                    on: window.filter === modelData.value
                    onClicked: window.filter = modelData.value
                }
            }
        }

        ListView {
            id: list

            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.maximumWidth: 840
            clip: true
            leftMargin: 0
            // Les lignes filtrées ne laissent pas de trou : hauteur nulle
            spacing: 0
            boundsBehavior: Flickable.StopAtBounds
            model: window.session
            ScrollBar.vertical: NScrollBar {}

            delegate: TorrentRow {
                width: ListView.view.width - 16
                height: implicitHeight
                session: window.session
                filter: window.filter
                onRemoveRequested: (id, name) => {
                    window.removeId = id
                    window.removeName = name
                    removal.open()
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
