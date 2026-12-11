import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import NashiUI
import NashiKit

// Pulse (maquette Nashi Vision) : les réglages rapides en plein écran. À
// gauche l'état en une phrase, les boutons ronds et les curseurs ; à droite
// l'heure, ce qui tourne en fond et le résumé.
Rectangle {
    id: root

    signal closeRequested()
    signal notificationsRequested()
    // Choix de session (verrouiller, quitter, éteindre…) par-dessus Pulse
    property bool sessionOpen: false
    property string pendingSession: ""

    // Listes dépliées
    property bool wifiOpen: false
    property bool outputsOpen: false

    property date now: new Date()

    readonly property bool wide: width >= 900
    readonly property real margin: Math.max(24, Math.min(88, width * 0.06))
    readonly property bool wifi: NetworkControl && NetworkControl.wifiAvailable
    readonly property int unread: NotificationManager.unreadCount
    readonly property var player: MediaControl.player
    readonly property bool lowBattery: PowerControl.batteryAvailable
        && !PowerControl.batteryCharging && PowerControl.batteryPercent <= 20
    readonly property bool online: NetworkControl && NetworkControl.networkConnected
    // Mises à jour en attente (checkupdates), 0 si inconnu
    readonly property int updates: Math.max(0, UpdateWatcher.count)
    readonly property int downloads: HomeInfo.downloads.length

    // « 6 h 40 », « 45 min »
    function duration(minutes) {
        const hours = Math.floor(minutes / 60)
        return hours > 0 ? qsTr("%1 h %2").arg(hours).arg(String(minutes % 60).padStart(2, "0"))
                         : qsTr("%1 min").arg(minutes)
    }

    readonly property string headline: lowBattery ? qsTr("Pense à brancher.")
        : ThemeManager.doNotDisturb ? qsTr("Mode calme.")
        : !online ? qsTr("Hors ligne.")
        : unread > 0 || updates > 0 ? qsTr("Tout va bien.") : qsTr("Rien ne t’attend.")

    readonly property string state: {
        const lines = []
        if (PowerControl.batteryAvailable) {
            const minutes = PowerControl.batteryMinutes
            if (PowerControl.batteryCharging)
                lines.push(minutes > 0 ? qsTr("Batterie à %1 %, pleine dans %2.")
                                             .arg(PowerControl.batteryPercent).arg(duration(minutes))
                                       : qsTr("Batterie à %1 %, en charge.").arg(PowerControl.batteryPercent))
            else
                lines.push(minutes > 0 ? qsTr("Batterie à %1 %, pour %2.")
                                             .arg(PowerControl.batteryPercent).arg(duration(minutes))
                                       : qsTr("Batterie à %1 %.").arg(PowerControl.batteryPercent))
        }
        if (!online)
            lines.push(qsTr("Aucune connexion au réseau."))
        else if (NetworkControl.networkType === "Wired")
            lines.push(qsTr("Connecté par câble."))
        else if (NetworkControl.ssid !== "")
            lines.push(qsTr("Connecté à %1.").arg(NetworkControl.ssid))
        if (downloads > 0)
            lines.push(qsTr("%n téléchargement(s) tourne(nt) en fond.", "", downloads))
        if (ThemeManager.doNotDisturb)
            lines.push(qsTr("Les notifications attendent ton retour."))
        else if (unread === 0)
            lines.push(qsTr("Aucune alerte."))
        return lines.join(" ")
    }

    color: Theme.glass(Theme.withAlpha(Qt.color(Theme.darkMode ? "#0a0911" : "#f8f7ff"), 0.94))

    // Les clics dans Pulse ne le ferment pas
    MouseArea {
        anchors.fill: parent
    }

    Component.onCompleted: ReminderList.refresh()
    onVisibleChanged: if (visible) ReminderList.refresh()

    Timer {
        interval: 1000
        running: true
        repeat: true
        onTriggered: root.now = new Date()
    }

    Flickable {
        anchors.fill: parent
        contentWidth: width
        contentHeight: Math.max(height, page.implicitHeight + 2 * page.y)
        boundsBehavior: Flickable.StopAtBounds
        clip: true

        GridLayout {
            id: page

            x: root.margin
            y: Math.max(24, Math.min(72, root.height * 0.06))
            width: parent.width - 2 * root.margin
            columns: root.wide ? 2 : 1
            columnSpacing: Math.max(32, Math.min(96, root.width * 0.06))
            rowSpacing: 32

            // ====================================================
            // État, boutons et curseurs
            // ====================================================

            ColumnLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                spacing: root.height < 720 ? 16 : 26

                Label {
                    text: qsTr("PULSE")
                }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: root.headline
                    color: Theme.textColor
                    font {
                        family: "Ubuntu"
                        weight: Font.Light
                        pixelSize: Math.max(44, Math.min(root.height < 720 ? 60 : 92, root.width * 0.065))
                    }
                }
                Text {
                    Layout.fillWidth: true
                    Layout.maximumWidth: 640
                    wrapMode: Text.WordWrap
                    textFormat: Text.PlainText
                    text: root.state
                    color: Theme.mutedTextColor
                    font { family: "Ubuntu"; pixelSize: 19 }
                }

                Flow {
                    Layout.fillWidth: true
                    spacing: 16

                    RoundToggle {
                        text: root.wifi ? (root.online && NetworkControl.ssid !== "" ? NetworkControl.ssid : "Wi-Fi")
                                        : qsTr("Réseau")
                        iconName: root.wifi ? "network-wireless-symbolic" : "network-wired-symbolic"
                        active: root.wifi ? NetworkControl.wifiEnabled : root.online
                        onClicked: {
                            if (root.wifi)
                                NetworkControl.toggleWifi()
                            else {
                                root.closeRequested()
                                AppLauncher.openSettings("network")
                            }
                        }
                    }
                    RoundToggle {
                        readonly property bool available:
                            BluetoothControl && BluetoothControl.bluetoothAvailable
                        readonly property var connected: available
                            ? BluetoothControl.bluetoothDevices.filter(device => device.connected) : []

                        text: connected.length > 0 ? connected[0].name : "Bluetooth"
                        iconName: "preferences-system-bluetooth-symbolic"
                        enabled: available
                        active: available && BluetoothControl.bluetoothEnabled
                        onClicked: BluetoothControl.toggleBluetooth()
                    }
                    RoundToggle {
                        text: qsTr("Calme")
                        Accessible.description: qsTr("Notifications silencieuses")
                        iconName: "notifications-disabled-symbolic"
                        active: ThemeManager.doNotDisturb
                        onClicked: ThemeManager.doNotDisturb = !ThemeManager.doNotDisturb
                    }
                    RoundToggle {
                        text: qsTr("Sombre")
                        Accessible.description: qsTr("Mode sombre")
                        iconName: "weather-clear-night-symbolic"
                        active: Theme.darkMode
                        onClicked: {
                            if (Theme.darkMode)
                                ThemeManager.setLightMode()
                            else
                                ThemeManager.setDarkMode()
                        }
                    }
                    RoundToggle {
                        text: qsTr("Lumière nuit")
                        iconName: "display-brightness-symbolic"
                        enabled: NightLightSettings.available
                        active: NightLightSettings.running
                            || (NightLightSettings.active && NightLightSettings.mode === "Constant")
                        onClicked: NightLightSettings.setNow(!active)
                        Component.onCompleted: NightLightSettings.refresh()
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.maximumWidth: 600
                    spacing: 14

                    PillSlider {
                        label: AudioControl && AudioControl.muted ? qsTr("Son coupé") : qsTr("Volume")
                        value: AudioControl ? AudioControl.volume : 0
                        onChosen: level => {
                            if (AudioControl.muted && level > 0)
                                AudioControl.setMuted(false)
                            AudioControl.setVolume(level)
                        }
                    }
                    PillSlider {
                        visible: DisplayControl && DisplayControl.brightnessAvailable
                        label: qsTr("Luminosité")
                        from: 5
                        value: DisplayControl ? DisplayControl.brightness : 100
                        onChosen: level => DisplayControl.setBrightness(level)
                    }

                    Flow {
                        Layout.fillWidth: true
                        spacing: 10

                        PanelButton {
                            visible: root.wifi && NetworkControl.wifiEnabled
                            text: qsTr("Choisir un réseau")
                            active: root.wifiOpen
                            onClicked: root.wifiOpen = !root.wifiOpen
                        }
                        PanelButton {
                            visible: AudioControl && AudioControl.outputs.length > 1
                            text: qsTr("Sortie audio")
                            active: root.outputsOpen
                            onClicked: root.outputsOpen = !root.outputsOpen
                        }
                    }
                    Loader {
                        Layout.fillWidth: true
                        active: root.wifiOpen && NetworkControl.wifiEnabled
                        visible: active
                        sourceComponent: WifiList {}
                    }
                    Loader {
                        Layout.fillWidth: true
                        active: root.outputsOpen && AudioControl.outputs.length > 1
                        visible: active
                        sourceComponent: OutputList {}
                    }
                }
            }

            // ====================================================
            // Heure, en fond et résumé
            // ====================================================

            ColumnLayout {
                Layout.preferredWidth: root.wide ? Math.min(440, root.width * 0.34) : page.width
                Layout.maximumWidth: Layout.preferredWidth
                Layout.alignment: Qt.AlignTop
                Layout.topMargin: root.wide ? 44 : 0
                spacing: 30

                Column {
                    Text {
                        text: Qt.formatTime(root.now, "HH:mm")
                        color: Theme.textColor
                        font { family: "Ubuntu"; weight: Font.Light; pixelSize: 88; letterSpacing: -3 }
                    }
                    Text {
                        text: root.now.toLocaleDateString(Qt.locale(), qsTr("dddd d MMMM"))
                        color: Theme.mutedTextColor
                        font { family: "Ubuntu"; pixelSize: 17 }
                    }
                }

                // Icônes de zone de notification : le panneau Vision n'a pas de
                // place pour elles dans la barre
                ColumnLayout {
                    Layout.fillWidth: true
                    visible: TrayService.items.length > 0
                    spacing: 12

                    Label {
                        text: qsTr("APPLICATIONS ACTIVES")
                    }
                    Flow {
                        Layout.fillWidth: true
                        spacing: 10

                        Repeater {
                            model: TrayService.items

                            delegate: Rectangle {
                                required property var modelData

                                width: 52
                                height: 52
                                radius: 26
                                color: Theme.surfaceColor
                                opacity: modelData.passive ? 0.6 : 1

                                TrayButton {
                                    anchors.centerIn: parent
                                    width: 40
                                    height: 40
                                    trayItem: parent.modelData
                                    onSelected: root.closeRequested()
                                }
                            }
                        }
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Label {
                        text: qsTr("EN FOND")
                    }
                    Repeater {
                        model: HomeInfo.downloads

                        Rectangle {
                            id: download

                            required property var modelData

                            Layout.fillWidth: true
                            implicitHeight: 64
                            radius: 22
                            color: Theme.surfaceColor

                            Column {
                                anchors {
                                    left: parent.left
                                    right: parent.right
                                    margins: 22
                                    verticalCenter: parent.verticalCenter
                                }
                                spacing: 2

                                Text {
                                    width: parent.width
                                    textFormat: Text.PlainText
                                    elide: Text.ElideMiddle
                                    text: download.modelData.name
                                    color: Theme.textColor
                                    font { family: "Ubuntu"; pixelSize: 16 }
                                }
                                Text {
                                    text: qsTr("Téléchargement · %1 reçus")
                                        .arg(Qt.locale().formattedDataSize(download.modelData.bytes))
                                    color: Theme.mutedTextColor
                                    font { family: "Ubuntu"; pixelSize: 13 }
                                }
                            }
                        }
                    }
                    Text {
                        visible: !root.player.name && HomeInfo.downloads.length === 0
                        text: qsTr("Rien ne tourne en fond.")
                        color: Theme.mutedTextColor
                        font { family: "Ubuntu"; pixelSize: 15 }
                    }
                    Rectangle {
                        visible: !!root.player.name
                        Layout.fillWidth: true
                        implicitHeight: 76
                        radius: 22
                        color: Theme.surfaceColor

                        RowLayout {
                            anchors { fill: parent; leftMargin: 22; rightMargin: 12 }
                            spacing: 4

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                Text {
                                    Layout.fillWidth: true
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    text: root.player.title || root.player.name || ""
                                    color: Theme.textColor
                                    font { family: "Ubuntu"; pixelSize: 16 }
                                }
                                Text {
                                    Layout.fillWidth: true
                                    visible: text !== ""
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    text: root.player.artist || (root.player.title ? root.player.name : "") || ""
                                    color: Theme.mutedTextColor
                                    font { family: "Ubuntu"; pixelSize: 13 }
                                }
                            }
                            MediaButton {
                                text: qsTr("Piste précédente")
                                iconName: "media-skip-backward-symbolic"
                                enabled: !!root.player.canPrevious
                                onClicked: MediaControl.previous()
                            }
                            MediaButton {
                                text: root.player.playing ? qsTr("Mettre en pause") : qsTr("Lire")
                                iconName: root.player.playing ? "media-playback-pause-symbolic"
                                                              : "media-playback-start-symbolic"
                                enabled: !!root.player.canPlayPause
                                onClicked: MediaControl.playPause()
                            }
                            MediaButton {
                                text: qsTr("Piste suivante")
                                iconName: "media-skip-forward-symbolic"
                                enabled: !!root.player.canNext
                                onClicked: MediaControl.next()
                            }
                        }
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    visible: ReminderList.upcoming.length > 0
                    spacing: 12

                    Label {
                        visible: ReminderList.upcoming.length > 0
                        text: qsTr("RAPPELS")
                    }
                    Repeater {
                        model: ReminderList.upcoming.slice(0, 3)

                        delegate: RowLayout {
                            id: reminderRow

                            required property var modelData

                            Layout.fillWidth: true
                            spacing: 10

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                Text {
                                    Layout.fillWidth: true
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    text: reminderRow.modelData.text
                                    color: Theme.textColor
                                    font { family: "Ubuntu"; pixelSize: 16 }
                                }
                                Text {
                                    text: reminderRow.modelData.time
                                    color: Theme.mutedTextColor
                                    font { family: "Ubuntu"; pixelSize: 13 }
                                }
                            }
                            PanelButton {
                                text: "✕"
                                Accessible.name: qsTr("Annuler le rappel")
                                onClicked: ReminderList.cancel(reminderRow.modelData.text, reminderRow.modelData.stamp)
                            }
                        }
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Label {
                        text: qsTr("RÉSUMÉ")
                    }
                    Text {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: {
                            const parts = []
                            parts.push(root.unread > 0 ? qsTr("%n notification(s) à lire.", "", root.unread)
                                                       : qsTr("Aucune notification à lire."))
                            if (root.updates > 0)
                                parts.push(qsTr("%n mise(s) à jour attend(ent) ton accord.", "", root.updates))
                            return parts.join(" ")
                        }
                        color: Theme.textColor
                        font { family: "Ubuntu"; pixelSize: 17 }
                    }
                    Flow {
                        Layout.fillWidth: true
                        spacing: 10

                        PanelButton {
                            visible: NotificationManager.count > 0
                            text: qsTr("Voir")
                            active: root.unread > 0
                            onClicked: root.notificationsRequested()
                        }
                        PanelButton {
                            visible: root.unread > 0
                            text: qsTr("Marquer comme lues")
                            onClicked: NotificationManager.markAllAsRead()
                        }
                        PanelButton {
                            visible: root.updates > 0
                            text: qsTr("Mettre à jour")
                            active: true
                            onClicked: {
                                root.closeRequested()
                                AppLauncher.updateSystem()
                            }
                        }
                        PanelButton {
                            visible: root.updates > 0
                            text: qsTr("Voir les mises à jour")
                            onClicked: {
                                root.closeRequested()
                                AppLauncher.openSettings("updates")
                            }
                        }
                    }
                }

                Text {
                    text: qsTr("Échap pour revenir")
                    color: Theme.subtleTextColor
                    font { family: "Ubuntu"; pixelSize: 12 }
                }
            }
        }
    }

    // Session : de grands boutons ronds, comme le reste de Pulse. Les
    // actions qui coupent la session demandent un second clic.
    Rectangle {
        id: sessionSheet

        readonly property var actions: [
            { id: "lock", text: qsTr("Verrouiller"), icon: "system-lock-screen-symbolic", enabled: PowerControl.canLock },
            { id: "sleep", text: qsTr("Veille"), icon: "system-suspend-symbolic", enabled: PowerControl.canSuspend },
            { id: "logout", text: qsTr("Quitter"), icon: "system-log-out-symbolic", enabled: true, confirm: true },
            { id: "reboot", text: qsTr("Redémarrer"), icon: "system-reboot-symbolic", enabled: PowerControl.canReboot, confirm: true },
            { id: "off", text: qsTr("Éteindre"), icon: "system-shutdown-symbolic", enabled: PowerControl.canPowerOff, confirm: true }
        ]

        function run(action) {
            if (action.confirm && root.pendingSession !== action.id) {
                root.pendingSession = action.id
                return
            }
            root.closeRequested()
            if (action.id === "lock")
                PowerControl.lock()
            else if (action.id === "sleep")
                PowerControl.suspend()
            else if (action.id === "logout")
                PowerControl.logout()
            else if (action.id === "reboot")
                PowerControl.reboot()
            else
                PowerControl.powerOff()
        }

        anchors.fill: parent
        visible: root.sessionOpen
        // Opaque : Pulse lui-même est translucide
        color: Qt.color(Theme.darkMode ? "#0a0911" : "#f8f7ff")

        MouseArea {
            anchors.fill: parent
        }

        Column {
            anchors.centerIn: parent
            width: Math.min(parent.width - 2 * root.margin, 760)
            spacing: 28

            Label {
                text: qsTr("SESSION")
            }
            Text {
                width: parent.width
                wrapMode: Text.WordWrap
                text: PowerControl.sessionEnding ? qsTr("Fermeture des applications…")
                    : root.pendingSession !== "" ? qsTr("Valide de nouveau pour confirmer.")
                    : qsTr("Que veux-tu faire ?")
                color: Theme.textColor
                font { family: "Ubuntu"; weight: Font.Light; pixelSize: root.height < 720 ? 44 : 64 }
            }
            Flow {
                width: parent.width
                spacing: 16

                Repeater {
                    model: sessionSheet.actions

                    delegate: RoundToggle {
                        required property var modelData

                        text: root.pendingSession === modelData.id ? qsTr("Confirmer") : modelData.text
                        iconName: modelData.icon
                        enabled: modelData.enabled && !PowerControl.sessionEnding
                        active: root.pendingSession === modelData.id
                        onClicked: sessionSheet.run(modelData)
                    }
                }
            }
            PanelButton {
                text: qsTr("Retour")
                onClicked: {
                    root.pendingSession = ""
                    root.sessionOpen = false
                }
            }
        }
    }

    Row {
        anchors { top: parent.top; right: parent.right; margins: 24 }
        spacing: 8

        // Le panneau Vision n'a pas de bouton de session : il est ici
        PanelButton {
            visible: ThemeManager.topStyle === "vision"
            width: 48
            height: 48
            iconName: "system-shutdown-symbolic"
            Accessible.name: qsTr("Session")
            onClicked: {
                root.pendingSession = ""
                root.sessionOpen = true
            }
        }
        PanelButton {
            width: 48
            height: 48
            iconName: "preferences-system-symbolic"
            Accessible.name: qsTr("Réglages")
            onClicked: {
                root.closeRequested()
                AppLauncher.openSettings("")
            }
        }
        PanelButton {
            width: 72
            height: 48
            text: "Airi"
            onClicked: {
                root.closeRequested()
                AppLauncher.launch("org.nashi.Airi")
            }
        }
        PanelButton {
            width: 48
            height: 48
            text: "✕"
            Accessible.name: qsTr("Fermer Pulse")
            onClicked: root.closeRequested()
        }
    }

    // Titre de section en lettres espacées
    component Label: Text {
        color: Theme.subtleTextColor
        font { family: "Ubuntu"; pixelSize: 12; letterSpacing: 2.4 }
    }

    component RoundToggle: Rectangle {
        id: toggle

        property string text: ""
        property string iconName: ""
        property bool active: false

        signal clicked()

        width: root.height < 720 ? 100 : 124
        height: width
        radius: width / 2
        opacity: enabled ? 1 : Theme.disabledOpacity
        color: active ? Theme.accentColor : mouse.containsMouse ? Theme.surfaceHoverColor : Theme.surfaceColor
        border.width: activeFocus ? 2 : 1
        border.color: activeFocus ? Theme.textColor : active ? Theme.accentColor : Theme.borderColor

        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: text
        Accessible.checked: active
        Accessible.onPressAction: toggle.clicked()
        Keys.onSpacePressed: clicked()
        Keys.onReturnPressed: clicked()

        Column {
            anchors.centerIn: parent
            spacing: 8

            NIcon {
                anchors.horizontalCenter: parent.horizontalCenter
                name: toggle.iconName
                size: 26
                tint: toggle.active ? Theme.inkColor : Theme.mutedTextColor
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(implicitWidth, toggle.width - 20)
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: toggle.text
                color: toggle.active ? Theme.inkColor : Theme.mutedTextColor
                font { family: "Ubuntu"; pixelSize: 14; weight: toggle.active ? Font.Medium : Font.Normal }
            }
        }

        MouseArea {
            id: mouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: toggle.clicked()
        }
    }

    // Curseur en pilule : le remplissage est la valeur
    component PillSlider: Slider {
        id: slider

        property string label: ""

        signal chosen(int level)

        Layout.fillWidth: true
        implicitHeight: 60
        from: 0
        to: 100
        stepSize: 1
        padding: 0
        Accessible.name: label
        onMoved: chosen(Math.round(value))

        handle: Item {}
        background: Rectangle {
            radius: height / 2
            color: Theme.surfaceColor
            border.width: slider.visualFocus ? 2 : 0
            border.color: Theme.accentTextColor

            Rectangle {
                visible: slider.visualPosition > 0
                width: Math.max(height, parent.width * slider.visualPosition)
                height: parent.height
                radius: height / 2
                color: Theme.accentSoftColor
            }
            Text {
                anchors { left: parent.left; leftMargin: 26; verticalCenter: parent.verticalCenter }
                text: slider.label
                color: Theme.textColor
                font { family: "Ubuntu"; pixelSize: 17 }
            }
            Text {
                anchors { right: parent.right; rightMargin: 26; verticalCenter: parent.verticalCenter }
                text: qsTr("%1 %").arg(Math.round(slider.value))
                color: Theme.textColor
                font { family: "Ubuntu"; pixelSize: 17 }
            }
        }
    }

    component MediaButton: ShellButton {
        id: button
        required property string iconName
        implicitWidth: 36
        Accessible.name: text
        contentItem: NIcon {
            name: button.iconName
            size: 18
            tint: Theme.textColor
            opacity: button.enabled ? 1 : Theme.disabledOpacity
        }
    }
}
