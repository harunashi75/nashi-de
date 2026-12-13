pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Shapes
import NashiUI
import NashiKit

// Pulse (maquette Orbite) : les réglages rapides comme un petit univers. Au
// centre Airi et la batterie ; les réglages sont des planètes qui se
// rapprochent quand on les allume ; le volume et la luminosité, des arcs qu'on
// tire ; autour, ce qui attend et ce qui tourne ; la session est un trou noir.
Item {
    id: root

    signal closeRequested()
    signal notificationsRequested()
    // L'application en fond dont le menu est déplié
    property string menuFor: ""

    // Les actions de session, ouvertes sur le trou noir
    property alias sessionOpen: session.open

    // Ce qui tourne autour d'une planète : « wifi », « outputs » ou rien
    property string moons: ""
    property bool wifiListOpen: false

    property date now: new Date()

    readonly property real k: Math.max(0.7, Math.min(1, height / 800, width / 1280))
    readonly property real cx: width / 2
    readonly property real cy: height * 0.45
    readonly property real core: 100 * k
    readonly property color ink: Theme.textColor
    readonly property color soft: Theme.mutedTextColor
    readonly property color dim: Theme.subtleTextColor

    readonly property bool wifi: NetworkControl && NetworkControl.wifiAvailable
    readonly property bool calm: ThemeManager.doNotDisturb
    readonly property int unread: NotificationManager.unreadCount
    readonly property var player: MediaControl.player
    readonly property bool lowBattery: PowerControl.batteryAvailable
        && !PowerControl.batteryCharging && PowerControl.batteryPercent <= 20
    readonly property bool online: NetworkControl && NetworkControl.networkConnected
    // Mises à jour en attente (checkupdates), 0 si inconnu
    readonly property int updates: Math.max(0, UpdateWatcher.count)
    readonly property int downloads: HomeInfo.downloads.length
    readonly property var waiting: NotificationManager.notifications
        .filter(notification => !notification.read).slice(-3).reverse()

    // Réponse à la dernière phrase, et l'action qui attend un oui
    property string reply: ""
    property var pending: null

    // « 6 h 40 », « 45 min »
    function duration(minutes) {
        const hours = Math.floor(minutes / 60)
        return hours > 0 ? qsTr("%1 h %2").arg(hours).arg(String(minutes % 60).padStart(2, "0"))
                         : qsTr("%1 min").arg(minutes)
    }

    function say(message) {
        reply = message
        forget.restart()
    }

    // La ligne « dis-le » : le même moteur que la barre « Demande »
    function understand(text) {
        if (text.trim() === "") {
            if (pending)
                answer(NashiCore.request(pending.kind, pending.value, true))
            pending = null
            return
        }
        pending = null
        const requests = IntentEngine.requests(text)
        if (requests.length === 0) {
            say(qsTr("Je n’ai pas compris, essaie autrement."))
            return
        }
        for (const request of requests) {
            const value = String(request.value ?? "")
            const result = NashiCore.request(request.kind, value, false)
            if (result.confirm) {
                pending = { kind: request.kind, value: value }
                say(qsTr("%1 Entrée pour confirmer.").arg(result.confirm))
                return
            }
            answer(result)
        }
    }

    function answer(result) {
        say(result.message)
        if (result.opened)
            closeRequested()
    }

    function runSession(id) {
        closeRequested()
        if (id === "lock")
            PowerControl.lock()
        else if (id === "sleep")
            PowerControl.suspend()
        else if (id === "logout")
            PowerControl.logout()
        else if (id === "reboot")
            PowerControl.reboot()
        else if (id === "off")
            PowerControl.powerOff()
    }

    function openWifiList() {
        moons = ""
        wifiListOpen = true
    }

    readonly property string headline: lowBattery ? qsTr("Pense à brancher.")
        : calm ? qsTr("Mode calme.")
        : !online ? qsTr("Hors ligne.")
        : unread > 0 || updates > 0 ? qsTr("Tout va bien.") : qsTr("Rien ne t’attend.")

    readonly property string status: {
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
        if (calm)
            lines.push(qsTr("Les notifications attendent ton retour."))
        else if (unread === 0)
            lines.push(qsTr("Aucune alerte."))
        return lines.join(" ")
    }

    Component.onCompleted: {
        ReminderList.refresh()
        NightLightSettings.refresh()
    }
    onVisibleChanged: {
        if (visible)
            ReminderList.refresh()
    }

    Timer {
        interval: 1000
        running: true
        repeat: true
        onTriggered: root.now = new Date()
    }
    Timer {
        id: forget
        interval: 6000
        onTriggered: {
            root.reply = ""
            root.pending = null
        }
    }

    NNight {
        anchors.fill: parent
        animated: !Theme.reduceMotion
        light: !Theme.darkMode
        warm: NightLightSettings.running
        starLight: root.calm ? 0.45 : 1
    }

    // Les clics dans Pulse ne le ferment pas
    MouseArea {
        anchors.fill: parent
        onClicked: {
            root.moons = ""
            root.wifiListOpen = false
            session.open = false
        }
    }

    // ========================================================
    // L'heure, et de quoi sortir de là
    // ========================================================

    Column {
        x: 40
        y: 24

        Text {
            text: Qt.formatTime(root.now, "HH:mm")
            color: root.ink
            font { family: "Ubuntu"; weight: Font.Light; pixelSize: 54 }
        }
        Text {
            text: root.now.toLocaleDateString(Qt.locale(), qsTr("dddd d MMMM"))
            color: root.soft
            font { family: "Ubuntu"; pixelSize: 14 }
        }
    }

    Row {
        anchors { top: parent.top; right: parent.right; topMargin: 32; rightMargin: 28 }
        spacing: 14

        Astre {
            radius: 12
            tone: "#b7a8ff"
            label: qsTr("Réglages")
            onClicked: {
                root.closeRequested()
                AppLauncher.openSettings("")
            }
        }
        Astre {
            radius: 12
            tone: "#ff9fd0"
            label: "Airi"
            onClicked: {
                root.closeRequested()
                AppLauncher.launch("org.nashi.Airi")
            }
        }
        Astre {
            radius: 12
            tone: "#ff9fb2"
            label: qsTr("Fermer")
            Accessible.name: qsTr("Fermer Pulse")
            onClicked: root.closeRequested()
        }
    }

    // ========================================================
    // Le pouls
    // ========================================================

    Item {
        id: heart

        x: root.cx
        y: root.cy

        property real beat: 0
        NumberAnimation on beat {
            running: !Theme.reduceMotion && root.visible
            from: 0
            to: 1
            duration: root.calm ? 5600 : 2800
            loops: Animation.Infinite
        }
        readonly property color tone: root.lowBattery ? "#ff7a9c" : Theme.accentColor

        // Deux ondes qui s'éloignent
        Repeater {
            model: 2

            delegate: Rectangle {
                required property int index
                readonly property real phase: (heart.beat + index / 2) % 1

                anchors.centerIn: parent
                width: root.core * (1.6 + phase * 1.8)
                height: width
                radius: width / 2
                color: "transparent"
                border.color: heart.tone
                opacity: (1 - phase) * 0.28
            }
        }

        // La batterie : l'anneau autour d'elle
        Shape {
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeWidth: 4
                strokeColor: Theme.withAlpha(heart.tone, 0.18)
                fillColor: "transparent"
                PathAngleArc { radiusX: root.core * 0.86; radiusY: radiusX; sweepAngle: 360 }
            }
            ShapePath {
                strokeWidth: 4
                strokeColor: heart.tone
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                PathAngleArc {
                    radiusX: root.core * 0.86
                    radiusY: radiusX
                    startAngle: -90
                    sweepAngle: PowerControl.batteryAvailable ? PowerControl.batteryPercent * 3.6 : 360
                }
            }
        }

        NAiri {
            anchors.centerIn: parent
            width: root.core * 1.1
            animated: !Theme.reduceMotion
            mood: root.calm ? "sleep" : root.player.playing ? "listening" : "idle"
        }
    }

    Column {
        x: root.cx - width / 2
        y: root.cy + root.core + 14
        width: Math.min(520, root.width - 80)
        spacing: 6

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: root.headline
            color: root.ink
            font { family: "Ubuntu"; weight: Font.Light; pixelSize: 38 * root.k }
        }
        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            textFormat: Text.PlainText
            text: PowerControl.sessionEnding ? qsTr("Fermeture des applications…")
                : root.reply !== "" ? root.reply : root.status
            color: root.reply !== "" ? Theme.accentTextColor : root.soft
            font { family: "Ubuntu"; pixelSize: 14 }
            Accessible.role: Accessible.StaticText
            Accessible.name: text
        }
    }

    // ========================================================
    // Les réglages : des planètes, qui se rapprochent allumées
    // ========================================================

    component Planet: NAstre {
        id: planet

        property real centreX
        property real centreY
        property real degrees
        property real scaling: 1
        property bool on: false
        property color tint
        property real pull: on ? 1 : 0
        Behavior on pull { NumberAnimation { duration: Theme.reduceMotion ? 0 : 450; easing.type: Easing.OutCubic } }

        readonly property real angle: degrees * Math.PI / 180
        readonly property real away: (226 - pull * 38) * scaling

        x: centreX + Math.cos(angle) * away - width / 2
        y: centreY + Math.sin(angle) * away - radius
        radius: 22 * scaling
        tone: tint
        selected: on
        ink: Theme.textColor
        soft: Theme.mutedTextColor
        Accessible.checkable: true
        Accessible.checked: on

        // Le fil qui la relie au centre
        Rectangle {
            readonly property real length: Math.max(0, planet.away - 140 * planet.scaling)

            z: -1
            visible: planet.on
            x: planet.width / 2 - Math.cos(planet.angle) * 28 * planet.scaling
            y: planet.radius - Math.sin(planet.angle) * 28 * planet.scaling
            width: length
            height: 1
            transformOrigin: Item.Left
            rotation: planet.degrees + 180
            color: Theme.withAlpha(planet.tint, 0.35)
        }
    }

    Planet {
        id: wifiPlanet

        centreX: root.cx
        centreY: root.cy
        scaling: root.k
        degrees: -142
        tint: "#72bfe8"
        on: root.wifi ? NetworkControl.wifiEnabled : root.online
        label: root.wifi ? (root.online && NetworkControl.ssid !== "" ? NetworkControl.ssid : "Wi-Fi")
                         : qsTr("Réseau")
        onClicked: {
            root.moons = ""
            if (root.wifi) {
                NetworkControl.toggleWifi()
            } else {
                root.closeRequested()
                AppLauncher.openSettings("network")
            }
        }
    }
    Planet {
        readonly property bool available: BluetoothControl && BluetoothControl.bluetoothAvailable
        readonly property var connected: available
            ? BluetoothControl.bluetoothDevices.filter(device => device.connected) : []

        centreX: root.cx
        centreY: root.cy
        scaling: root.k
        degrees: -116
        tint: "#7f9bff"
        label: connected.length > 0 ? connected[0].name : "Bluetooth"
        enabled: available
        on: available && BluetoothControl.bluetoothEnabled
        onClicked: BluetoothControl.toggleBluetooth()
    }
    Planet {
        centreX: root.cx
        centreY: root.cy
        scaling: root.k
        degrees: -90
        tint: "#e878c8"
        label: qsTr("Calme")
        Accessible.description: qsTr("Notifications silencieuses")
        on: root.calm
        onClicked: ThemeManager.doNotDisturb = !ThemeManager.doNotDisturb
    }
    Planet {
        centreX: root.cx
        centreY: root.cy
        scaling: root.k
        degrees: -64
        tint: "#a178f0"
        label: qsTr("Sombre")
        Accessible.description: qsTr("Mode sombre")
        on: Theme.darkMode
        onClicked: {
            if (Theme.darkMode)
                ThemeManager.setLightMode()
            else
                ThemeManager.setDarkMode()
        }
    }
    Planet {
        centreX: root.cx
        centreY: root.cy
        scaling: root.k
        degrees: -38
        tint: "#f0bd68"
        label: qsTr("Lumière nuit")
        enabled: NightLightSettings.available
        on: NightLightSettings.running
            || (NightLightSettings.active && NightLightSettings.mode === "Constant")
        onClicked: NightLightSettings.setNow(!on)
    }

    // La petite lune du Wi-Fi fait tourner les réseaux autour
    Astre {
        visible: root.wifi && NetworkControl.wifiEnabled
        x: wifiPlanet.x + wifiPlanet.width / 2 - 34 * root.k - width / 2
        y: wifiPlanet.y + wifiPlanet.radius - 18 * root.k - radius
        radius: 6
        tone: "#72bfe8"
        selected: root.moons === "wifi"
        Accessible.name: qsTr("Choisir un réseau")
        onClicked: {
            root.wifiListOpen = false
            root.moons = root.moons === "wifi" ? "" : "wifi"
            if (root.moons === "wifi")
                WifiNetworks.scan()
        }
    }

    Repeater {
        model: root.moons !== "wifi" ? []
            : WifiNetworks.networks.slice(0, 3).concat([{ ssid: qsTr("tous…"), all: true }])

        delegate: Moon {
            required property var modelData
            required property int index

            centreX: wifiPlanet.x + wifiPlanet.width / 2
            centreY: wifiPlanet.y + wifiPlanet.radius
            turn: modelData.all ? 0.69 : 0.95 + index * 0.26
            label: modelData.ssid
            selected: modelData.active === true
            onClicked: {
                // Un nouveau réseau protégé demande son mot de passe
                if (modelData.all || (modelData.secured && !modelData.known)) {
                    root.openWifiList()
                } else {
                    if (!modelData.active)
                        WifiNetworks.connectTo(modelData.ssid)
                    root.moons = ""
                }
            }
        }
    }

    Rectangle {
        x: Math.max(20, wifiPlanet.x - width + 60)
        y: wifiPlanet.y + wifiPlanet.height + 12
        z: 10
        width: 340
        height: wifiList.implicitHeight
        visible: root.wifiListOpen && NetworkControl.wifiEnabled
        radius: Theme.radiusMedium
        color: Theme.panelColor

        MouseArea { anchors.fill: parent }
        Loader {
            id: wifiList
            width: parent.width
            active: parent.visible
            sourceComponent: WifiList {}
        }
    }

    // ========================================================
    // Volume à gauche, luminosité à droite
    // ========================================================

    ArcSlider {
        id: volume

        centreX: root.cx
        centreY: root.cy
        reach: 290 * root.k
        from: 155
        to: 205
        tone: "#72d5ea"
        label: AudioControl && AudioControl.muted ? qsTr("Son coupé") : qsTr("Volume")
        value: AudioControl && !AudioControl.muted ? AudioControl.volume : 0
        onChosen: level => {
            if (AudioControl.muted && level > 0)
                AudioControl.setMuted(false)
            AudioControl.setVolume(level)
        }
    }
    ArcSlider {
        visible: DisplayControl && DisplayControl.brightnessAvailable
        centreX: root.cx
        centreY: root.cy
        reach: 290 * root.k
        from: 25
        to: -25
        minimum: 5
        tone: "#f0c96f"
        label: qsTr("Luminosité")
        value: DisplayControl ? DisplayControl.brightness : 100
        onChosen: level => DisplayControl.setBrightness(level)
    }

    Astre {
        id: outputMoon

        visible: AudioControl && AudioControl.outputs.length > 1
        x: root.cx - 290 * root.k * 0.906 - 8 - width / 2
        y: root.cy + 290 * root.k * 0.423 + 34 - radius
        radius: 8
        tone: "#72d5ea"
        label: qsTr("sortie")
        selected: root.moons === "outputs"
        Accessible.name: qsTr("Sortie audio")
        onClicked: root.moons = root.moons === "outputs" ? "" : "outputs"
    }
    Repeater {
        model: root.moons === "outputs" ? AudioControl.outputs.slice(0, 4) : []

        delegate: Moon {
            required property var modelData
            required property int index

            centreX: outputMoon.x + outputMoon.width / 2
            centreY: outputMoon.y + outputMoon.radius
            turn: 0.2 + index * 0.3
            label: modelData.description.length > 16
                ? modelData.description.slice(0, 15) + "…" : modelData.description
            Accessible.name: modelData.description
            selected: modelData.active
            onClicked: {
                AudioControl.setOutput(modelData.name)
                root.moons = ""
            }
        }
    }

    // ========================================================
    // La musique
    // ========================================================

    Row {
        x: root.cx - width / 2
        anchors.bottom: ask.top
        anchors.bottomMargin: 24
        visible: !!root.player.name
        spacing: 14

        Row {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2

            id: wave

            property real time: 0

            Timer {
                interval: 60
                repeat: true
                running: !!root.player.playing && !Theme.reduceMotion && root.visible
                onTriggered: wave.time += 0.3
            }
            Repeater {
                model: 24

                delegate: Rectangle {
                    required property int index

                    anchors.verticalCenter: parent.verticalCenter
                    width: 2
                    height: root.player.playing ? 3 + Math.abs(Math.sin(wave.time + index * 0.7)) * 16 * (index / 24) : 2
                    radius: 1
                    color: "#e878c8"
                    opacity: 0.25 + index / 34
                }
            }
        }
        Column {
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(220, root.width * 0.2)

            Text {
                width: parent.width
                textFormat: Text.PlainText
                elide: Text.ElideRight
                text: root.player.title || root.player.name || ""
                color: root.ink
                font { family: "Ubuntu"; pixelSize: 15 }
            }
            Text {
                width: parent.width
                textFormat: Text.PlainText
                elide: Text.ElideRight
                text: root.player.artist || (root.player.title ? root.player.name : "") || ""
                color: root.dim
                font { family: "Ubuntu"; pixelSize: 12 }
            }
        }
        MediaAstre {
            anchors.verticalCenter: parent.verticalCenter
            glyph: "«"
            Accessible.name: qsTr("Piste précédente")
            enabled: !!root.player.canPrevious
            onClicked: MediaControl.previous()
        }
        MediaAstre {
            anchors.verticalCenter: parent.verticalCenter
            radius: 17
            selected: true
            glyph: root.player.playing ? "❚❚" : "▶"
            Accessible.name: root.player.playing ? qsTr("Mettre en pause") : qsTr("Lire")
            enabled: !!root.player.canPlayPause
            onClicked: MediaControl.playPause()
        }
        MediaAstre {
            anchors.verticalCenter: parent.verticalCenter
            glyph: "»"
            Accessible.name: qsTr("Piste suivante")
            enabled: !!root.player.canNext
            onClicked: MediaControl.next()
        }
    }

    // ========================================================
    // En fond : applications actives et téléchargements
    // ========================================================

    Column {
        x: 40
        y: root.height * 0.2
        width: Math.max(160, Math.min(240, root.cx - 310 * root.k - 60))
        spacing: 14

        Heading {
            visible: TrayService.items.length > 0 || root.downloads > 0
            text: qsTr("EN FOND")
        }
        Flow {
            width: parent.width
            spacing: 14

            Repeater {
                model: TrayService.items

                delegate: Rectangle {
                    required property var modelData

                    width: 40
                    height: 40
                    radius: 20
                    color: Theme.withAlpha(Theme.accentColor, 0.2)
                    border.color: Theme.withAlpha(Theme.accentColor, 0.5)
                    opacity: modelData.passive ? 0.6 : 1

                    id: app

                    // Cerclée quand son menu est ouvert
                    Rectangle {
                        anchors.centerIn: parent
                        visible: trayMenu.open && root.menuFor === app.modelData.id
                        width: 52
                        height: 52
                        radius: 26
                        color: "transparent"
                        border.color: Theme.textColor
                        border.width: 1.5
                    }
                    TrayButton {
                        anchors.centerIn: parent
                        width: 34
                        height: 34
                        activeFocusOnTab: true
                        trayItem: app.modelData
                        onSelected: root.closeRequested()
                        onMenuRequested: {
                            root.menuFor = app.modelData.id
                            trayMenu.star = app.mapToItem(root, app.width / 2, app.height / 2)
                        }
                    }
                }
            }
        }
        // Un téléchargement est une comète
        Repeater {
            model: HomeInfo.downloads.slice(0, 3)

            delegate: Column {
                id: download

                required property var modelData

                width: parent.width
                spacing: 4

                Item {
                    width: parent.width
                    height: 12

                    property real along: 0.6
                    NumberAnimation on along {
                        running: !Theme.reduceMotion && root.visible
                        from: 0
                        to: 1
                        duration: 2600
                        loops: Animation.Infinite
                    }

                    Rectangle {
                        y: 5
                        width: parent.width
                        height: 2
                        color: Theme.withAlpha("#6fd9c0", 0.2)
                    }
                    Rectangle {
                        x: parent.along * (parent.width - 8) - width + 4
                        y: 4
                        width: 46
                        height: 4
                        radius: 2
                        gradient: Gradient {
                            orientation: Gradient.Horizontal
                            GradientStop { position: 0; color: "#006fd9c0" }
                            GradientStop { position: 1; color: "#6fd9c0" }
                        }
                    }
                    Rectangle {
                        x: parent.along * (parent.width - 8)
                        y: 2
                        width: 8
                        height: 8
                        radius: 4
                        color: root.ink
                    }
                }
                Text {
                    width: parent.width
                    textFormat: Text.PlainText
                    elide: Text.ElideMiddle
                    text: qsTr("%1 · %2 reçus").arg(download.modelData.name)
                        .arg(Qt.locale().formattedDataSize(download.modelData.bytes))
                    color: root.soft
                    font { family: "Ubuntu"; pixelSize: 12 }
                }
            }
        }
    }

    // ========================================================
    // À venir : des lunes, les plus proches sont les plus grosses
    // ========================================================

    Column {
        x: 40
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 24
        width: Math.max(220, Math.min(330, root.cx - 240 * root.k - 60))
        visible: ReminderList.upcoming.length > 0
        spacing: 8

        Heading { text: qsTr("À VENIR") }
        Repeater {
            model: ReminderList.upcoming.slice(0, 3)

            delegate: Item {
                id: reminder

                required property var modelData
                required property int index

                width: parent.width
                height: 28

                Rectangle {
                    x: reminder.index * 6 + 10 - width / 2
                    anchors.verticalCenter: parent.verticalCenter
                    width: 18 - reminder.index * 4
                    height: width
                    radius: width / 2
                    color: "#f0c96f"
                }
                Text {
                    x: 30 + reminder.index * 6
                    anchors.verticalCenter: parent.verticalCenter
                    width: when.x - x - 8
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    text: reminder.modelData.text
                    color: root.ink
                    font { family: "Ubuntu"; pixelSize: 13 }
                }
                Text {
                    id: when
                    anchors { right: cancel.left; rightMargin: 10; verticalCenter: parent.verticalCenter }
                    text: reminder.modelData.time
                    color: root.dim
                    font { family: "Ubuntu"; pixelSize: 12 }
                }
                TextLink {
                    id: cancel
                    anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                    text: "✕"
                    Accessible.name: qsTr("Annuler le rappel")
                    onClicked: ReminderList.cancel(reminder.modelData.text, reminder.modelData.stamp)
                }
            }
        }
    }

    // ========================================================
    // Pour toi : des satellites
    // ========================================================

    Column {
        anchors { right: parent.right; rightMargin: 40 }
        y: root.height * 0.2
        width: Math.max(170, Math.min(250, root.width - root.cx - 320 * root.k - 60))
        spacing: 14

        Heading {
            anchors.right: parent.right
            visible: root.waiting.length > 0 || root.updates > 0
            text: root.calm ? qsTr("EN ATTENTE") : qsTr("POUR TOI")
        }
        Repeater {
            model: root.waiting

            delegate: Satellite {
                required property var modelData

                opacity: root.calm ? 0.45 : 1
                tone: Theme.accentColor
                title: modelData.appName
                detail: modelData.summary
                onClicked: {
                    if (modelData.actions.includes("default")) {
                        root.closeRequested()
                        NotificationManager.invokeAction(modelData.id, "default")
                    } else {
                        NotificationManager.markAsRead(modelData.id)
                    }
                }
            }
        }
        Satellite {
            visible: root.updates > 0
            tone: "#f0bd68"
            title: qsTr("Mises à jour")
            detail: qsTr("%n attend(ent) ton accord", "", root.updates)
            onClicked: {
                root.closeRequested()
                AppLauncher.updateSystem()
            }
        }
        Column {
            anchors.right: parent.right
            spacing: 6

            TextLink {
                anchors.right: parent.right
                visible: NotificationManager.count > 0
                text: qsTr("Voir les notifications")
                onClicked: root.notificationsRequested()
            }
            TextLink {
                anchors.right: parent.right
                visible: root.unread > 0
                text: qsTr("Marquer comme lues")
                onClicked: NotificationManager.markAllAsRead()
            }
            TextLink {
                anchors.right: parent.right
                visible: root.updates > 0
                text: qsTr("Voir les mises à jour")
                onClicked: {
                    root.closeRequested()
                    AppLauncher.openSettings("updates")
                }
            }
        }
    }

    // ========================================================
    // Dis-le
    // ========================================================

    TextField {
        id: ask

        x: root.cx - width / 2
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 20
        width: Math.min(440, root.width * 0.4)
        height: 44
        horizontalAlignment: TextInput.AlignHCenter
        color: root.ink
        placeholderText: qsTr("Dis-moi : « calme », « volume 30 », « coupe le son »…")
        placeholderTextColor: root.dim
        font { family: "Ubuntu"; pixelSize: 13 }
        Accessible.name: qsTr("Dis ce que tu veux")
        background: Rectangle {
            radius: height / 2
            color: Theme.withAlpha(Theme.accentColor, 0.1)
            border.color: Theme.withAlpha(Theme.accentColor, ask.activeFocus ? 1 : 0.35)
        }
        onAccepted: {
            root.understand(text)
            clear()
        }
    }

    NPowerHole {
        id: session

        anchors { right: parent.right; bottom: parent.bottom; rightMargin: 30; bottomMargin: 30 }
        radial: true
        ink: root.ink
        soft: root.soft
        label: qsTr("Session")
        hint: qsTr("maintiens pour confirmer")
        entries: {
            const list = []
            if (PowerControl.sessionEnding)
                return list
            if (PowerControl.canLock)
                list.push({ id: "lock", text: qsTr("Verrouiller") })
            if (PowerControl.canSuspend)
                list.push({ id: "sleep", text: qsTr("Veille") })
            list.push({ id: "logout", text: qsTr("Quitter") })
            if (PowerControl.canReboot)
                list.push({ id: "reboot", text: qsTr("Redémarrer") })
            if (PowerControl.canPowerOff)
                list.push({ id: "off", text: qsTr("Éteindre") })
            return list
        }
        onChosen: id => root.runSession(id)
    }

    TrayConstellation {
        id: trayMenu
        anchors.fill: parent
    }
    Component.onDestruction: TrayService.closeMenu()

    // ========================================================
    // Les pièces
    // ========================================================

    component Astre: NAstre {
        ink: Theme.textColor
        soft: Theme.mutedTextColor
    }

    component Moon: NAstre {
        property real centreX
        property real centreY
        // Sa place autour, en demi-tours
        property real turn: 0

        z: 5
        x: centreX + Math.cos(Math.PI * turn) * 100 - width / 2
        y: centreY + Math.sin(Math.PI * turn) * 82 + 14 - radius
        radius: 9
        tone: Theme.accentColor
        ink: Theme.textColor
        soft: Theme.mutedTextColor
    }

    component MediaAstre: NAstre {
        id: media

        property string glyph

        radius: 11
        tone: "#e878c8"
        implicitWidth: radius * 2 + 8

        Text {
            x: media.width / 2 - width / 2
            y: media.radius - height / 2
            text: media.glyph
            color: media.selected ? "#1a1530" : Theme.textColor
            font { pixelSize: media.radius > 14 ? 12 : 15; bold: true }
        }
    }

    component Heading: Text {
        color: Theme.subtleTextColor
        font { family: "Ubuntu"; pixelSize: 11; letterSpacing: 2 }
    }

    component TextLink: Text {
        id: link

        signal clicked()

        color: activeFocus || linkMouse.containsMouse ? Theme.textColor : Theme.subtleTextColor
        font { family: "Ubuntu"; pixelSize: 12; underline: activeFocus }
        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: text
        Accessible.onPressAction: link.clicked()
        Keys.onReturnPressed: clicked()
        Keys.onSpacePressed: clicked()

        MouseArea {
            id: linkMouse
            anchors.fill: parent
            anchors.margins: -6
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: link.clicked()
        }
    }

    // Une chose qui attend : on la touche pour la lire
    component Satellite: Item {
        id: satellite

        property string title
        property string detail
        property color tone

        signal clicked()

        anchors.right: parent ? parent.right : undefined
        width: parent ? parent.width : 0
        height: 44

        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: title + " : " + detail
        Accessible.onPressAction: satellite.clicked()
        Keys.onReturnPressed: clicked()
        Keys.onSpacePressed: clicked()

        Rectangle {
            anchors { right: parent.right; rightMargin: -8; verticalCenter: parent.verticalCenter }
            width: 36
            height: 36
            radius: 18
            color: Theme.withAlpha(satellite.tone, 0.2)

            Rectangle {
                anchors.centerIn: parent
                width: 20
                height: 20
                radius: 10
                color: satellite.tone
                border.width: satellite.activeFocus ? 2 : 0
                border.color: Theme.textColor
            }
        }
        Column {
            anchors { right: parent.right; rightMargin: 36; verticalCenter: parent.verticalCenter }
            width: parent.width - 36

            Text {
                width: parent.width
                horizontalAlignment: Text.AlignRight
                textFormat: Text.PlainText
                elide: Text.ElideRight
                text: satellite.title
                color: Theme.textColor
                font { family: "Ubuntu"; pixelSize: 13 }
            }
            Text {
                width: parent.width
                horizontalAlignment: Text.AlignRight
                textFormat: Text.PlainText
                elide: Text.ElideRight
                text: satellite.detail
                color: Theme.subtleTextColor
                font { family: "Ubuntu"; pixelSize: 12 }
            }
        }
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: satellite.clicked()
        }
    }

    component ArcSlider: Item {
        id: slider

        property real centreX
        property real centreY
        property real reach
        // Angles en degrés : de la valeur 0 à la valeur 100
        property real from
        property real to
        property real value
        property real minimum: 0
        property color tone
        property string label

        signal chosen(int level)

        readonly property real toRadians: Math.PI / 180
        readonly property real middle: (from + to) / 2
        readonly property bool leftSide: Math.cos(middle * toRadians) < 0
        readonly property real halfHeight: reach * Math.abs(Math.sin((to - from) / 2 * toRadians))
        readonly property real nearest: reach * Math.cos((to - from) / 2 * toRadians)
        readonly property real angle: (from + (to - from) * value / 100) * toRadians

        function set(level) {
            chosen(Math.round(Math.max(minimum, Math.min(100, level))))
        }
        function pick(px, py) {
            let degrees = Math.atan2(py + y - centreY, px + x - centreX) / toRadians
            while (degrees < middle - 180)
                degrees += 360
            while (degrees > middle + 180)
                degrees -= 360
            set((degrees - from) / (to - from) * 100)
        }

        x: (leftSide ? centreX - reach : centreX + nearest) - 18
        y: centreY - halfHeight - 18
        width: reach - nearest + 36
        height: 2 * halfHeight + 36

        activeFocusOnTab: true
        Accessible.role: Accessible.Slider
        Accessible.name: label
        Accessible.onIncreaseAction: set(value + 5)
        Accessible.onDecreaseAction: set(value - 5)
        Keys.onUpPressed: set(value + 5)
        Keys.onRightPressed: set(value + 5)
        Keys.onDownPressed: set(value - 5)
        Keys.onLeftPressed: set(value - 5)

        Shape {
            x: slider.centreX - slider.x
            y: slider.centreY - slider.y
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeWidth: 8
                strokeColor: Theme.withAlpha(slider.tone, 0.18)
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                PathAngleArc {
                    radiusX: slider.reach
                    radiusY: radiusX
                    startAngle: slider.from
                    sweepAngle: slider.to - slider.from
                }
            }
            ShapePath {
                strokeWidth: 8
                strokeColor: slider.tone
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                PathAngleArc {
                    radiusX: slider.reach
                    radiusY: radiusX
                    startAngle: slider.from
                    sweepAngle: (slider.to - slider.from) * slider.value / 100
                }
            }
        }
        // L'étoile qu'on tire
        Rectangle {
            x: slider.centreX - slider.x + Math.cos(slider.angle) * slider.reach - width / 2
            y: slider.centreY - slider.y + Math.sin(slider.angle) * slider.reach - height / 2
            width: 36
            height: 36
            radius: 18
            color: Theme.withAlpha(slider.tone, 0.3)

            Rectangle {
                anchors.centerIn: parent
                width: 22
                height: 22
                radius: 11
                color: "#ffffff"
                border.width: slider.activeFocus ? 3 : 0
                border.color: Theme.accentColor
            }
        }
        Column {
            x: slider.leftSide ? -width + 4 : slider.width - 4
            y: slider.height / 2 - height / 2

            Text {
                anchors.right: slider.leftSide ? parent.right : undefined
                text: slider.label
                color: Theme.subtleTextColor
                font { family: "Ubuntu"; pixelSize: 12 }
            }
            Text {
                anchors.right: slider.leftSide ? parent.right : undefined
                text: qsTr("%1 %").arg(Math.round(slider.value))
                color: Theme.textColor
                font { family: "Ubuntu"; weight: Font.Light; pixelSize: 20 }
            }
        }
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            preventStealing: true
            onPressed: mouse => slider.pick(mouse.x, mouse.y)
            onPositionChanged: mouse => slider.pick(mouse.x, mouse.y)
            onWheel: wheel => slider.set(slider.value + (wheel.angleDelta.y > 0 ? 5 : -5))
        }
    }
}
