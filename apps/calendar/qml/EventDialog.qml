pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

// Création et modification d'un événement (maquette : .cal-dialog)
NDialog {
    id: dialog

    required property var store

    property string eventId: ""
    property string failure: ""

    signal saved(string date)

    readonly property var colors: [
        { name: qsTr("Poire"), value: "#e3c27e" },
        { name: qsTr("Lavande"), value: "#b7a8ff" },
        { name: qsTr("Vert"), value: "#8bcba4" },
        { name: qsTr("Bleu"), value: "#8fc9ed" },
        { name: qsTr("Orange"), value: "#f2bd8e" },
        { name: qsTr("Rose"), value: "#f2a2ae" }
    ]

    // « jj/mm/aaaa » → « aaaa-mm-jj », vide si la date n'existe pas
    function isoDate(text) {
        const parts = /^(\d{1,2})\/(\d{1,2})\/(\d{4})$/.exec(text.trim())
        if (!parts)
            return ""
        const date = new Date(+parts[3], parts[2] - 1, +parts[1], 12)
        if (date.getDate() !== +parts[1] || date.getMonth() !== parts[2] - 1)
            return ""
        return parts[3] + "-" + parts[2].padStart(2, "0") + "-" + parts[1].padStart(2, "0")
    }

    // « 9:30 » ou « 9h30 » → « 09:30 », null si invalide
    function normalTime(text) {
        if (text.trim() === "")
            return ""
        const parts = /^(\d{1,2})\s*[:hH]\s*(\d{2})?$/.exec(text.trim())
        if (!parts || +parts[1] > 23 || +(parts[2] || 0) > 59)
            return null
        return parts[1].padStart(2, "0") + ":" + (parts[2] || "00")
    }

    function openFor(event, date) {
        eventId = event ? event.id : ""
        failure = ""
        titleField.text = event ? event.title : ""
        dateField.text = (event ? event.date : date).split("-").reverse().join("/")
        timeField.text = event ? event.time : ""
        colorBox.currentIndex = Math.max(0, colors.findIndex(c => event && c.value === event.color))
        noteField.text = event ? event.note : ""
        open()
        titleField.forceActiveFocus()
    }

    function submit() {
        const date = isoDate(dateField.text)
        const time = normalTime(timeField.text)
        if (titleField.text.trim() === "")
            failure = qsTr("Donnez un titre à l’événement.")
        else if (date === "")
            failure = qsTr("Date attendue : jj/mm/aaaa.")
        else if (time === null)
            failure = qsTr("Heure attendue : hh:mm.")
        else if (!store.save({ id: eventId, title: titleField.text, date: date, time: time,
                color: colors[colorBox.currentIndex].value, note: noteField.text }))
            failure = store.error
        else {
            close()
            saved(date)
        }
    }

    anchors.centerIn: parent
    width: Math.min(parent.width - 28, 400)
    height: Math.min(parent.height - 28, implicitHeight)
    modal: true
    title: eventId ? qsTr("Modifier l’événement") : qsTr("Nouvel événement")

    component FieldLabel: Text {
        color: Theme.mutedTextColor
        font.pixelSize: Theme.fontSmall
    }

    contentItem: Flickable {
        implicitHeight: form.implicitHeight
        contentHeight: form.implicitHeight
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        ScrollBar.vertical: NScrollBar {}

        ColumnLayout {
            id: form

            width: parent.width
            spacing: 5

            FieldLabel { text: qsTr("Titre") }
            NTextField {
                id: titleField
                Layout.fillWidth: true
                maximumLength: 100
                placeholderText: qsTr("Nom de l’événement")
                Accessible.name: qsTr("Titre")
                onAccepted: dialog.submit()
            }

            FieldLabel { text: qsTr("Date") }
            NTextField {
                id: dateField
                Layout.fillWidth: true
                placeholderText: qsTr("jj/mm/aaaa")
                Accessible.name: qsTr("Date")
                onAccepted: dialog.submit()
            }

            FieldLabel { text: qsTr("Heure (facultative)") }
            NTextField {
                id: timeField
                Layout.fillWidth: true
                placeholderText: "hh:mm"
                Accessible.name: qsTr("Heure")
                onAccepted: dialog.submit()
            }

            FieldLabel { text: qsTr("Couleur") }
            NComboBox {
                id: colorBox
                Layout.fillWidth: true
                model: dialog.colors
                textRole: "name"
                background: Rectangle {
                    radius: Theme.radiusControl
                    color: colorBox.hovered ? Theme.veilHoverColor : Theme.veilColor
                    border.width: colorBox.visualFocus ? 2 : 0
                    border.color: Theme.accentColor
                }
                Accessible.name: qsTr("Couleur")
            }

            FieldLabel { text: qsTr("Notes") }
            ScrollView {
                Layout.fillWidth: true
                Layout.preferredHeight: 70

                TextArea {
                    id: noteField
                    placeholderText: qsTr("Informations complémentaires")
                    placeholderTextColor: Theme.subtleTextColor
                    color: Theme.textColor
                    selectionColor: Theme.accentColor
                    selectedTextColor: Theme.inkColor
                    font.pixelSize: Theme.scaled(13)
                    wrapMode: TextEdit.Wrap
                    Accessible.name: qsTr("Notes")
                    KeyNavigation.priority: KeyNavigation.BeforeItem
                    KeyNavigation.tab: saveButton
                    background: Rectangle {
                        radius: Theme.radiusControl
                        color: Theme.veilColor
                        border.width: noteField.activeFocus ? 2 : 0
                        border.color: Theme.accentColor
                    }
                }
            }

            Text {
                Layout.fillWidth: true
                visible: text !== ""
                textFormat: Text.PlainText
                text: dialog.failure
                color: Theme.dangerColor
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.Wrap
            }
        }
    }

    footer: Item {
        implicitHeight: buttons.implicitHeight + 16

        RowLayout {
            id: buttons

            anchors {
                left: parent.left
                right: parent.right
                top: parent.top
                leftMargin: 16
                rightMargin: 16
            }
            spacing: 8

            NButton {
                visible: dialog.eventId !== ""
                text: qsTr("Supprimer")
                onClicked: confirmRemove.open()
            }
            Item { Layout.fillWidth: true }
            NButton {
                text: qsTr("Annuler")
                onClicked: dialog.close()
            }
            NButton {
                id: saveButton
                text: qsTr("Enregistrer")
                primary: true
                onClicked: dialog.submit()
            }
        }
    }

    NDialog {
        id: confirmRemove

        anchors.centerIn: parent
        modal: true
        title: qsTr("Supprimer cet événement ?")
        standardButtons: Dialog.Yes | Dialog.No
        onAccepted: {
            if (dialog.store.remove(dialog.eventId))
                dialog.close()
            else
                dialog.failure = dialog.store.error
        }
    }
}
