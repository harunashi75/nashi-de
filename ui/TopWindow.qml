import QtQuick
import QtQuick.Layouts
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

import NashiUI
import NashiKit

// Barre du haut de Nashi DE 1.1 : une pilule pleine largeur, posée à
// 14 px du bord. À gauche les bureaux virtuels, au centre la date et
// l'heure, à droite les notifications et l'état du système.
// Surface layer-shell "Top" : elle réserve sa hauteur pour que les
// fenêtres maximisées s'arrêtent dessous.
Window {
    id: topWindow

    // Fenêtre de fond du shell (plein écran) : sert pour la largeur
    required property Window shell

    signal openStatusPanel()
    signal openNotifications()
    signal showTrayOverflow()

    readonly property int trayLimit: Math.max(1, Math.min(6, Math.floor((width - 520) / 40)))
    readonly property var activeTrayItems: TrayService.items.filter(item => !item.passive)
    readonly property var trayOverflow: activeTrayItems.slice(trayLimit)
        .concat(TrayService.items.filter(item => item.passive))

    // ------------------------------------------------------------
    // Géométrie
    // ------------------------------------------------------------

    readonly property int topGap: Theme.desktopTopInset
    readonly property int sideGap: Theme.desktopSideInset
    readonly property int barHeight: Theme.topBarHeight

    // Bas de la barre : les panneaux s'ouvrent 14 px plus bas
    readonly property int barBottom: topGap + barHeight

    readonly property int reservedZone: barBottom + 6

    // ------------------------------------------------------------
    // Fenêtre
    // ------------------------------------------------------------

    visible: true
    title: "Nashi Top"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    width: shell.width
    height: reservedZone

    LayerShell.Window.scope: "nashi-top"
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.anchors:
        LayerShell.Window.AnchorTop
        | LayerShell.Window.AnchorLeft
        | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: reservedZone
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityNone

    // Heure affichée, rafraîchie à chaque minute
    property date now: new Date()

    Timer {
        interval: 1000
        running: true
        repeat: true

        onTriggered: {
            const current = new Date()

            if (current.getMinutes() !== topWindow.now.getMinutes()
                || current.getDate() !== topWindow.now.getDate())
                topWindow.now = current
        }
    }

    Rectangle {
        id: bar

        anchors {
            top: parent.top
            topMargin: topWindow.topGap
            left: parent.left
            leftMargin: topWindow.sideGap
            right: parent.right
            rightMargin: topWindow.sideGap
        }

        height: topWindow.barHeight
        radius: Theme.topBarRadius

        color: Theme.glassColor
        border.color: Theme.borderColor
        border.width: 1

        // --------------------------------------------------------
        // Gauche : bureaux virtuels
        // --------------------------------------------------------

        BarButton {
            id: workspaces

            anchors.left: parent.left
            anchors.leftMargin: 7
            anchors.verticalCenter: parent.verticalCenter

            visible: WorkspaceControl.count > 1

            onClicked: WorkspaceControl.next()

            Row {
                spacing: 6

                Repeater {
                    model: WorkspaceControl.count

                    Rectangle {
                        required property int index

                        readonly property bool current:
                            index === WorkspaceControl.currentIndex

                        width: 9
                        height: 9
                        radius: 4.5

                        color: current ? Theme.textColor : "transparent"
                        border.color: Theme.textColor
                        border.width: 1.5

                        Behavior on color {
                            ColorAnimation {
                                duration: Theme.motionFast
                            }
                        }
                    }
                }
            }
        }

        // --------------------------------------------------------
        // Centre : date · heure
        // --------------------------------------------------------

        Text {
            anchors.centerIn: parent

            text: (topWindow.width > 660
                   ? topWindow.now.toLocaleDateString(Qt.locale("fr_FR"), "ddd d MMM") + "  ·  "
                   : "") + Qt.formatTime(topWindow.now, "HH:mm")

            color: Theme.textColor
            font.pixelSize: 14
            font.weight: Font.Medium
        }

        // --------------------------------------------------------
        // Droite : notifications, état du système
        // --------------------------------------------------------

        Row {
            anchors.right: parent.right
            anchors.rightMargin: 7
            anchors.verticalCenter: parent.verticalCenter

            spacing: 6

            Row {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2
                visible: topWindow.activeTrayItems.length > 0

                Repeater {
                    model: topWindow.activeTrayItems.slice(0, topWindow.trayLimit)

                    TrayButton {
                        required property var modelData
                        width: implicitWidth
                        height: implicitHeight
                        trayItem: modelData
                    }
                }
            }

            BarButton {
                visible: topWindow.trayOverflow.length > 0
                implicitWidth: 34
                Accessible.role: Accessible.Button
                Accessible.name: "Afficher les icônes d’applications"
                onClicked: topWindow.showTrayOverflow()

                NIcon {
                    name: "go-down-symbolic"
                    tint: Theme.textColor
                    size: 15
                }
            }

            BarButton {

                onClicked: topWindow.openNotifications()

                NIcon {
                    name: "notifications-symbolic"
                    tint: Theme.textColor
                    size: 16
                }

                // Pastille des non lues
                Rectangle {
                    readonly property int unread:
                        NotificationManager
                            ? NotificationManager.unreadCount
                            : 0

                    visible: unread > 0

                    width: Math.max(16, unreadText.implicitWidth + 8)
                    height: 16
                    radius: 8

                    color: Theme.accentColor

                    Text {
                        id: unreadText

                        anchors.centerIn: parent

                        text: parent.unread > 9 ? "9+" : parent.unread
                        color: Theme.inkColor
                        font.pixelSize: 10
                        font.weight: Font.Bold
                    }
                }
            }

            BarButton {

                onClicked: topWindow.openStatusPanel()

                // Réseau
                NIcon {
                    name: {
                        if (!NetworkControl
                            || !NetworkControl.networkConnected)
                            return "network-offline-symbolic"

                        return NetworkControl.networkType === "Wired"
                            ? "network-wired-symbolic"
                            : "network-wireless-symbolic"
                    }

                    tint: Theme.textColor
                    size: 16
                }

                // Volume
                NIcon {
                    readonly property int volume:
                        AudioControl ? AudioControl.volume : 70

                    readonly property bool muted:
                        AudioControl ? AudioControl.muted : false

                    name: muted || volume === 0
                        ? "audio-volume-muted-symbolic"
                        : volume < 35
                            ? "audio-volume-low-symbolic"
                            : volume < 70
                                ? "audio-volume-medium-symbolic"
                                : "audio-volume-high-symbolic"

                    tint: Theme.textColor
                    size: 16
                }

                // Batterie (seulement s'il y en a une)
                NIcon {
                    visible: PowerControl && PowerControl.batteryAvailable

                    name: PowerControl && PowerControl.batteryCharging
                        ? "battery-full-charging-symbolic"
                        : "battery-080-symbolic"

                    tint: Theme.textColor
                    size: 16
                }

                Text {
                    visible: PowerControl
                        && PowerControl.batteryAvailable
                        && PowerControl.batteryPercent >= 0

                    text: PowerControl
                        ? PowerControl.batteryPercent + " %"
                        : ""

                    color: Theme.textColor
                    font.pixelSize: 13
                    font.weight: Font.Medium
                }
            }
        }
    }

    // Bouton en pilule de la barre (fond surface, comme les <button>
    // de la maquette). Son contenu est posé en ligne.
    component BarButton: Rectangle {
        id: button

        default property alias content: contentRow.data

        signal clicked()

        implicitWidth: contentRow.implicitWidth + 28
        implicitHeight: 36

        radius: height / 2

        color: buttonMouse.containsMouse
            ? Theme.surfaceHoverColor
            : Theme.surfaceColor

        Behavior on color {
            ColorAnimation {
                duration: Theme.motionFast
            }
        }

        Row {
            id: contentRow

            anchors.centerIn: parent
            spacing: 10
        }

        MouseArea {
            id: buttonMouse

            anchors.fill: parent

            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor

            onClicked: button.clicked()
        }
    }
}
