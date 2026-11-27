import QtQuick
import QtQuick.Layouts

Rectangle {
    id: panelRoot

    readonly property var novaRoot:
        Window.window

    height: 48
    radius: height / 2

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

            // Marque : pastille dégradée + nom en serif
            Rectangle {
                Layout.preferredWidth: 26
                Layout.preferredHeight: 26

                radius: 9

                gradient: Gradient {
                    orientation: Gradient.Horizontal

                    GradientStop {
                        position: 0
                        color: panelRoot.novaRoot
                            ? panelRoot.novaRoot.accentSecondaryColor
                            : "#f6b9d1"
                    }

                    GradientStop {
                        position: 1
                        color: panelRoot.novaRoot
                            ? panelRoot.novaRoot.accentColor
                            : "#d66fa2"
                    }
                }

                Rectangle {
                    anchors.centerIn: parent
                    width: 8
                    height: 8
                    radius: 4
                    color: Qt.rgba(1, 1, 1, 0.9)
                }
            }

            RowLayout {
                spacing: 4

                Text {
                    text: "Nashi"
                    color: panelRoot.novaText

                    font.family: panelRoot.novaRoot
                        ? panelRoot.novaRoot.serifFamily
                        : "serif"
                    font.pixelSize: 17
                    font.letterSpacing: -0.4

                    verticalAlignment: Text.AlignVCenter
                }

                Text {
                    text: "DE"
                    color: panelRoot.novaRoot
                        ? panelRoot.novaRoot.accentColor
                        : "#d66fa2"

                    font.family: panelRoot.novaRoot
                        ? panelRoot.novaRoot.serifFamily
                        : "serif"
                    font.pixelSize: 10
                    font.italic: true

                    Layout.alignment: Qt.AlignBottom
                    Layout.bottomMargin: 2
                }
            }

            Rectangle {
                id: searchButton

                Layout.preferredWidth: 320
                Layout.preferredHeight: 34

                radius: height / 2

                color: searchMouseArea.containsMouse
                    ? Qt.rgba(1, 1, 1, panelRoot.novaRoot && panelRoot.novaRoot.darkMode ? 0.12 : 0.85)
                    : Qt.rgba(1, 1, 1, panelRoot.novaRoot && panelRoot.novaRoot.darkMode ? 0.07 : 0.55)

                border.color: panelRoot.novaHairline
                border.width: 1

                Behavior on color {
                    ColorAnimation {
                        duration: 140
                    }
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 14
                    anchors.rightMargin: 8

                    spacing: 8

                    NIcon {
                        name: "system-search-symbolic"
                        tint: panelRoot.novaMuted
                        size: 15
                    }

                    Text {
                        Layout.fillWidth: true

                        text: "Rechercher une application…"
                        color: panelRoot.novaMuted
                        font.pixelSize: 12

                        elide: Text.ElideRight
                    }

                    Rectangle {
                        implicitWidth: shortcutText.implicitWidth + 14
                        implicitHeight: 22

                        radius: height / 2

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
            RowLayout {
                spacing: 6

                NIcon {
                    name: NetworkControl
                          && NetworkControl.networkType === "Wired"
                        ? "network-wired-symbolic"
                        : "network-wireless-symbolic"
                    tint: panelRoot.novaMuted
                    size: 16
                }

                Text {
                    text: NetworkControl
                          && NetworkControl.networkType === "Wired"
                        ? "Filaire"
                        : "Wi-Fi"

                    color: panelRoot.novaMuted
                    font.pixelSize: 12
                }
            }

            // Volume
            NIcon {
                readonly property int volume:
                    AudioControl ? AudioControl.volume : 70

                name: volume === 0
                    ? "audio-volume-muted-symbolic"
                    : volume < 35
                        ? "audio-volume-low-symbolic"
                        : volume < 70
                            ? "audio-volume-medium-symbolic"
                            : "audio-volume-high-symbolic"

                tint: panelRoot.novaMuted
                size: 17
            }

            // ====================================================
            // Notifications
            // ====================================================

            Rectangle {
                id: notificationButton

                Layout.preferredWidth: 34
                Layout.preferredHeight: 34

                radius: width / 2

                color:
                    notificationMouseArea.containsMouse
                        ? Qt.rgba(0.5, 0.35, 0.55, 0.12)
                        : "transparent"

                Behavior on color {
                    ColorAnimation {
                        duration: 140
                    }
                }

                NIcon {
                    anchors.centerIn: parent

                    name: "notifications-symbolic"
                    tint: panelRoot.novaMuted
                    size: 17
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

                implicitWidth: clockRow.implicitWidth + 24
                implicitHeight: 34

                radius: height / 2

                color: clockMouseArea.containsMouse
                    ? (panelRoot.novaRoot
                        ? panelRoot.novaRoot.accentSoftColor
                        : Qt.rgba(0.8, 0.4, 0.6, 0.16))
                    : (panelRoot.novaRoot
                        ? panelRoot.novaRoot.accentSofterColor
                        : Qt.rgba(0.8, 0.4, 0.6, 0.08))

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
                        font.pixelSize: 12
                        font.weight: Font.DemiBold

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