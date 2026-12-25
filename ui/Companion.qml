import QtQuick
import NashiUI
import NashiKit

// Airi fait attention à la machine, sans avatar : quand quelque chose change,
// elle l'écrit un instant, puis l'efface : dans le coin en bas à gauche pendant
// qu'on travaille (CornersWindow), au-dessus de la ligne au repos. Un appareil
// Bluetooth ou une clé USB qu'on branche ou qu'on retire, le chargeur, le
// réseau retrouvé, un téléchargement fini. Un réseau coupé ou une batterie
// faible ne se disent qu'à un endroit, tant que cela dure : le coin au travail,
// sous l'heure au repos.
// Jamais insistante : rien en mode silencieuse (Réglages › Airi) ni en mode
// calme, et deux mots ne se suivent pas à moins de six secondes. Bavarde, elle
// salue aussi, remarque qu'il se fait tard et propose une pause.
Item {
    id: companion

    // Où la ligne écrit (AskWindow.say)
    required property var line
    // Le coin en bas à gauche (CornersWindow.tell)
    required property var corner

    readonly property bool chatty: ThemeManager.airiPresence === "chatty"
    readonly property bool allowed: ThemeManager.airiPresence !== "silent" && !ThemeManager.doNotDisturb
    // Ce que la machine dit à l'ouverture de la session n'est pas une nouvelle
    property bool settled: false
    property double lastSpoke: 0

    function maySpeak() {
        return settled && allowed && Date.now() - lastSpoke >= 6000
    }

    // Ses mots à elle : toujours au-dessus de la ligne
    function speak(text) {
        if (!maySpeak())
            return false
        companion.line.say(text, true)
        lastSpoke = Date.now()
        return true
    }

    // Ce qui arrive à la machine. « brief » : ce qui suffit dans le coin
    function report(text, brief) {
        if (!companion.line.windowed)
            return speak(text)
        if (!maySpeak())
            return false
        companion.corner.tell(brief ?? text)
        lastSpoke = Date.now()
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
                report(qsTr("%1 est connecté.").arg(now[address]))
        }
        for (const address in connected) {
            if (now[address] === undefined)
                report(qsTr("%1 s’est déconnecté.").arg(connected[address]))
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
            companion.report(qsTr("%1 est branché.").arg(name))
        }

        function onUnplugged(name) {
            companion.report(qsTr("%1 a été retiré.").arg(name))
        }
    }

    // ── Chargeur ─────────────────────────────────────────
    property bool charging: PowerControl.batteryCharging

    onChargingChanged: {
        if (!PowerControl.batteryAvailable)
            return
        // Au repos, « en charge » s'écrit déjà sous l'heure
        if (!charging)
            report(qsTr("Sur batterie. Il reste %1 %.").arg(PowerControl.batteryPercent), qsTr("sur batterie"))
        else if (companion.line.windowed)
            report(qsTr("branché"))
    }

    // ── Réseau ───────────────────────────────────────────
    readonly property bool online: !NetworkControl || !NetworkControl.networkAvailable
        || NetworkControl.networkConnected
    // Coupé pour de bon : le coin le dit tant que cela dure
    property bool offline: false

    onOnlineChanged: {
        if (!online || !offline)
            return
        offline = false
        report(qsTr("Le réseau est revenu."), qsTr("de retour en ligne"))
    }

    // Une coupure d'une seconde ne mérite pas un mot
    Timer {
        interval: 5000
        running: !companion.online && !companion.offline
        onTriggered: companion.offline = true
    }

    // ── Téléchargements ──────────────────────────────────
    Connections {
        target: HomeInfo

        function onDownloadFinished(name) {
            companion.report(qsTr("« %1 » est téléchargé.").arg(name))
        }
    }
}
