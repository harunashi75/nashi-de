pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

// Saisie d'un texte : le nom d'un volume
NDialog {
    id: dialog

    property string prompt: ""
    property alias text: field.text
    property int maxLength: 64

    signal submitted(string text)

    function ask(heading, hint, initial, limit) {
        title = heading
        prompt = hint
        field.text = initial
        maxLength = limit ?? 64
        open()
    }

    anchors.centerIn: Overlay.overlay
    width: Math.min(420, (parent?.width ?? 420) - 40)
    modal: true
    standardButtons: Dialog.Ok | Dialog.Cancel
    onOpened: { field.forceActiveFocus(); field.selectAll() }
    onAccepted: submitted(field.text)

    contentItem: ColumnLayout {
        spacing: 10

        Text {
            Layout.fillWidth: true
            textFormat: Text.PlainText
            text: dialog.prompt
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.Wrap
        }
        NTextField {
            id: field

            Layout.fillWidth: true
            inCard: true
            maximumLength: dialog.maxLength
            Accessible.name: dialog.prompt
            onAccepted: dialog.accept()
        }
    }
}
