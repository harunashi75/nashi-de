import QtQuick
import QtQuick.Controls
import NashiKit

// Ouvrir une adresse : un flux, une radio, une vidéo en ligne
NDialog {
    id: dialog

    signal chosen(string address)

    title: qsTr("Ouvrir une adresse réseau")
    modal: true
    standardButtons: Dialog.Open | Dialog.Cancel
    onOpened: {
        address.text = ""
        address.forceActiveFocus()
    }
    onAccepted: {
        const text = address.text.trim()
        if (text !== "")
            chosen(text.startsWith("/") ? "file://" + text : text)
    }

    contentItem: NTextField {
        id: address

        placeholderText: qsTr("https://… ou rtsp://… (flux, radio, vidéo)")
        Accessible.name: qsTr("Adresse du média")
        onAccepted: dialog.accept()
    }
}
