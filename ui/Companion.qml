import QtQuick
import NashiUI
import NashiKit

// Airi fait attention à la machine, sans avatar : quand quelque chose change,
// la ligne l'écrit un instant au-dessus d'elle, puis l'efface. Un appareil
// Bluetooth ou une clé USB qu'on branche ou qu'on retire, le chargeur, une
// batterie qui baisse, le réseau perdu ou retrouvé, un téléchargement fini.
// Jamais insistante : rien en mode silencieuse (Réglages › Airi) ni en mode
// calme, et deux mots ne se suivent pas à moins de six secondes. Bavarde, elle
// salue aussi, remarque qu'il se fait tard et propose une pause.
Item {
    id: companion

    // Où la ligne écrit (AskWindow.say)
    required property var line

    readonly property bool chatty: ThemeManager.airiPresence === "chatty"
    readonly property bool allowed: ThemeManager.airiPresence !== "silent" && !ThemeManager.doNotDisturb
    // Ce que la machine dit à l'ouverture de la session n'est pas une nouvelle
    property bool settled: false
    property double lastSpoke: 0

    function speak(text) {
        const now = Date.now()
        if (!settled || !allowed || now - lastSpoke < 6000)
            return false
        companion.line.say(text, true)
        lastSpoke = now
        return true
    }

    function greeting() {
        const hour = new Date().getHours()
        const hello = hour < 5 ? qsTr("Encore debout, %1 ?") : hour < 12 ? qsTr("Bonjour, %1 !")
            : hour < 18 ? qsTr("Coucou, %1 !") : qsTr("Bonsoir, %1.")
        return hello.arg(HomeInfo.firstName)
    }

    Timer {
        interval: 6000
        running: true
        onTriggered: {
            companion.settled = true
            if (companion.chatty)
                companion.speak(companion.greeting())
        }
    }

    // ── Le temps qui passe (bavarde seulement) ───────────
    property double startedAt: Date.now()
    property string lateNight: ""

    Timer {
        interval: 60000
        running: companion.chatty
        repeat: true
        onTriggered: {
            const now = new Date()
            // Une fois par nuit
            if (now.getHours() < 4 && companion.lateNight !== now.toDateString()
                    && companion.speak(qsTr("Il se fait tard. Pense à dormir un peu.")))
                companion.lateNight = now.toDateString()
            // Une pause proposée toutes les deux heures
            if (now.getTime() - companion.startedAt > 2 * 3600 * 1000
                    && companion.speak(qsTr("Et si on soufflait deux minutes ?")))
                companion.startedAt = now.getTime()
        }
    }

    // ── Bluetooth ────────────────────────────────────────
    // Adresse → nom des appareils connectés
    property var connected: ({})

    function readDevices() {
        const now = {}
        for (const device of BluetoothControl.bluetoothDevices) {
            if (device.connected)
                now[device.address] = device.name
        }
        for (const address in now) {
            if (connected[address] === undefined)
                speak(qsTr("%1 est connecté.").arg(now[address]))
        }
        for (const address in connected) {
            if (now[address] === undefined)
                speak(qsTr("%1 s’est déconnecté.").arg(connected[address]))
        }
        connected = now
    }

    Component.onCompleted: readDevices()

    Connections {
        target: BluetoothControl

        function onBluetoothDevicesChanged() {
            companion.readDevices()
        }
    }

    // ── Clés et disques USB ──────────────────────────────
    Connections {
        target: PlugWatch

        function onPlugged(name) {
            companion.speak(qsTr("%1 est branché.").arg(name))
        }

        function onUnplugged(name) {
            companion.speak(qsTr("%1 a été retiré.").arg(name))
        }
    }

    // ── Batterie et chargeur ─────────────────────────────
    property bool charging: PowerControl.batteryCharging
    readonly property int percent: PowerControl.batteryPercent
    property bool warnedLow: false

    onChargingChanged: {
        if (!PowerControl.batteryAvailable)
            return
        if (charging) {
            warnedLow = false
            speak(qsTr("Branché. Batterie à %1 %.").arg(percent))
        } else {
            speak(qsTr("Sur batterie. Il reste %1 %.").arg(percent))
        }
    }

    onPercentChanged: {
        if (PowerControl.batteryAvailable && !charging && percent > 0 && percent <= 15 && !warnedLow)
            warnedLow = speak(qsTr("Il ne reste que %1 % de batterie. Tu me branches ?").arg(percent))
    }

    // ── Réseau ───────────────────────────────────────────
    property bool online: NetworkControl ? NetworkControl.networkConnected : true
    property bool toldOffline: false

    onOnlineChanged: {
        if (!online) {
            offlineTimer.restart()
        } else {
            offlineTimer.stop()
            if (toldOffline)
                speak(qsTr("Le réseau est revenu."))
            toldOffline = false
        }
    }

    // Une coupure d'une seconde ne mérite pas un mot
    Timer {
        id: offlineTimer

        interval: 5000
        onTriggered: companion.toldOffline = companion.speak(qsTr("Je ne vois plus le réseau."))
    }

    // ── Téléchargements ──────────────────────────────────
    Connections {
        target: HomeInfo

        function onDownloadFinished(name) {
            companion.speak(qsTr("« %1 » est téléchargé.").arg(name))
        }
    }
}
