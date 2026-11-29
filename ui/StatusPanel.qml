import QtQuick
import QtQuick.Layouts
import NashiUI

// Panneau d'état (s'ouvre depuis la pastille en haut à droite), comme
// le panneau « Nova Desktop » de la maquette : profil, quatre tuiles
// d'état, et les actions d'alimentation.
Rectangle {
    id: root

    property color textColor: "#33253c"
    property color mutedColor: "#705e76"
    property color accentColor: "#d66fa2"
    property color accentSecondaryColor: "#f6b9d1"
    property color glassColor: Qt.rgba(1, 1, 1, 0.94)
    property color borderColor: Qt.rgba(1, 1, 1, 0.9)
    property color hairlineColor: Qt.rgba(0.47, 0.33, 0.55, 0.14)
    property bool dark: false

    property string themeMode: "auto"
    property string paletteName: "bubblegum"

    // Demande de fermeture du panneau (après une action)
    signal closeRequested()

    property bool powerMenuOpen: false

    implicitWidth: 360
    implicitHeight: column.implicitHeight + 36

    radius: 30
    color: glassColor

    border.color: borderColor
    border.width: 1

    readonly property color cardBase:
        dark ? Qt.rgba(1, 1, 1, 0.07) : Qt.rgba(1, 1, 1, 0.72)
    readonly property color cardHover:
        dark ? Qt.rgba(1, 1, 1, 0.13) : Qt.rgba(1, 1, 1, 0.98)

    // Les clics sur le panneau ne le ferment pas
    MouseArea {
        anchors.fill: parent
    }

    ColumnLayout {
        id: column

        anchors.fill: parent
        anchors.margins: 18

        spacing: 14

        // ========================================================
        // Profil
        // ========================================================

        RowLayout {
            Layout.fillWidth: true
            spacing: 14

            Rectangle {
                Layout.preferredWidth: 52
                Layout.preferredHeight: 52

                radius: 19

                gradient: Gradient {
                    orientation: Gradient.Horizontal

                    GradientStop {
                        position: 0
                        color: root.accentSecondaryColor
                    }

                    GradientStop {
                        position: 1
                        color: root.accentColor
                    }
                }

                Rectangle {
                    anchors.centerIn: parent
                    width: 16
                    height: 16
                    radius: 8
                    color: Qt.rgba(1, 1, 1, 0.92)
                }
            }

            ColumnLayout {
                spacing: 2

                Text {
                    text: "Nashi Desktop"

                    color: root.textColor
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                }

                Text {
                    text: "Nashi Design Language 1.0"

                    color: root.mutedColor
                    font.pixelSize: 11
                }
            }
        }

        // ========================================================
        // Tuiles d'état (toutes de la même taille)
        // ========================================================

        GridLayout {
            Layout.fillWidth: true

            columns: 2
            uniformCellWidths: true

            columnSpacing: 10
            rowSpacing: 10

            // Réseau
            Tile {
                title: !NetworkControl || !NetworkControl.networkConnected
                    ? "Hors ligne"
                    : NetworkControl.networkType === "Wired"
                        ? "Filaire"
                        : (NetworkControl.ssid !== ""
                            ? NetworkControl.ssid
                            : "Wi-Fi")

                subtitle: NetworkControl && NetworkControl.networkConnected
                    ? "Connecté"
                    : "Déconnecté"

                iconName: NetworkControl
                      && NetworkControl.networkType === "Wired"
                    ? "network-wired-symbolic"
                    : "network-wireless-symbolic"
            }

            // Batterie si elle existe, sinon le son
            Tile {
                title: PowerControl && PowerControl.batteryAvailable
                    ? (PowerControl.batteryPercent >= 0
                        ? PowerControl.batteryPercent + " %"
                        : "Batterie")
                    : (AudioControl ? AudioControl.volume + " %" : "—")

                subtitle: PowerControl && PowerControl.batteryAvailable
                    ? (PowerControl.batteryCharging
                        ? "En charge"
                        : "Sur batterie")
                    : "Volume"

                iconName: PowerControl && PowerControl.batteryAvailable
                    ? (PowerControl.batteryCharging
                        ? "battery-full-charging-symbolic"
                        : "battery-080-symbolic")
                    : "audio-volume-medium-symbolic"
            }

            // Apparence
            Tile {
                title: root.themeMode === "dark"
                    ? "Sombre"
                    : root.themeMode === "light" ? "Clair" : "Auto"

                subtitle: "Apparence"

                iconName: root.themeMode === "dark"
                    ? "weather-clear-night-symbolic"
                    : root.themeMode === "light"
                        ? "weather-clear-symbolic"
                        : "contrast-symbolic"
            }

            // Couleur d'accent
            Tile {
                title: root.paletteName === "mint"
                    ? "Menthe"
                    : root.paletteName === "sky" ? "Ciel" : "Sakura"

                subtitle: "Couleur"

                iconName: "preferences-desktop-color-symbolic"
                accent: true
            }
        }

        // ========================================================
        // Actions d'alimentation
        // ========================================================

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            PowerButton {
                label: "Verrouiller"
                icon: "system-lock-screen-symbolic"
                enabled: PowerControl ? PowerControl.canLock : false

                onActivated: {
                    PowerControl.lock()
                    root.closeRequested()
                }
            }

            PowerButton {
                label: "Veille"
                icon: "system-suspend-symbolic"
                enabled: PowerControl ? PowerControl.canSuspend : false

                onActivated: {
                    root.closeRequested()
                    PowerControl.suspend()
                }
            }

            PowerButton {
                label: "Alimentation"
                icon: "system-shutdown-symbolic"
                highlighted: root.powerMenuOpen

                onActivated: root.powerMenuOpen = !root.powerMenuOpen
            }
        }

        // ========================================================
        // Menu d'alimentation (second geste volontaire)
        // ========================================================

        ColumnLayout {
            Layout.fillWidth: true

            visible: root.powerMenuOpen
            spacing: 8

            MenuRow {
                label: "Éteindre"
                icon: "system-shutdown-symbolic"
                enabled: PowerControl ? PowerControl.canPowerOff : false

                onActivated: {
                    root.closeRequested()
                    PowerControl.powerOff()
                }
            }

            MenuRow {
                label: "Redémarrer"
                icon: "system-reboot-symbolic"
                enabled: PowerControl ? PowerControl.canReboot : false

                onActivated: {
                    root.closeRequested()
                    PowerControl.reboot()
                }
            }

            MenuRow {
                label: "Quitter la session"
                icon: "system-log-out-symbolic"

                onActivated: Qt.quit()
            }
        }
    }

    // ============================================================
    // Composants
    // ============================================================

    component Tile: Rectangle {
        property string title: ""
        property string subtitle: ""
        property string iconName: ""
        property bool accent: false

        Layout.fillWidth: true
        Layout.preferredHeight: 84

        radius: 22

        color: root.cardBase

        border.color: root.hairlineColor
        border.width: 1

        Column {
            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.right: tileIcon.left
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter

            spacing: 5

            Text {
                width: parent.width

                text: title

                color: root.textColor
                font.pixelSize: 14
                font.weight: Font.DemiBold

                elide: Text.ElideRight
            }

            Text {
                width: parent.width

                text: subtitle

                color: root.mutedColor
                font.pixelSize: 11

                elide: Text.ElideRight
            }
        }

        NIcon {
            id: tileIcon

            anchors.right: parent.right
            anchors.rightMargin: 16
            anchors.verticalCenter: parent.verticalCenter

            name: iconName
            tint: accent ? root.accentColor : root.mutedColor
            size: 20
        }
    }

    component PowerButton: Rectangle {
        id: powerButton

        property string label: ""
        property string icon: ""
        property bool highlighted: false

        signal activated()

        Layout.fillWidth: true
        Layout.preferredHeight: 46

        radius: height / 2

        opacity: enabled ? 1 : 0.4

        color: highlighted
            ? Qt.rgba(
                root.accentColor.r,
                root.accentColor.g,
                root.accentColor.b,
                0.18)
            : powerMouse.containsMouse && enabled
                ? root.cardHover
                : root.cardBase

        border.color: highlighted ? root.accentColor : root.hairlineColor
        border.width: 1

        Behavior on color {
            ColorAnimation {
                duration: 120
            }
        }

        Row {
            anchors.centerIn: parent
            spacing: 6

            NIcon {
                anchors.verticalCenter: parent.verticalCenter

                name: powerButton.icon
                tint: powerButton.highlighted
                    ? root.accentColor
                    : root.textColor
                size: 16
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter

                text: powerButton.label

                color: root.textColor
                font.pixelSize: 11
                font.weight: Font.Medium
            }
        }

        MouseArea {
            id: powerMouse

            anchors.fill: parent

            enabled: powerButton.enabled
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor

            onClicked: powerButton.activated()
        }
    }

    component MenuRow: Rectangle {
        id: menuRow

        property string label: ""
        property string icon: ""

        signal activated()

        Layout.fillWidth: true
        Layout.preferredHeight: 48

        radius: 18

        opacity: enabled ? 1 : 0.4

        color: rowMouse.containsMouse && enabled
            ? root.cardHover
            : root.cardBase

        border.color: root.hairlineColor
        border.width: 1

        Row {
            anchors.left: parent.left
            anchors.leftMargin: 18
            anchors.verticalCenter: parent.verticalCenter

            spacing: 12

            NIcon {
                anchors.verticalCenter: parent.verticalCenter

                name: menuRow.icon
                tint: root.mutedColor
                size: 18
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter

                text: menuRow.label

                color: root.textColor
                font.pixelSize: 13
                font.weight: Font.Medium
            }
        }

        MouseArea {
            id: rowMouse

            anchors.fill: parent

            enabled: menuRow.enabled
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor

            onClicked: menuRow.activated()
        }
    }
}
