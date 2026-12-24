pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

// Fenêtre de confirmation, en Calme : du papier au milieu, une question,
// des mots pour répondre
Dialog {
    id: dialog

    padding: 20

    // Le fond assombri suit les coins arrondis de la fenêtre
    Overlay.modal: Rectangle {
        radius: Window.window && Window.window.visibility === Window.Windowed ? Theme.radiusLarge : 0
        color: Theme.withAlpha(Theme.backgroundColor, 0.7)
    }
    topPadding: 12

    background: Rectangle {
        radius: Theme.radiusXLarge
        color: Theme.panelColor
        border.color: Theme.lineColor
    }

    header: Text {
        textFormat: Text.PlainText
        text: dialog.title
        color: Theme.textColor
        font.pixelSize: Theme.scaled(18)
        font.weight: Font.Light
        elide: Text.ElideRight
        leftPadding: 24
        rightPadding: 24
        topPadding: 22
    }

    footer: DialogButtonBox {
        padding: 20
        topPadding: 0
        spacing: 22
        alignment: Qt.AlignRight
        background: Item {}

        delegate: Button {
            id: choice

            readonly property bool primary:
                DialogButtonBox.buttonRole === DialogButtonBox.AcceptRole
                || DialogButtonBox.buttonRole === DialogButtonBox.YesRole

            implicitHeight: 32
            leftPadding: 0
            rightPadding: 0

            // Les boutons standard de Qt arrivent en anglais quand qtbase
            // n'a pas de catalogue pour la langue : on les traduit ici
            readonly property string label: {
                const plain = text.replace("&", "").replace(/(\.\.\.|…)$/, "")
                return ({ "OK": qsTr("OK"), "Cancel": qsTr("Annuler"), "Close": qsTr("Fermer"),
                    "Yes": qsTr("Oui"), "No": qsTr("Non"), "Open": qsTr("Ouvrir"),
                    "Save": qsTr("Enregistrer") })[plain] ?? plain
            }
            Accessible.name: label

            opacity: enabled ? 1 : Theme.disabledOpacity

            contentItem: Text {
                text: choice.label
                color: choice.primary || choice.hovered ? Theme.textColor : Theme.mutedTextColor
                font.pixelSize: Theme.scaled(14)
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }

            // Le choix principal est souligné de lumière
            background: Item {
                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 4
                    height: 1
                    color: choice.primary ? Theme.accentTextColor : Theme.textColor
                    visible: choice.primary || choice.visualFocus
                }
            }
        }
    }
}
