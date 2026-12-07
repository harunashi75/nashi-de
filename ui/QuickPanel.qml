import QtQuick
import QtQuick.Layouts
import NashiUI
import NashiKit

Rectangle {
    id: root

    signal closeRequested()

    // Liste des réseaux Wi-Fi dépliée
    property bool wifiOpen: false

    // Liste des sorties audio dépliée
    property bool outputsOpen: false

    implicitHeight: column.implicitHeight + 40

    radius: 28

    color: Theme.panelColor
    border.color: Theme.borderColor
    border.width: 1

    // Les clics dans le panneau ne le ferment pas
    MouseArea {
        anchors.fill: parent
    }

    ColumnLayout {
        id: column

        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            margins: 20
        }

        spacing: 0

        // Titre, et accès aux Réglages au-dessus de la colonne de droite
        RowLayout {
            Layout.fillWidth: true
            Layout.bottomMargin: 12

            Text {
                Layout.fillWidth: true

                text: qsTr("Réglages rapides")
                color: Theme.textColor
                font.pixelSize: 20
                font.weight: Font.Bold
            }

            PanelButton {
                Accessible.name: qsTr("Réglages")
                iconName: "preferences-system-symbolic"
                implicitWidth: 44

                onClicked: {
                    root.closeRequested()
                    AppLauncher.openSettings("")
                }
            }
        }

        // ========================================================
        // Tuiles
        // ========================================================

        GridLayout {
            Layout.fillWidth: true

            columns: 2
            columnSpacing: 10
            rowSpacing: 10
            uniformCellWidths: true

            PanelButton {
                Layout.fillWidth: true

                readonly property bool wifi:
                    NetworkControl && NetworkControl.wifiAvailable

                text: wifi ? "Wi-Fi" : qsTr("Réseau")
                iconName: wifi
                    ? "network-wireless-symbolic"
                    : "network-wired-symbolic"

                detail: {
                    if (!NetworkControl || !NetworkControl.networkConnected)
                        return wifi && !NetworkControl.wifiEnabled
                            ? qsTr("Désactivé")
                            : qsTr("Hors ligne")

                    if (NetworkControl.networkType === "Wired")
                        return qsTr("Filaire")

                    return NetworkControl.ssid !== ""
                        ? NetworkControl.ssid
                        : qsTr("Connecté")
                }

                active: wifi
                    ? NetworkControl.wifiEnabled
                    : NetworkControl && NetworkControl.networkConnected

                onClicked: {
                    if (wifi)
                        NetworkControl.toggleWifi()
                    else
                        AppLauncher.openSettings("network")
                }

                // Flèche : déplie la liste des réseaux, comme GNOME
                Rectangle {
                    visible: parent.wifi && NetworkControl.wifiEnabled

                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.rightMargin: 8

                    width: 30
                    height: 30
                    radius: 15

                    color: arrowMouse.containsMouse
                        ? Theme.withAlpha(Theme.inkColor, 0.18) : "transparent"
                    border.width: activeFocus ? 2 : 0
                    border.color: Theme.textColor

                    activeFocusOnTab: true
                    Accessible.role: Accessible.Button
                    Accessible.name: qsTr("Choisir un réseau Wi-Fi")
                    Accessible.onPressAction: root.wifiOpen = !root.wifiOpen
                    Keys.onReturnPressed: root.wifiOpen = !root.wifiOpen
                    Keys.onSpacePressed: root.wifiOpen = !root.wifiOpen

                    Text {
                        anchors.centerIn: parent

                        text: "›"
                        color: Theme.inkColor
                        font.pixelSize: 20
                        rotation: root.wifiOpen ? 90 : 0

                        Behavior on rotation {
                            NumberAnimation { duration: Theme.motionFast }
                        }
                    }

                    MouseArea {
                        id: arrowMouse

                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor

                        onClicked: root.wifiOpen = !root.wifiOpen
                    }
                }
            }

            PanelButton {
                Layout.fillWidth: true

                readonly property bool available:
                    BluetoothControl && BluetoothControl.bluetoothAvailable
                readonly property var connectedDevices: available
                    ? BluetoothControl.bluetoothDevices.filter(device => device.connected) : []

                text: qsTr("Bluetooth")
                iconName: "preferences-system-bluetooth-symbolic"
                detail: !available
                    ? qsTr("Indisponible")
                    : !BluetoothControl.bluetoothEnabled ? qsTr("Désactivé")
                    : connectedDevices.length > 0 ? connectedDevices[0].name
                    : qsTr("Activé")

                enabled: available
                active: available && BluetoothControl.bluetoothEnabled

                onClicked: BluetoothControl.toggleBluetooth()
            }

            // Allumée en mode sombre, éteinte en mode clair
            PanelButton {
                Layout.fillWidth: true

                text: qsTr("Mode sombre")
                iconName: Theme.darkMode ? "weather-clear-night-symbolic" : ""
                iconSource: Theme.darkMode ? "" : "qrc:/qt/qml/NashiKit/icons/shell-sun.svg"
                iconSize: 20
                detail: Theme.darkMode ? qsTr("Activé") : qsTr("Désactivé")

                active: Theme.darkMode

                onClicked: {
                    if (Theme.darkMode)
                        ThemeManager.setLightMode()
                    else
                        ThemeManager.setDarkMode()
                }
            }

            PanelButton {
                Layout.fillWidth: true

                text: qsTr("Ne pas déranger")
                Accessible.description: qsTr("Notifications silencieuses")
                iconName: "notifications-disabled-symbolic"
                detail: ThemeManager.doNotDisturb ? qsTr("Activé") : qsTr("Désactivé")

                active: ThemeManager.doNotDisturb

                onClicked: ThemeManager.doNotDisturb = !ThemeManager.doNotDisturb
            }
        }

        Loader {
            Layout.fillWidth: true
            Layout.topMargin: 10

            active: root.wifiOpen && NetworkControl.wifiEnabled
            visible: active

            sourceComponent: WifiList {}
        }

        // ========================================================
        // Luminosité et volume (maquette : .group)
        // ========================================================

        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: 10

            implicitHeight: sliders.implicitHeight + 30

            radius: Theme.radiusMedium
            color: Theme.surfaceColor

            ColumnLayout {
                id: sliders

                anchors {
                    left: parent.left
                    right: parent.right
                    top: parent.top
                    margins: 15
                }

                spacing: 4

                SliderRow {
                    visible: DisplayControl && DisplayControl.brightnessAvailable

                    label: qsTr("Luminosité")
                    iconName: "display-brightness-symbolic"

                    from: 5
                    value: DisplayControl ? DisplayControl.brightness : 100

                    onMoved: (v) => DisplayControl.setBrightness(v)
                }

                SliderRow {
                    label: qsTr("Volume")
                    expandable: AudioControl && AudioControl.outputs.length > 1
                    expanded: root.outputsOpen
                    expandLabel: qsTr("Choisir la sortie audio")
                    onExpandRequested: root.outputsOpen = !root.outputsOpen
                    iconName: AudioControl && AudioControl.muted
                        ? "audio-volume-muted-symbolic"
                        : "audio-volume-high-symbolic"

                    value: AudioControl ? AudioControl.volume : 0

                    onMoved: (v) => {
                        if (AudioControl.muted && v > 0)
                            AudioControl.setMuted(false)

                        AudioControl.setVolume(v)
                    }
                }

                Loader {
                    Layout.fillWidth: true

                    active: root.outputsOpen && AudioControl.outputs.length > 1
                    visible: active

                    sourceComponent: OutputList {}
                }
            }
        }

        RowLayout {
            id: media

            readonly property var player: MediaControl.player

            visible: !!player.name
            Layout.fillWidth: true
            Layout.topMargin: 10
            spacing: 4

            ColumnLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                spacing: 1

                Text {
                    Layout.fillWidth: true
                    text: media.player.title || media.player.name || ""
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    color: Theme.textColor
                    font.weight: Font.DemiBold
                }
                Text {
                    Layout.fillWidth: true
                    text: media.player.artist || (media.player.title ? media.player.name : "") || ""
                    visible: text !== ""
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    color: Theme.mutedTextColor
                    font.pixelSize: 12
                }
            }

            MediaButton {
                text: qsTr("Piste précédente")
                iconName: "media-skip-backward-symbolic"
                enabled: !!media.player.canPrevious
                onClicked: MediaControl.previous()
            }
            MediaButton {
                text: media.player.playing ? qsTr("Mettre en pause") : qsTr("Lire")
                iconName: media.player.playing ? "media-playback-pause-symbolic" : "media-playback-start-symbolic"
                enabled: !!media.player.canPlayPause
                onClicked: MediaControl.playPause()
            }
            MediaButton {
                text: qsTr("Piste suivante")
                iconName: "media-skip-forward-symbolic"
                enabled: !!media.player.canNext
                onClicked: MediaControl.next()
            }
        }

        // Batterie, sur les machines qui en ont une
        Text {
            Layout.topMargin: 10
            visible: !!PowerControl && PowerControl.batteryAvailable
            Layout.fillWidth: true

            text: visible
                ? (PowerControl.batteryCharging ? qsTr("Batterie · %1 % · en charge") : qsTr("Batterie · %1 %"))
                    .arg(PowerControl.batteryPercent)
                : ""

            color: Theme.mutedTextColor
            font.pixelSize: 13
        }
    }

    component MediaButton: ShellButton {
        id: button
        required property string iconName
        implicitWidth: 34
        Accessible.name: text
        contentItem: NIcon {
            name: button.iconName
            size: 18
            tint: Theme.textColor
            opacity: button.enabled ? 1 : Theme.disabledOpacity
        }
    }

    // Ligne « ☀ Luminosité » + curseur
    component SliderRow: ColumnLayout {
        id: sliderRow

        property string label: ""
        property string iconName: ""
        property real from: 0
        property real value: 0

        // Flèche à droite du libellé : déplie une liste (sorties audio)
        property bool expandable: false
        property bool expanded: false
        property string expandLabel: ""

        signal moved(int value)
        signal expandRequested()

        Layout.fillWidth: true
        spacing: 2

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            NIcon {
                name: sliderRow.iconName
                tint: Theme.textColor
                size: 18
            }

            Text {
                Layout.fillWidth: true
                text: sliderRow.label
                color: Theme.textColor
                font.pixelSize: 14
            }

            Rectangle {
                visible: sliderRow.expandable

                implicitWidth: 28
                implicitHeight: 28
                radius: 14

                color: expandMouse.containsMouse || activeFocus
                    ? Theme.surfaceHoverColor : "transparent"
                border.width: activeFocus ? 2 : 0
                border.color: Theme.accentTextColor

                activeFocusOnTab: true
                Accessible.role: Accessible.Button
                Accessible.name: sliderRow.expandLabel
                Accessible.onPressAction: sliderRow.expandRequested()
                Keys.onReturnPressed: sliderRow.expandRequested()
                Keys.onSpacePressed: sliderRow.expandRequested()

                Text {
                    anchors.centerIn: parent

                    text: "›"
                    color: Theme.textColor
                    font.pixelSize: 20
                    rotation: sliderRow.expanded ? 90 : 0

                    Behavior on rotation {
                        NumberAnimation { duration: Theme.motionFast }
                    }
                }

                MouseArea {
                    id: expandMouse

                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor

                    onClicked: sliderRow.expandRequested()
                }
            }
        }

        NSlider {
            Layout.fillWidth: true

            from: sliderRow.from
            to: 100
            stepSize: 1
            value: sliderRow.value

            trackColor: Theme.panelColor

            onMoved: sliderRow.moved(Math.round(value))
        }
    }
}
