pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

// Confirmation d'une action qui détruit des données. `choices` (facultatif)
// ajoute un choix exclusif sous le message.
NDialog {
    id: dialog

    property string message: ""
    property var choices: []
    property string choice: ""

    signal confirmed(string choice)

    function ask(heading, text, options) {
        title = heading
        message = text
        choices = options ?? []
        choice = choices.length > 0 ? choices[0].value : ""
        open()
    }

    anchors.centerIn: Overlay.overlay
    width: Math.min(440, (parent?.width ?? 440) - 40)
    modal: true
    standardButtons: Dialog.Ok | Dialog.Cancel
    onAccepted: confirmed(choice)

    contentItem: ColumnLayout {
        spacing: 14

        Text {
            Layout.fillWidth: true
            textFormat: Text.PlainText
            text: dialog.message
            color: Theme.textColor
            font.pixelSize: Theme.scaled(13)
            wrapMode: Text.Wrap
        }
        NSegmented {
            Layout.fillWidth: true
            visible: dialog.choices.length > 0
            options: dialog.choices
            current: dialog.choice
            onActivated: value => dialog.choice = value
        }
    }
}
