import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiUI
import NashiKit

// Centre de notifications (étagère de droite) : liste des
// notifications reçues (NotificationCard), tout effacer.

Rectangle {
    id: root

    width: 360
    height: Math.min(540, Math.max(200, contentColumn.implicitHeight + 36))

    radius: 28
    color: Theme.strongGlassColor

    border.color: Theme.hairlineColor
    border.width: 1

    // ============================================================
    // API du panneau
    // ============================================================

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

    // ============================================================
    // Contenu
    // ============================================================

    ColumnLayout {
        id: contentColumn

        anchors.fill: parent
        anchors.margins: 14

        spacing: 12

        // ========================================================
        // Header
        // ========================================================

        RowLayout {
            Layout.fillWidth: true

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text {
                    text: "Notifications"

                    color: Theme.textColor

                    font.pixelSize: 18
                    font.weight: Font.DemiBold
                }

                Text {
                    text: {
                        if (!NotificationManager)
                            return "Indisponible"

                        const count = NotificationManager.count

                        if (count === 0)
                            return "Aucune notification"

                        if (count === 1)
                            return "1 notification"

                        return count + " notifications"
                    }

                    color: Theme.mutedTextColor
                    font.pixelSize: 10
                }
            }

            Rectangle {
                visible:
                    NotificationManager
                    && NotificationManager.count > 0

                width: 92
                height: 30

                radius: height / 2

                color:
                    clearMouse.containsMouse
                        ? Theme.surfaceHoverColor
                        : Theme.cardColor

                border.color: Theme.hairlineColor
                border.width: 1

                Text {
                    anchors.centerIn: parent

                    text: "Tout effacer"

                    color: Theme.textColor
                    font.pixelSize: 11
                    font.weight: Font.Medium
                }

                MouseArea {
                    id: clearMouse

                    anchors.fill: parent

                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor

                    onClicked: {
                        if (NotificationManager)
                            NotificationManager.clearAll()
                    }
                }
            }
        }

        // ========================================================
        // État vide
        // ========================================================

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 105

            visible:
                !NotificationManager
                || NotificationManager.count === 0

            Column {
                anchors.centerIn: parent
                spacing: 7

                NIcon {
                    anchors.horizontalCenter: parent.horizontalCenter

                    name: "notifications-symbolic"
                    tint: Theme.mutedTextColor
                    size: 30
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter

                    text: "Tout est à jour"

                    color: Theme.textColor
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter

                    text: "Les nouvelles notifications apparaîtront ici"

                    color: Theme.mutedTextColor
                    font.pixelSize: 9
                }
            }
        }

        // ========================================================
        // Liste
        // ========================================================

        ScrollView {
            id: notificationScroll

            Layout.fillWidth: true
            Layout.preferredHeight:
                NotificationManager
                && NotificationManager.count > 0
                    ? Math.min(
                        notificationList.implicitHeight,
                        400
                    )
                    : 0

            visible:
                NotificationManager
                && NotificationManager.count > 0

            clip: true

            Column {
                id: notificationList

                width: notificationScroll.availableWidth

                spacing: 8

                Repeater {
                    model:
                        NotificationManager
                            ? NotificationManager.notifications
                            : []

                    delegate: NotificationCard {
                        required property var modelData

                        notification: modelData
                        width: notificationList.width
                    }
                }
            }
        }

        // ========================================================
        // Bouton de développement
        // À supprimer lorsque D-Bus sera actif.
        // ========================================================

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 38

            radius: height / 2

            color:
                testMouse.containsMouse
                    ? Theme.surfaceHoverColor
                    : Theme.cardColor

            border.color: Theme.hairlineColor
            border.width: 1

            Text {
                anchors.centerIn: parent

                text: "+ Notification de test"

                color: Theme.textColor

                font.pixelSize: 11
                font.weight: Font.Medium
            }

            MouseArea {
                id: testMouse

                anchors.fill: parent

                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor

                onClicked: {
                    if (NotificationManager)
                        NotificationManager.addTestNotification()
                }
            }
        }
    }
}