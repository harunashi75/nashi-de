import QtQuick
import QtQuick.Layouts
import NashiUI
import NashiKit

// Une notification du centre de notifications (maquette Nashi DE 1.1 :
// .note) : titre en gras, texte, heure en petit. Liseré d'accent tant
// qu'elle n'est pas lue, rouge si elle est urgente ; × au survol pour
// la retirer.
//
// `notification` : une entrée de NotificationManager.notifications.
Rectangle {
    id: card

    required property var notification

    readonly property int urgency:
        notification.urgency !== undefined ? notification.urgency : 1
    readonly property var actions:
        notification.actions !== undefined ? notification.actions : []
    // Un clic sur la carte : l'action « default » de l'application
    readonly property bool hasDefault: actions.indexOf("default") % 2 === 0

    height: content.implicitHeight + 24

    Accessible.role: Accessible.StaticText
    Accessible.name: (notification.summary !== ""
        ? notification.summary : notification.appName)
    Accessible.description: notification.body

    radius: 16
    color: Theme.surfaceColor

    border.width: urgency === 2 || !notification.read ? 1 : 0
    border.color: urgency === 2
        ? Theme.dangerColor
        : Theme.withAlpha(Theme.accentColor, 0.55)

    // « À l'instant », « Il y a 5 min », sinon l'heure
    function age(timestamp) {
        const minutes = Math.floor((Date.now() - timestamp) / 60000)

        if (minutes < 1)
            return qsTr("À l'instant")

        if (minutes < 60)
            return qsTr("Il y a %1 min").arg(minutes)

        return Qt.formatTime(new Date(timestamp), "HH:mm")
    }

    ColumnLayout {
        id: content

        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            margins: 12
            rightMargin: 30
        }

        spacing: 4

        Text {
            Layout.fillWidth: true

            text: card.notification.summary !== ""
                ? card.notification.summary
                : card.notification.appName

            color: Theme.textColor
            font.pixelSize: 14
            font.weight: Font.Bold
            wrapMode: Text.Wrap
        }

        Text {
            Layout.fillWidth: true

            visible: text !== ""
            text: card.notification.body
            textFormat: Text.PlainText

            color: Theme.textColor
            font.pixelSize: 13
            wrapMode: Text.Wrap
            maximumLineCount: 4
            elide: Text.ElideRight
        }

        Text {
            Layout.fillWidth: true

            text: (card.notification.appName !== ""
                    && card.notification.summary !== ""
                        ? card.notification.appName + " · "
                        : "")
                + card.age(card.notification.timestamp)

            color: Theme.mutedTextColor
            font.pixelSize: 11
            elide: Text.ElideRight
        }

        NotificationActions {
            Layout.topMargin: 4
            notificationId: card.notification.id
            actions: card.actions
        }
    }

    MouseArea {
        id: hover

        anchors.fill: parent
        z: -1
        hoverEnabled: true
        acceptedButtons: card.hasDefault ? Qt.LeftButton : Qt.NoButton
        cursorShape: card.hasDefault ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: NotificationManager.invokeAction(card.notification.id, "default")
    }

    // Retirer
    Rectangle {
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 8

        width: 22
        height: 22
        radius: 11

        visible: hover.containsMouse || removeMouse.containsMouse || activeFocus

        activeFocusOnTab: true
        border.width: activeFocus ? 2 : 0
        border.color: Theme.accentColor
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Retirer la notification")
        Accessible.onPressAction: NotificationManager.removeNotification(card.notification.id)
        Keys.onReturnPressed: NotificationManager.removeNotification(card.notification.id)
        Keys.onSpacePressed: NotificationManager.removeNotification(card.notification.id)

        color: removeMouse.containsMouse
            ? Theme.surfaceHoverColor
            : "transparent"

        Text {
            anchors.centerIn: parent
            text: qsTr("×")
            color: Theme.mutedTextColor
            font.pixelSize: 16
        }

        MouseArea {
            id: removeMouse

            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor

            onClicked: NotificationManager.removeNotification(card.notification.id)
        }
    }
}
