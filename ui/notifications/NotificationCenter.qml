import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import ".."
import NashiUI

Rectangle {
    id: root

    width: 360
    height: Math.min(540, Math.max(200, contentColumn.implicitHeight + 36))

    property color textColor: "#f5f7fa"
    property color mutedColor: "#aab2bf"
    property color accentColor: "#4f8cff"
    property color surfaceColor: Qt.rgba(0.09, 0.11, 0.16, 0.92)
    property color cardColor: Qt.rgba(0.5, 0.5, 0.5, 0.08)
    property color hairlineColor: Qt.rgba(1, 1, 1, 0.08)

    radius: 30
    color: surfaceColor

    border.color: hairlineColor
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

                    color: root.textColor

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

                    color: root.mutedColor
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
                        ? Qt.rgba(1, 1, 1, 0.5)
                        : root.cardColor

                border.color: root.hairlineColor
                border.width: 1

                Text {
                    anchors.centerIn: parent

                    text: "Tout effacer"

                    color: root.textColor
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
                    tint: root.mutedColor
                    size: 30
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter

                    text: "Tout est à jour"

                    color: root.textColor
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter

                    text: "Les nouvelles notifications apparaîtront ici"

                    color: root.mutedColor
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

                    delegate: Rectangle {
                        required property var modelData

                        property int urgency:
                            modelData.urgency !== undefined
                                ? modelData.urgency
                                : 1

                        width: notificationList.width
                        height: notificationContent.implicitHeight + 22

                        radius: 22

                        color:
                            modelData.read
                                ? root.cardColor
                                : Qt.rgba(
                                    root.accentColor.r,
                                    root.accentColor.g,
                                    root.accentColor.b,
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
                                : modelData.read
                                    ? root.hairlineColor
                                    : Qt.rgba(
                                        root.accentColor.r,
                                        root.accentColor.g,
                                        root.accentColor.b,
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
                                    root.accentColor.r,
                                    root.accentColor.g,
                                    root.accentColor.b,
                                    0.15
                                )

                                NIcon {
                                    anchors.centerIn: parent

                                    name: "notifications-symbolic"
                                    tint: root.accentColor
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

                                        text: modelData.appName

                                        color: root.mutedColor

                                        font.pixelSize: 9
                                        font.bold: true

                                        elide: Text.ElideRight
                                    }

                                    Text {
                                        text: {
                                            const date =
                                                new Date(
                                                    modelData.timestamp
                                                )

                                            return Qt.formatTime(
                                                date,
                                                "HH:mm"
                                            )
                                        }

                                        color: root.mutedColor
                                        font.pixelSize: 8
                                    }
                                }

                                Text {
                                    Layout.fillWidth: true

                                    text: modelData.summary

                                    color: root.textColor

                                    font.pixelSize: 12
                                    font.bold: true

                                    wrapMode: Text.Wrap
                                }

                                Text {
                                    Layout.fillWidth: true

                                    visible: modelData.body !== ""

                                    text: modelData.body

                                    color: root.mutedColor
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
                                        ? root.accentColor
                                        : root.mutedColor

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
                                                    modelData.id
                                                )
                                        }
                                    }
                                }
                            }
                        }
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
                    ? Qt.rgba(1, 1, 1, 0.5)
                    : root.cardColor

            border.color: root.hairlineColor
            border.width: 1

            Text {
                anchors.centerIn: parent

                text: "+ Notification de test"

                color: root.textColor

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