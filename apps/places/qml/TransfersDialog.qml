pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiPlaces

// Les copies et déplacements en cours, chacun annulable
NDialog {
    id: dialog

    anchors.centerIn: parent
    width: Math.min(parent.width - 28, 540)
    modal: true
    title: qsTr("Transferts en cours")
    standardButtons: Dialog.Close

    Connections {
        target: FileActions
        function onTransfersChanged() {
            if (FileActions.transfers.length === 0)
                dialog.close()
        }
    }
    contentItem: ListView {
        id: transferList

        implicitHeight: Math.min(contentHeight, 220)
        clip: true
        spacing: 12
        model: FileActions.transfers.length
        ScrollBar.vertical: NScrollBar {}
        delegate: RowLayout {
            id: transferRow

            required property int index
            readonly property var transfer: FileActions.transfers[index]
            width: transferList.width
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6

                Text {
                    Layout.fillWidth: true
                    text: transferRow.transfer?.label ?? ""
                    textFormat: Text.PlainText
                    color: Theme.textColor
                    elide: Text.ElideMiddle
                }
                ProgressBar {
                    Layout.fillWidth: true
                    to: 100
                    value: Math.max(0, transferRow.transfer?.percent ?? 0)
                    indeterminate: (transferRow.transfer?.percent ?? -1) < 0
                    Accessible.name: transferRow.transfer?.label ?? ""
                }
            }
            NButton {
                text: qsTr("annuler")
                enabled: transferRow.transfer?.cancellable ?? false
                Accessible.name: qsTr("Annuler %1").arg(transferRow.transfer?.label ?? "")
                onClicked: FileActions.cancelTransfer(transferRow.transfer.id)
            }
        }
    }
}
