pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiAiri

NWindow {
    id: window

    required property var assistant

    // Vide : conversation pas encore commencée
    property string sessionId: ""
    // La scène Orbite, ou la vue d'origine
    property bool classic: false
    // Fichier ou dossier en cours d'import
    property string importPath: ""
    property var preview: ({})
    property string notice: ""
    property bool exporting: false
    property bool confirming: false

    readonly property var sessions: assistant.revision >= 0 ? assistant.sessions(search.text) : []
    readonly property var messages: assistant.revision >= 0 ? assistant.messages(sessionId) : []
    readonly property var facts: assistant.revision >= 0 ? assistant.facts() : []
    readonly property string currentTitle:
        sessions.find(session => session.id === sessionId)?.title ?? ""

    function open(id) {
        sessionId = id
        notice = ""
        confirming = false
        input.forceActiveFocus()
    }

    function send() {
        if (!input.text.trim())
            return
        notice = ""
        const id = assistant.send(sessionId, input.text)
        if (id === "")
            return
        sessionId = id
        input.text = ""
    }

    function askImport(path) {
        const result = assistant.previewImport(path)
        if (result.error !== undefined) {
            notice = result.error
            return
        }
        importPath = path
        preview = result
        importDialog.open()
    }

    function runImport(includeProfile) {
        const result = assistant.importFrom(importPath, includeProfile)
        importDialog.close()
        notice = result.error ?? qsTr("Importé : %1 conversation(s), %2 souvenir(s).")
            .arg(result.sessions_added).arg(result.facts_added)
    }

    title: "Airi"
    iconSource: "qrc:/nashi/icons/org.nashi.Airi.svg"
    width: 900
    height: 620
    minimumWidth: 560
    minimumHeight: 420
    visible: true

    Component.onCompleted: input.forceActiveFocus()

    Shortcut { sequences: [StandardKey.New]; onActivated: window.open("") }
    Shortcut { sequences: [StandardKey.Find]; onActivated: search.forceActiveFocus() }

    headerItems: [
        NViewButton {
            classic: window.classic
            onClicked: window.classic = !window.classic
        },
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu d’Airi")
            onClicked: appMenu.visible ? appMenu.close() : appMenu.popup(menuButton, width - appMenu.width, height + 8)
        }
    ]

    OrbitView {
        anchors.fill: parent
        visible: !window.classic
        assistant: window.assistant
        facts: window.facts
        messages: window.messages
        onSpoke: text => {
            const id = window.assistant.send(window.sessionId, text)
            if (id !== "")
                window.sessionId = id
        }
    }

    NMenu {
        id: appMenu

        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        NMenuItem { text: "+ " + qsTr("Nouvelle conversation"); onTriggered: window.open("") }
        NMenuItem { text: qsTr("Souvenirs"); onTriggered: memoryDialog.open() }
        NMenuItem {
            text: qsTr("Renommer la conversation")
            enabled: window.sessionId !== ""
            onTriggered: {
                titleField.text = window.currentTitle
                renameDialog.open()
            }
        }
        NMenuItem {
            text: qsTr("Supprimer la conversation")
            enabled: window.sessionId !== ""
            onTriggered: window.confirming = true
        }
        NMenuItem {
            text: qsTr("Importer un export…")
            onTriggered: {
                window.exporting = false
                files.openFor("open")
            }
        }
        NMenuItem {
            text: qsTr("Reprendre un dossier Airi Mini…")
            onTriggered: {
                window.exporting = false
                files.openFor("folder")
            }
        }
        NMenuItem {
            text: qsTr("Exporter toutes mes données…")
            onTriggered: {
                window.exporting = true
                files.openFor("save", "", "airi-export.json")
            }
        }
    }

    NFileDialog {
        id: files

        title: window.exporting ? qsTr("Exporter mes données") : qsTr("Importer des données")
        patterns: ["*.json"]
        onChosen: paths => {
            if (!window.exporting)
                window.askImport(paths[0])
            else if (window.assistant.exportTo(paths[0]))
                window.notice = qsTr("Données exportées dans %1").arg(paths[0])
        }
    }

    NDialog {
        id: importDialog

        anchors.centerIn: Overlay.overlay
        width: Math.min(520, window.width - 40)
        modal: true
        title: qsTr("Importer des données")

        contentItem: ColumnLayout {
            spacing: 12

            Text {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                color: Theme.textColor
                font.pixelSize: Theme.fontBody
                text: qsTr("Conversations nouvelles : %1 (déjà présentes : %2)\nSouvenirs nouveaux : %3\nFichiers de profil : %4")
                    .arg(window.preview.sessions_new ?? 0).arg(window.preview.sessions_existing ?? 0)
                    .arg(window.preview.facts_new ?? 0).arg(window.preview.profile_files ?? 0)
            }

            NButton {
                Layout.fillWidth: true
                text: qsTr("Ajouter conversations et souvenirs")
                primary: true
                onClicked: window.runImport(false)
            }
            NButton {
                Layout.fillWidth: true
                visible: (window.preview.profile_files ?? 0) > 0
                text: qsTr("Tout importer et remplacer le profil")
                onClicked: window.runImport(true)
            }
            NButton {
                Layout.fillWidth: true
                text: qsTr("Annuler")
                onClicked: importDialog.close()
            }
        }
    }

    NDialog {
        id: renameDialog

        anchors.centerIn: Overlay.overlay
        width: Math.min(440, window.width - 40)
        modal: true
        title: qsTr("Renommer la conversation")
        standardButtons: Dialog.Save | Dialog.Cancel
        onOpened: titleField.forceActiveFocus()
        onAccepted: window.assistant.rename(window.sessionId, titleField.text)

        contentItem: NTextField {
            id: titleField
            inCard: true
            Accessible.name: qsTr("Titre")
            onAccepted: renameDialog.accept()
        }
    }

    NDialog {
        id: memoryDialog

        anchors.centerIn: Overlay.overlay
        width: Math.min(560, window.width - 40)
        height: Math.min(480, window.height - 60)
        modal: true
        title: qsTr("Souvenirs")
        standardButtons: Dialog.Close

        contentItem: ColumnLayout {
            spacing: 10

            RowLayout {
                spacing: 8

                NTextField {
                    id: factField
                    Layout.fillWidth: true
                    inCard: true
                    placeholderText: qsTr("Ce qu’Airi doit retenir…")
                    Accessible.name: qsTr("Nouveau souvenir")
                    onAccepted: {
                        if (window.assistant.addFact(text))
                            text = ""
                    }
                }
                NButton {
                    text: qsTr("Retenir")
                    primary: true
                    onClicked: factField.accepted()
                }
            }

            Text {
                Layout.fillWidth: true
                visible: text !== ""
                textFormat: Text.PlainText
                text: window.assistant.error
                color: Theme.dangerColor
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.Wrap
            }

            ListView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 6
                boundsBehavior: Flickable.StopAtBounds
                model: window.facts
                ScrollBar.vertical: NScrollBar {}

                delegate: RowLayout {
                    id: factRow

                    required property string modelData
                    required property int index

                    width: ListView.view.width - 10

                    Text {
                        Layout.fillWidth: true
                        textFormat: Text.PlainText
                        text: factRow.modelData
                        color: Theme.textColor
                        font.pixelSize: Theme.fontBody
                        wrapMode: Text.Wrap
                    }
                    NButton {
                        text: qsTr("Oublier")
                        onClicked: window.assistant.removeFact(factRow.index)
                    }
                }
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: window.contentMargin
        anchors.topMargin: WindowMetrics.ContentTopMargin
        spacing: 12
        visible: window.classic

        // Conversations
        ColumnLayout {
            Layout.preferredWidth: 220
            Layout.maximumWidth: 220
            Layout.fillHeight: true
            spacing: 8

            NButton {
                Layout.fillWidth: true
                text: "+ " + qsTr("Nouvelle conversation")
                primary: true
                onClicked: window.open("")
            }
            NTextField {
                id: search
                Layout.fillWidth: true
                placeholderText: qsTr("Rechercher…")
                Accessible.name: qsTr("Rechercher une conversation")
            }

            ListView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 4
                boundsBehavior: Flickable.StopAtBounds
                model: window.sessions
                ScrollBar.vertical: NScrollBar {}

                delegate: Rectangle {
                    id: row

                    required property var modelData
                    readonly property bool current: modelData.id === window.sessionId

                    width: ListView.view.width
                    height: 40
                    radius: Theme.radiusSmall
                    color: current ? Theme.surfaceHoverColor
                        : rowMouse.containsMouse ? Theme.surfaceColor : "transparent"
                    border.width: activeFocus ? 2 : 0
                    border.color: Theme.accentColor

                    activeFocusOnTab: true
                    Accessible.role: Accessible.Button
                    Accessible.name: modelData.title
                    Accessible.onPressAction: window.open(modelData.id)
                    Keys.onSpacePressed: window.open(modelData.id)
                    Keys.onReturnPressed: window.open(modelData.id)

                    Text {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        verticalAlignment: Text.AlignVCenter
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        text: row.modelData.title
                        color: Theme.textColor
                        font.pixelSize: 13
                    }

                    MouseArea {
                        id: rowMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: window.open(row.modelData.id)
                    }
                }
            }
        }

        // Conversation
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 10

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                ListView {
                    id: thread

                    anchors.fill: parent
                    clip: true
                    spacing: 8
                    boundsBehavior: Flickable.StopAtBounds
                    model: window.messages
                    ScrollBar.vertical: NScrollBar {}
                    onCountChanged: Qt.callLater(positionViewAtEnd)

                    delegate: Item {
                        id: line

                        required property var modelData
                        readonly property bool mine: modelData.role === "user"

                        width: ListView.view.width - 10
                        height: bubble.height

                        Rectangle {
                            id: bubble

                            anchors.right: line.mine ? parent.right : undefined
                            width: Math.min(content.implicitWidth + 28, line.width * 0.82)
                            height: content.height + 20
                            radius: Theme.radiusMedium
                            color: line.mine ? Theme.accentSoftColor : Theme.veilColor

                            // Sélectionnable, pour copier une réponse
                            TextEdit {
                                id: content

                                x: 14
                                y: 10
                                width: bubble.width - 28
                                readOnly: true
                                selectByMouse: true
                                textFormat: TextEdit.PlainText
                                wrapMode: TextEdit.Wrap
                                text: line.modelData.content
                                color: Theme.textColor
                                selectionColor: Theme.accentColor
                                selectedTextColor: Theme.inkColor
                                font.pixelSize: Theme.fontBody
                            }
                        }
                    }
                }

                Text {
                    anchors.centerIn: parent
                    width: parent.width - 40
                    visible: thread.count === 0
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    textFormat: Text.PlainText
                    text: qsTr("%1 est là. Demande-lui quelque chose, ou tape /aide.").arg(window.assistant.name)
                    color: Theme.mutedTextColor
                    font.pixelSize: 15
                }
            }

            Text {
                Layout.fillWidth: true
                visible: text !== ""
                textFormat: Text.PlainText
                text: window.assistant.error || window.notice
                color: window.assistant.error ? Theme.dangerColor : Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.Wrap
            }

            RowLayout {
                visible: window.confirming
                spacing: 8

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Supprimer définitivement cette conversation ?")
                    color: Theme.textColor
                    font.pixelSize: 13
                    wrapMode: Text.Wrap
                }
                NButton {
                    text: qsTr("Supprimer")
                    onClicked: {
                        if (window.assistant.remove(window.sessionId))
                            window.open("")
                    }
                }
                NButton { text: qsTr("Annuler"); onClicked: window.confirming = false }
            }

            RowLayout {
                spacing: 8

                NTextField {
                    id: input
                    Layout.fillWidth: true
                    implicitHeight: 46
                    maximumLength: 8000
                    placeholderText: qsTr("Écris à %1…").arg(window.assistant.name)
                    Accessible.name: qsTr("Message")
                    onAccepted: window.send()
                }
                NButton {
                    text: qsTr("Envoyer")
                    primary: true
                    enabled: input.text.trim() !== ""
                    onClicked: window.send()
                }
            }
        }
    }
}
