pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiArchive

NWindow {
    id: window

    required property ArchiveSession session
    required property var initialFiles
    required property bool composeFirst
    required property bool extractFirst

    // Rassembler des fichiers pour une nouvelle archive
    property bool composing: false
    // La scène Orbite, ou la vue d'origine
    property bool classic: false
    property string notice: ""
    property string error: ""
    property url resultFolder: ""
    property bool extractWhenOpen: false

    readonly property bool shortcutsEnabled: !passwordDialog.visible && !openDialog.visible
        && !addDialog.visible && !addFolderDialog.visible

    function dismissMessages() {
        notice = ""
        error = ""
        resultFolder = ""
    }

    function startCompose(urls) {
        dismissMessages()
        session.stage(urls)
        composing = true
    }

    title: session.hasArchive ? session.archiveName : "Nashi Archive"
    iconSource: "qrc:/nashi/icons/org.nashi.Archive.svg"
    glyphSource: "qrc:/qt/qml/NashiKit/icons/file-archive.svg"
    width: 760
    height: 540
    minimumWidth: 480
    minimumHeight: 380
    visible: true

    Component.onCompleted: {
        if (composeFirst) {
            startCompose(initialFiles)
        } else if (initialFiles.length > 0) {
            extractWhenOpen = extractFirst
            session.open(initialFiles[0])
        }
    }

    Connections {
        target: window.session

        function onArchiveChanged() {
            if (window.session.hasArchive) {
                window.composing = false
                if (window.extractWhenOpen) {
                    window.extractWhenOpen = false
                    window.session.extractHere()
                }
            }
        }
        function onFailed(message) {
            window.notice = ""
            window.error = message
        }
        function onDone(message, folder) {
            window.error = ""
            window.notice = message
            window.resultFolder = folder
        }
        function onPasswordRequested() {
            passwordField.text = ""
            passwordDialog.open()
        }
    }

    Shortcut {
        sequences: [StandardKey.Open]
        enabled: window.shortcutsEnabled
        onActivated: openDialog.openFor("open", "")
    }
    Shortcut {
        sequences: [StandardKey.New]
        enabled: window.shortcutsEnabled
        onActivated: addDialog.openFor("openMany", "")
    }
    Shortcut {
        sequence: "Escape"
        enabled: window.shortcutsEnabled && window.session.busy
        onActivated: window.session.cancel()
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
            Accessible.name: qsTr("Menu de Nashi Archive")
            onClicked: appMenu.visible ? appMenu.close() : appMenu.popup(menuButton, width - appMenu.width, height + 8)
        }
    ]

    OrbitView {
        anchors.fill: parent
        visible: !window.classic
        session: window.session
        message: window.error || window.notice
        onOpenRequested: openDialog.openFor("open", "")
        onAddRequested: addDialog.openFor("openMany", "")
    }

    NMenu {
        id: appMenu

        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        NMenuItem { text: qsTr("Ouvrir une archive…"); onTriggered: openDialog.openFor("open", "") }
        NMenuItem { text: qsTr("Nouvelle archive…"); onTriggered: addDialog.openFor("openMany", "") }
        NMenuItem {
            text: qsTr("Fermer l’archive")
            enabled: window.session.hasArchive && !window.session.busy
            onTriggered: window.session.closeArchive()
        }
    }

    NFileDialog {
        id: openDialog

        title: qsTr("Ouvrir une archive")
        anchors.centerIn: Overlay.overlay
        width: Math.min(720, window.width - 40)
        height: Math.min(520, window.height - 40)
        patterns: ["*.zip", "*.7z", "*.rar", "*.tar", "*.tar.gz", "*.tgz", "*.tar.xz", "*.txz", "*.tar.zst",
                   "*.tar.bz2", "*.tbz2", "*.iso", "*.cpio", "*.gz", "*.xz", "*.bz2", "*.zst", "*.jar", "*.apk", "*.cbz"]
        onChosen: paths => {
            window.dismissMessages()
            window.session.open(window.session.fileUrl(paths[0]))
        }
    }

    NFileDialog {
        id: addDialog

        title: qsTr("Fichiers à archiver")
        anchors.centerIn: Overlay.overlay
        width: Math.min(720, window.width - 40)
        height: Math.min(520, window.height - 40)
        onChosen: paths => window.startCompose(paths.map(path => window.session.fileUrl(path)))
    }

    NFileDialog {
        id: addFolderDialog

        title: qsTr("Dossier à archiver")
        anchors.centerIn: Overlay.overlay
        width: Math.min(720, window.width - 40)
        height: Math.min(520, window.height - 40)
        onChosen: paths => window.startCompose([window.session.fileUrl(paths[0])])
    }

    NDialog {
        id: passwordDialog

        anchors.centerIn: Overlay.overlay
        width: Math.min(420, window.width - 40)
        modal: true
        title: qsTr("Archive protégée")
        standardButtons: Dialog.Ok | Dialog.Cancel
        onOpened: passwordField.forceActiveFocus()
        onAccepted: window.session.retryWithPassword(passwordField.text)

        contentItem: ColumnLayout {
            spacing: 8

            Text {
                Layout.fillWidth: true
                text: qsTr("Entrez le mot de passe de cette archive.")
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.Wrap
            }
            NTextField {
                id: passwordField

                Layout.fillWidth: true
                inCard: true
                echoMode: TextInput.Password
                placeholderText: qsTr("Mot de passe")
                Accessible.name: qsTr("Mot de passe")
                onAccepted: passwordDialog.accept()
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: window.contentMargin
        anchors.topMargin: WindowMetrics.ContentTopMargin
        spacing: 12
        visible: window.classic

        // Résultat de la dernière opération
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: messageRow.implicitHeight + 24
            visible: window.error !== "" || window.notice !== ""
            radius: Theme.radiusControl
            color: window.error !== "" ? Theme.withAlpha(Theme.dangerColor, 0.16) : Theme.accentSoftColor

            RowLayout {
                id: messageRow

                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                Text {
                    id: message

                    Layout.fillWidth: true
                    textFormat: Text.PlainText
                    text: window.error !== "" ? window.error : window.notice
                    color: Theme.textColor
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.Wrap
                }
                NButton {
                    visible: window.error === "" && window.resultFolder.toString() !== ""
                    text: qsTr("Afficher")
                    onClicked: Qt.openUrlExternally(window.resultFolder)
                }
                NButton {
                    text: qsTr("OK")
                    onClicked: window.dismissMessages()
                }
            }
        }

        // Progression
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 62
            visible: window.session.busy
            radius: Theme.radiusControl
            color: Theme.veilColor

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                RowLayout {
                    Text {
                        Layout.fillWidth: true
                        text: window.session.busyText
                        color: Theme.textColor
                        font.pixelSize: Theme.fontSmall
                        elide: Text.ElideRight
                    }
                    NButton {
                        text: qsTr("Annuler")
                        onClicked: window.session.cancel()
                    }
                }
                Rectangle {
                    Layout.fillWidth: true
                    height: 6
                    radius: 3
                    color: Theme.surfaceHoverColor

                    Rectangle {
                        height: parent.height
                        radius: 3
                        color: Theme.accentColor
                        width: window.session.progress < 0 ? parent.width * 0.3
                            : parent.width * window.session.progress

                        // Taille inconnue : un segment qui va et vient
                        SequentialAnimation on x {
                            running: window.session.busy && window.session.progress < 0 && !Theme.reduceMotion
                            loops: Animation.Infinite
                            NumberAnimation { from: 0; to: 0.7 * 400; duration: 900; easing.type: Easing.InOutQuad }
                            NumberAnimation { from: 0.7 * 400; to: 0; duration: 900; easing.type: Easing.InOutQuad }
                        }
                    }
                }
            }
        }

        // Accueil : rien d'ouvert
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !window.session.hasArchive && !window.composing

            ColumnLayout {
                anchors.centerIn: parent
                width: Math.min(parent.width - 20, 400)
                spacing: 14

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: qsTr("Archives")
                    color: Theme.textColor
                    font.pixelSize: 27
                    font.bold: true
                }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Ouvrez une archive pour voir son contenu et l’extraire, ou glissez des fichiers ici pour en créer une.")
                    color: Theme.mutedTextColor
                    font.pixelSize: 13
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                }
                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    spacing: 8

                    NButton { text: qsTr("Ouvrir une archive…"); primary: true; onClicked: openDialog.openFor("open", "") }
                    NButton { text: qsTr("Nouvelle archive…"); onClicked: addDialog.openFor("openMany", "") }
                }
            }
        }

        ArchiveView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: window.session.hasArchive && !window.composing
            session: window.session
            onOpenRequested: openDialog.openFor("open", "")
            onComposeRequested: addDialog.openFor("openMany", "")
        }

        ComposeView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: window.composing
            session: window.session
            onAddFiles: addDialog.openFor("openMany", "")
            onAddFolder: addFolderDialog.openFor("folder", "")
            onCancelled: {
                window.session.clearStaged()
                window.composing = false
            }
        }
    }

    // Glisser des fichiers : une archive s'ouvre, le reste est à archiver
    DropArea {
        anchors.fill: parent
        keys: ["text/uri-list"]
        onDropped: drop => {
            if (!drop.hasUrls || window.session.busy)
                return
            const urls = drop.urls
            window.dismissMessages()
            if (!window.composing && urls.length === 1 && window.session.looksLikeArchive(urls[0]))
                window.session.open(urls[0])
            else
                window.startCompose(urls)
        }
    }
}
