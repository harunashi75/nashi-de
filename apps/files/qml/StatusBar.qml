pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiFiles

// Ligne d'état sous les vues (maquette : <small> de .files-main) : message,
// transfert en cours
RowLayout {
    id: statusBar

    // La fenêtre (Main.qml) : l'état et les actions de Nashi Files
    required property var host

    visible: statusLine.text !== "" || FileActions.transfers.length > 0

    Text {
        id: statusLine

        Layout.fillWidth: true
        textFormat: Text.PlainText
        text: statusBar.host.statusText !== "" ? statusBar.host.statusText
            : FileActions.transfers.length === 1 ? FileActions.transfers[0].label
            : FileActions.transfers.length > 1 ? qsTr("%n transfert(s) en cours", "", FileActions.transfers.length)
            : FileActions.busy ? qsTr("Opération en cours…")
            : (statusBar.host.fileFolder && statusBar.host.directory.showHidden ? qsTr("Fichiers cachés visibles") : "")
        color: statusBar.host.statusIsError && statusBar.host.statusText !== ""
            ? Theme.dangerColor : Theme.mutedTextColor
        font.pixelSize: 12
        elide: Text.ElideRight
    }

    ProgressBar {
        readonly property var transfer: FileActions.transfers[0]
        visible: FileActions.transfers.length === 1
        Layout.preferredWidth: statusBar.host.compact ? 70 : 130
        from: 0
        to: 100
        value: Math.max(0, transfer?.percent ?? 0)
        indeterminate: !!transfer && transfer.percent < 0
        Accessible.name: transfer?.label ?? ""
    }

    FilesButton {
        readonly property var transfer: FileActions.transfers[0]
        visible: FileActions.transfers.length === 1
        enabled: transfer?.cancellable ?? false
        implicitHeight: 28
        text: qsTr("Annuler")
        onClicked: FileActions.cancelTransfer(transfer.id)
    }

    FilesButton {
        visible: FileActions.transfers.length > 1
        implicitHeight: 28
        text: qsTr("Transferts")
        onClicked: statusBar.host.showTransfers()
    }
}
