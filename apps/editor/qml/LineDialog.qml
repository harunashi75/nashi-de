import QtQuick
import QtQuick.Controls
import NashiKit
import NashiEditor

// Aller à la ligne
NDialog {
    id: dialog

    required property EditorView view
    // Combien de lignes a le texte
    property int lines: 0

    modal: true
    title: qsTr("Aller à la ligne")
    standardButtons: Dialog.Ok | Dialog.Cancel
    onOpened: {
        lineField.text = view ? String(view.position.line) : ""
        lineField.forceActiveFocus()
        lineField.selectAll()
    }
    onAccepted: {
        const line = parseInt(lineField.text)
        if (view && line > 0)
            view.goToLine(line)
    }

    contentItem: NTextField {
        id: lineField

        inCard: true
        inputMethodHints: Qt.ImhDigitsOnly
        validator: IntValidator { bottom: 1 }
        placeholderText: dialog.lines > 0 ? qsTr("1 à %1").arg(dialog.lines) : ""
        Accessible.name: qsTr("Numéro de ligne")
        onAccepted: dialog.accept()
    }
}
