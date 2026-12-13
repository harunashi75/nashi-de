import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiUI
import NashiKit

// Centre de notifications (maquette Nashi DE 1.1 : #notifications),
// ouvert par le bouton cloche de la barre du haut : titre, bouton
// « Effacer », puis les notifications reçues.
Rectangle {
    id: root

    width: 350
    height: content.implicitHeight + 40

    radius: 28
    color: Theme.panelColor

    border.color: Theme.borderColor
    border.width: 1

    function open() {
        visible = true

        if (NotificationManager)
            NotificationManager.markAllAsRead()
    }

    function close() {
        visible = false
    }

    function toggle() {
        if (visible)
            close()
        else
            open()
    }

    readonly property int count:
        NotificationManager ? NotificationManager.count : 0

    ColumnLayout {
        id: content

        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            margins: 20
        }

        spacing: 10

        RowLayout {
            Layout.fillWidth: true

            Text {
                Layout.fillWidth: true

                text: qsTr("Notifications")
                color: Theme.textColor
                font.pixelSize: 20
                font.weight: Font.Bold
            }

            PanelButton {
                text: qsTr("Effacer")
                enabled: root.count > 0

                onClicked: NotificationManager.clearAll()
            }
        }

        Text {
            visible: root.count === 0

            text: qsTr("Aucune notification")
            color: Theme.mutedTextColor
            font.pixelSize: 14
        }

        ScrollView {
            id: scroll

            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(list.implicitHeight, 460)

            visible: root.count > 0
            clip: true

            Column {
                id: list

                width: scroll.availableWidth
                spacing: 8

                Repeater {
                    model: NotificationManager
                        ? NotificationManager.notifications
                        : []

                    delegate: NotificationCard {
                        required property var modelData

                        notification: modelData
                        width: list.width
                    }
                }
            }
        }
    }
}
