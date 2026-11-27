import QtQuick
import QtQuick.Layouts

Rectangle {
    id: panelRoot

    readonly property var novaRoot:
        Window.window

    height: 46
    radius: 15

    // Main.qml fournit ces couleurs via le parent.
    color: novaRoot && novaRoot.glassColor !== undefined
        ? novaRoot.glassColor
        : Qt.rgba(0.11, 0.12, 0.14, 0.72)

    border.color: novaRoot && novaRoot.borderColor !== undefined
        ? novaRoot.borderColor
        : Qt.rgba(1, 1, 1, 0.12)

    border.width: 1

    signal openQuickSettings()
    signal openNotifications()

    readonly property color novaText:
        novaRoot && novaRoot.textColor !== undefined
            ? novaRoot.textColor
            : "#f5f7fa"

    readonly property color novaMuted:
        novaRoot && novaRoot.mutedTextColor !== undefined
            ? novaRoot.mutedTextColor
            : "#aab2bf"

    readonly property color novaSubtle:
        novaRoot && novaRoot.subtleTextColor !== undefined
            ? novaRoot.subtleTextColor
            : "#858e9c"

    readonly property color novaHairline:
        novaRoot && novaRoot.hairlineColor !== undefined
            ? novaRoot.hairlineColor
            : Qt.rgba(1, 1, 1, 0.08)

    readonly property bool launcherOpen: launcher.visible

    function triggerLauncher() {
        launcher.toggle()
    }

    Shortcut {
        sequence: "Ctrl+Space"

        onActivated: {
            launcher.toggle()
        }
    }

    // ============================================================
    // Contenu
    // ============================================================

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 10

        spacing: 10

        // ========================================================
        // Gauche : Nova + recherche
        // ========================================================

        RowLayout {
            spacing: 10

            Text {
                text: "✨"
                color: panelRoot.novaText
                font.pixelSize: 18
                verticalAlignment: Text.AlignVCenter
            }

            Text {
                text: "Nova"
                color: panelRoot.novaText
                font.pixelSize: 14
                font.bold: true

                verticalAlignment: Text.AlignVCenter
            }

            Rectangle {
                id: searchButton

                Layout.preferredWidth: 310
                Layout.preferredHeight: 32

                radius: 10

                color: searchMouseArea.containsMouse
                    ? Qt.rgba(0.5, 0.5, 0.5, 0.13)
                    : Qt.rgba(0.5, 0.5, 0.5, 0.08)

                border.color: panelRoot.novaHairline
                border.width: 1

                Behavior on color {
                    ColorAnimation {
                        duration: 140
                    }
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 8

                    spacing: 8

                    Text {
                        text: "🔎"
                        font.pixelSize: 15
                    }

                    Text {
                        Layout.fillWidth: true

                        text: "Search applications…"
                        color: panelRoot.novaMuted
                        font.pixelSize: 11

                        elide: Text.ElideRight
                    }

                    Rectangle {
                        implicitWidth: shortcutText.implicitWidth + 12
                        implicitHeight: 21

                        radius: 6

                        color: Qt.rgba(
                            0.5,
                            0.5,
                            0.5,
                            0.07
                        )

                        border.color:
                            panelRoot.novaHairline

                        border.width: 1

                        Text {
                            id: shortcutText

                            anchors.centerIn: parent

                            text: "Ctrl Space"
                            color: panelRoot.novaSubtle

                            font.pixelSize: 9
                        }
                    }
                }

                MouseArea {
                    id: searchMouseArea

                    anchors.fill: parent

                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor

                    onClicked: {
                        panelRoot.triggerLauncher()
                    }
                }
            }
        }

        Item {
            Layout.fillWidth: true
        }

        // ========================================================
        // Droite : statut système
        // ========================================================

        RowLayout {
            id: statusLayout

            spacing: 10

            // Réseau
            Text {
                text: {
                    if (
                        NetworkControl
                        && NetworkControl.networkType === "Wired"
                    ) {
                        return "📶 Wired"
                    }

                    return "🛜 Wi-Fi"
                }

                color: panelRoot.novaMuted
                font.pixelSize: 11
            }

            // Volume
            Text {
                text: {
                    const volume =
                        AudioControl
                            ? AudioControl.volume
                            : 70

                    if (volume === 0) {
                        return "🔇"
                    }

                    if (volume < 35) {
                        return "🔈"
                    }

                    if (volume < 70) {
                        return "🔉"
                    }

                    return "🔊"
                }

                color: panelRoot.novaMuted
                font.pixelSize: 13
            }

            // ====================================================
            // Notifications
            // ====================================================

            Rectangle {
                id: notificationButton

                Layout.preferredWidth: 32
                Layout.preferredHeight: 32

                radius: 9

                color:
                    notificationMouseArea.containsMouse
                        ? Qt.rgba(0.5, 0.5, 0.5, 0.10)
                        : "transparent"

                Behavior on color {
                    ColorAnimation {
                        duration: 140
                    }
                }

                Text {
                    anchors.centerIn: parent

                    text: "🔔"

                    color: panelRoot.novaMuted
                    font.pixelSize: 14
                }

                // ========================================================
                // Badge notifications non lues
                // ========================================================

                Rectangle {
                    id: notificationBadge

                    visible:
                        NotificationManager
                        && NotificationManager.unreadCount > 0

                    anchors.top: parent.top
                    anchors.right: parent.right

                    anchors.topMargin: 1
                    anchors.rightMargin: 1

                    width: Math.max(
                        15,
                        badgeText.implicitWidth + 7
                    )

                    height: 15

                    radius: height / 2

                    color:
                        panelRoot.novaRoot
                        && panelRoot.novaRoot.accentColor !== undefined
                            ? panelRoot.novaRoot.accentColor
                            : "#4f8cff"

                    Text {
                        id: badgeText

                        anchors.centerIn: parent

                        text:
                            NotificationManager
                                ? NotificationManager.unreadCount
                                : ""

                        color: "white"

                        font.pixelSize: 8
                        font.bold: true
                    }
                }

                MouseArea {
                    id: notificationMouseArea

                    anchors.fill: parent

                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor

                    onClicked: {
                        panelRoot.openNotifications()
                    }
                }
            }

            // ====================================================
            // Horloge / bouton Control Center
            // ====================================================

            Rectangle {
                id: clockButton

                implicitWidth: clockRow.implicitWidth + 18
                implicitHeight: 32

                radius: 9

                color: clockMouseArea.containsMouse
                    ? Qt.rgba(0.5, 0.5, 0.5, 0.10)
                    : "transparent"

                Behavior on color {
                    ColorAnimation {
                        duration: 140
                    }
                }

                RowLayout {
                    id: clockRow

                    anchors.centerIn: parent
                    spacing: 5

                    Text {
                        id: clockText

                        color: panelRoot.novaText
                        font.pixelSize: 11

                        Timer {
                            interval: 1000
                            running: true
                            repeat: true
                            triggeredOnStart: true

                            onTriggered: {
                                const date = new Date()

                                clockText.text =
                                    date.toLocaleTimeString(
                                        Qt.locale(),
                                        "hh:mm"
                                    )
                            }
                        }
                    }

                    Text {
                        text: "▾"
                        color: panelRoot.novaMuted
                        font.pixelSize: 10
                    }
                }

                MouseArea {
                    id: clockMouseArea

                    anchors.fill: parent

                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor

                    onClicked: {
                        panelRoot.openQuickSettings()
                    }
                }
            }
        }
    }

    // ============================================================
    // Launcher
    // ============================================================

    Launcher {
        id: launcher

        anchors.top: panelRoot.bottom
        anchors.topMargin: 12
        anchors.horizontalCenter:
            panelRoot.horizontalCenter
    }
}