pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

// « grave une image » et « formate » d'une clé : ce qu'était l'app Clé USB,
// dans Lieux. Ouverte par un verbe, sur la clé visée ou sur l'image choisie.
Item {
    id: sheet

    required property var client
    required property var session

    // « write » ou « format »
    property string page: "write"
    property string target: ""

    readonly property var targetInfo: client.drive(target)

    function duration(seconds) {
        if (seconds < 0)
            return ""
        if (seconds < 60)
            return seconds + " s"
        const minutes = Math.floor(seconds / 60)
        return minutes < 60 ? qsTr("%1 min %2 s").arg(minutes).arg(seconds % 60)
            : qsTr("%1 h %2 min").arg(Math.floor(minutes / 60)).arg(minutes % 60)
    }

    function chooseImage() {
        imageDialog.openFor("open", "")
    }

    NFileDialog {
        id: imageDialog

        title: qsTr("Choisir une image")
        width: Math.min(720, sheet.width - 40)
        height: Math.min(520, sheet.height - 40)
        patterns: ["*.iso", "*.img", "*.raw", "*.bin"]
        onChosen: paths => sheet.session.chooseImage(paths[0])
    }

    ConfirmDialog {
        id: confirm

        property var pending: null

        onConfirmed: {
            if (pending)
                pending()
            pending = null
        }
    }

    Flickable {
        id: scroller

        anchors.fill: parent
        contentWidth: width
        contentHeight: column.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: NScrollBar {}

        ColumnLayout {
            id: column

            width: Math.min(scroller.width - 10, 640)
            spacing: 16

            // Avancement et résultat : des mots, un trait de lumière
            Column {
                Layout.fillWidth: true
                visible: sheet.session.state !== "idle"
                spacing: 8

                Text {
                    width: parent.width
                    textFormat: Text.PlainText
                    text: sheet.session.message
                    color: sheet.session.state === "failed" ? Theme.dangerColor : Theme.textColor
                    font.pixelSize: Theme.fontBody
                    wrapMode: Text.Wrap
                }

                Item {
                    width: parent.width
                    height: 1
                    visible: sheet.session.state === "writing" || sheet.session.state === "verifying"

                    Rectangle {
                        anchors.fill: parent
                        color: Theme.lineColor
                    }
                    Rectangle {
                        width: parent.width * sheet.session.progress
                        height: 1
                        color: Theme.accentColor
                    }
                }

                Row {
                    spacing: 18
                    visible: sheet.session.state === "writing" || sheet.session.state === "verifying"

                    Text {
                        text: qsTr("%1 %").arg(Math.round(sheet.session.progress * 100))
                            + (sheet.session.speed > 0 ? " · " + sheet.client.formatSize(sheet.session.speed) + "/s" : "")
                            + (sheet.session.remaining >= 0 ? " · " + qsTr("%1 restantes").arg(sheet.duration(sheet.session.remaining)) : "")
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.fontSmall + 1
                    }
                    NButton {
                        text: qsTr("annuler")
                        onClicked: sheet.session.cancel()
                    }
                }

                Row {
                    spacing: 18
                    visible: !sheet.session.running

                    NButton {
                        visible: sheet.session.state === "done" && sheet.targetInfo.ejectable === true
                        text: qsTr("éjecter la clé")
                        onClicked: sheet.session.eject()
                    }
                    NButton {
                        text: qsTr("compris")
                        onClicked: sheet.session.reset()
                    }
                }
            }

            WritePage {
                id: writePage

                Layout.fillWidth: true
                visible: sheet.page === "write"
                client: sheet.client
                session: sheet.session
                target: sheet.target
                onTargetPicked: path => sheet.target = path
                onChooseImage: imageDialog.openFor("open", "")
                onWriteRequested: {
                    const verify = writePage.verify
                    confirm.ask(qsTr("Écrire l'image sur la clé ?"),
                        qsTr("Toutes les données de « %1 » (%2, %3) seront effacées et remplacées par %4.")
                            .arg(sheet.targetInfo.name).arg(sheet.client.formatSize(sheet.targetInfo.size))
                            .arg(sheet.targetInfo.device).arg(sheet.session.image.name), [])
                    confirm.pending = () => sheet.session.write(sheet.target, verify)
                }
            }

            FormatPage {
                id: formatPage

                Layout.fillWidth: true
                visible: sheet.page === "format"
                client: sheet.client
                session: sheet.session
                target: sheet.target
                onTargetPicked: path => sheet.target = path
                onFormatRequested: {
                    confirm.ask(qsTr("Formater la clé ?"),
                        qsTr("Toutes les données de « %1 » (%2, %3) seront effacées.")
                            .arg(sheet.targetInfo.name).arg(sheet.client.formatSize(sheet.targetInfo.size))
                            .arg(sheet.targetInfo.device), [])
                    const fs = formatPage.filesystem
                    const table = formatPage.table
                    const label = formatPage.label
                    confirm.pending = () => sheet.session.format(sheet.target, table, fs, label)
                }
            }
        }
    }

    // Une image déposée sur la page
    DropArea {
        anchors.fill: parent
        keys: ["text/uri-list"]
        enabled: sheet.page === "write" && !sheet.session.running
        onDropped: drop => {
            if (drop.hasUrls)
                sheet.session.chooseImage(drop.urls[0].toString())
        }
    }
}
