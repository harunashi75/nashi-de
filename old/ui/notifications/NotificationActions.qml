import QtQuick
import NashiUI
import NashiKit

// Les boutons qu'une application joint à sa notification (« Ouvrir »,
// « Afficher dans le dossier »…). « actions » : la liste de la norme, clé puis
// libellé ; « default » n'a pas de bouton, c'est le clic sur la notification.
Row {
    id: row

    property int notificationId: 0
    property var actions: []
    property color textColor: Theme.textColor
    property color buttonColor: Theme.surfaceHoverColor

    // Après un clic : la notification a servi
    signal invoked()

    function buttons(list) {
        const result = []
        for (let at = 0; at + 1 < (list ? list.length : 0); at += 2) {
            if (list[at] !== "default" && list[at + 1] !== "")
                result.push({ key: list[at], label: list[at + 1] })
        }
        return result
    }

    spacing: 6
    visible: repeater.count > 0

    Repeater {
        id: repeater

        model: row.buttons(row.actions)

        delegate: Rectangle {
            id: button

            required property var modelData

            width: label.implicitWidth + 22
            height: 28
            radius: 14
            color: area.containsMouse ? Qt.lighter(row.buttonColor, 1.12) : row.buttonColor
            border.width: activeFocus ? 2 : 0
            border.color: Theme.accentColor

            activeFocusOnTab: true
            Accessible.role: Accessible.Button
            Accessible.name: modelData.label
            Accessible.onPressAction: run()
            Keys.onReturnPressed: run()
            Keys.onSpacePressed: run()

            function run() {
                NotificationManager.invokeAction(row.notificationId, modelData.key)
                row.invoked()
            }

            Text {
                id: label

                anchors.centerIn: parent
                text: button.modelData.label
                textFormat: Text.PlainText
                color: row.textColor
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }

            MouseArea {
                id: area

                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: button.run()
            }
        }
    }
}
