import QtQuick
import QtQuick.Layouts
import NashiUI
import NashiKit

// Carte d'une notification dans le centre de notifications : icône,
// application, heure, résumé, corps et bouton de suppression. Teintée
// d'accent tant qu'elle n'est pas lue, bordée de rouge si urgente.
//
// `notification` : une entrée de NotificationManager.notifications.
Rectangle {
    id: card

    required property var notification

    property int urgency:
        card.notification.urgency !== undefined
            ? card.notification.urgency
            : 1

    height: notificationContent.implicitHeight + 22

    radius: 22

    color:
        card.notification.read
            ? Theme.cardColor
            : Qt.rgba(
                Theme.accentColor.r,
                Theme.accentColor.g,
                Theme.accentColor.b,
                0.13
            )

    border.color:
        urgency === 2
            ? Qt.rgba(
                1.0,
                0.35,
                0.35,
                0.55
            )
            : card.notification.read
                ? Theme.hairlineColor
                : Qt.rgba(
                    Theme.accentColor.r,
                    Theme.accentColor.g,
                    Theme.accentColor.b,
                    0.30
                )

    border.width:
        urgency === 2 ? 1.5 : 1

    RowLayout {
        id: notificationContent

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top

        anchors.margins: 11

        spacing: 10

        // ========================================
        // Icône
        // ========================================

        Rectangle {
            Layout.preferredWidth: 34
            Layout.preferredHeight: 34

            Layout.alignment: Qt.AlignTop

            radius: 14

            color: Qt.rgba(
                Theme.accentColor.r,
                Theme.accentColor.g,
                Theme.accentColor.b,
                0.15
            )

            NIcon {
                anchors.centerIn: parent

                name: "notifications-symbolic"
                tint: Theme.accentTextColor
                size: 17
            }
        }

        // ========================================
        // Texte
        // ========================================

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 3

            RowLayout {
                Layout.fillWidth: true

                Text {
                    Layout.fillWidth: true

                    text: card.notification.appName

                    color: Theme.mutedTextColor

                    font.pixelSize: 9
                    font.bold: true

                    elide: Text.ElideRight
                }

                Text {
                    text: {
                        const date =
                            new Date(
                                card.notification.timestamp
                            )

                        return Qt.formatTime(
                            date,
                            "HH:mm"
                        )
                    }

                    color: Theme.mutedTextColor
                    font.pixelSize: 8
                }
            }

            Text {
                Layout.fillWidth: true

                text: card.notification.summary

                color: Theme.textColor

                font.pixelSize: 12
                font.bold: true

                wrapMode: Text.Wrap
            }

            Text {
                Layout.fillWidth: true

                visible: card.notification.body !== ""

                text: card.notification.body

                color: Theme.mutedTextColor
                font.pixelSize: 10

                wrapMode: Text.Wrap
            }
        }

        // ========================================
        // Supprimer
        // ========================================

        Text {
            Layout.alignment: Qt.AlignTop

            text: "×"

            color:
                removeMouse.containsMouse
                    ? Theme.accentColor
                    : Theme.mutedTextColor

            font.pixelSize: 18

            MouseArea {
                id: removeMouse

                anchors.fill: parent
                anchors.margins: -6

                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor

                onClicked: {
                    if (NotificationManager) {
                        NotificationManager
                            .removeNotification(
                                card.notification.id
                            )
                    }
                }
            }
        }
    }
}
