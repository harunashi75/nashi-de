pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

// Fenêtre de confirmation Nashi
Dialog {
    id: dialog

    padding: 20

    // Le fond assombri suit les coins arrondis de la fenêtre
    Overlay.modal: Rectangle {
        radius: Window.window && Window.window.visibility === Window.Windowed ? Theme.radiusLarge : 0
        color: Qt.rgba(0, 0, 0, 0.4)
    }
    topPadding: 12

    background: Rectangle {
        radius: Theme.radiusCard
        color: Theme.panelColor
        border.color: Theme.borderColor
    }

    header: Text {
        textFormat: Text.PlainText
        text: dialog.title
        color: Theme.textColor
        font.pixelSize: 16
        font.weight: Font.DemiBold
        elide: Text.ElideRight
        leftPadding: 20
        rightPadding: 20
        topPadding: 18
    }

    footer: DialogButtonBox {
        padding: 16
        topPadding: 0
        spacing: 8
        alignment: Qt.AlignRight
        background: Item {}

        delegate: Button {
            id: choice

            readonly property bool primary:
                DialogButtonBox.buttonRole === DialogButtonBox.AcceptRole
                || DialogButtonBox.buttonRole === DialogButtonBox.YesRole

            implicitHeight: Theme.controlHeight
            leftPadding: 18
            rightPadding: 18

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
                color: choice.primary ? Theme.inkColor : Theme.textColor
                font.pixelSize: 13
                font.weight: Font.DemiBold
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }

            background: Rectangle {
                radius: Theme.radiusControl
                color: choice.primary
                    ? (choice.hovered ? Qt.lighter(Theme.accentColor, 1.08) : Theme.accentColor)
                    : (choice.hovered ? Theme.surfaceHoverColor : Theme.surfaceColor)
                border.width: choice.visualFocus ? 2 : 0
                border.color: Theme.textColor
            }
        }
    }
}
