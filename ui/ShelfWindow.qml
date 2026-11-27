import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

// Étagère verticale à droite (la « Flow Shelf » de la maquette) :
// centre de contrôle, notifications, thème.
Window {
    id: shelfWindow

    required property var shell

    signal controlCenterRequested()
    signal notificationsRequested()

    readonly property int topOffset: 72
    readonly property int sideOffset: 16
    readonly property int buttonSize: 44

    visible: true
    title: "Nashi Shelf"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    width: buttonSize + 16
    height: column.implicitHeight + 16

    LayerShell.Window.scope: "nashi-shelf"
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.anchors:
        LayerShell.Window.AnchorTop | LayerShell.Window.AnchorRight
    LayerShell.Window.margins.top: topOffset
    LayerShell.Window.margins.right: sideOffset
    LayerShell.Window.exclusionZone: 0
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityNone

    Rectangle {
        anchors.fill: parent

        radius: width / 2

        color: shell.glassColor
        border.color: shell.borderColor
        border.width: 1

        Column {
            id: column

            anchors.centerIn: parent
            spacing: 8

            ShelfButton {
                icon: "preferences-system-symbolic"
                tooltip: "Centre de contrôle"

                onClicked: shelfWindow.controlCenterRequested()
            }

            ShelfButton {
                icon: "notifications-symbolic"
                tooltip: "Notifications"

                badge: NotificationManager
                    ? NotificationManager.unreadCount
                    : 0

                onClicked: shelfWindow.notificationsRequested()
            }

            ShelfButton {
                icon: shell.themeMode === "dark"
                    ? "weather-clear-night-symbolic"
                    : shell.themeMode === "light"
                        ? "weather-clear-symbolic"
                        : "contrast-symbolic"

                tooltip: shell.themeMode === "dark"
                    ? "Thème : sombre"
                    : shell.themeMode === "light"
                        ? "Thème : clair"
                        : "Thème : auto"

                onClicked: shell.cycleTheme()
            }
        }
    }

    component ShelfButton: Rectangle {
        id: button

        property string icon: ""
        property string tooltip: ""
        property int badge: 0

        signal clicked()

        width: shelfWindow.buttonSize
        height: shelfWindow.buttonSize
        radius: width / 2

        color: mouse.containsMouse
            ? shell.accentSoftColor
            : "transparent"

        Behavior on color {
            ColorAnimation {
                duration: 140
            }
        }

        NIcon {
            anchors.centerIn: parent

            name: button.icon
            tint: shell.mutedTextColor
            size: 19
        }

        Rectangle {
            visible: button.badge > 0

            anchors.top: parent.top
            anchors.right: parent.right
            anchors.topMargin: 3
            anchors.rightMargin: 3

            width: Math.max(16, badgeText.implicitWidth + 8)
            height: 16
            radius: 8

            color: shell.accentColor

            Text {
                id: badgeText

                anchors.centerIn: parent

                text: button.badge
                color: "white"
                font.pixelSize: 9
                font.bold: true
            }
        }

        MouseArea {
            id: mouse

            anchors.fill: parent

            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor

            onClicked: button.clicked()
        }
    }
}
