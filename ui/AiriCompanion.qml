import QtQuick
import NashiUI
import NashiKit

// Airi fait attention à la machine : elle salue, remarque le chargeur, le
// réseau, les appareils Bluetooth et la fin des téléchargements. Jamais
// insistante : une remarque de temps en temps (selon ThemeManager.airiPresence),
// rien en mode calme ni devant une fenêtre en plein écran.
Item {
    id: companion

    // La bulle (AiriBubbleWindow.qml)
    required property var bubble
    // Une fenêtre est en plein écran, ou un panneau est ouvert
    property bool busy: false

    readonly property string presence: ThemeManager.airiPresence
    readonly property bool chatty: presence === "chatty"
    readonly property bool allowed: presence !== "silent" && ThemeManager.airiAvatar
        && !ThemeManager.doNotDisturb && !Theme.calmInterface && !busy

    // Le temps minimal entre deux remarques
    readonly property int quietGap: chatty ? 30000 : 120000
    // Une réaction à un geste (brancher, connecter un casque) attend moins
    readonly property int reactionGap: 6000
    property double lastSpoke: 0
    // Les changements vus au démarrage ne sont pas des nouvelles
    property bool settled: false

    function speak(title, body, reaction, choices) {
        const now = Date.now()
        if (!settled || !allowed || bubble.speaking || now - lastSpoke < (reaction ? reactionGap : quietGap))
            return false
        if (!bubble.say(title, body ?? "", choices))
            return false
        lastSpoke = now
        return true
    }

    function greeting() {
        const hour = new Date().getHours()
        const name = HomeInfo.firstName
        const hello = hour < 5 ? qsTr("Encore debout, %1 ?") : hour < 12 ? qsTr("Bonjour, %1 !")
            : hour < 18 ? qsTr("Coucou, %1 !") : qsTr("Bonsoir, %1.")
        return hello.arg(name)
    }

    Timer {
        interval: 6000
        running: true
        onTriggered: {
            companion.settled = true
            companion.speak(companion.greeting(), qsTr("Clique sur moi si tu as besoin de quelque chose."), true)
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
            speak(qsTr("Miam, du courant."), qsTr("Batterie à %1 %.").arg(percent), true)
        } else {
            speak(qsTr("On passe sur batterie."), qsTr("Il reste %1 %.").arg(percent), true)
        }
    }
    onPercentChanged: {
        if (PowerControl.batteryAvailable && !charging && percent > 0 && percent <= 15 && !warnedLow)
            warnedLow = speak(qsTr("J’ai un petit creux…"),
                              qsTr("Il reste %1 % de batterie. Tu me branches ?").arg(percent), true)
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
                speak(qsTr("On est de retour en ligne."), "", true)
            toldOffline = false
        }
    }
    // Une coupure d'une seconde ne mérite pas un mot
    Timer {
        id: offlineTimer

        interval: 5000
        onTriggered: companion.toldOffline = companion.speak(qsTr("Je ne vois plus le réseau."), "", true,
            [{ label: qsTr("Voir le réseau"), run: () => companion.askRequested("wifi") }])
    }

    signal askRequested(string text)

    // ── Appareils Bluetooth ──────────────────────────────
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
                speak(qsTr("%1 est connecté.").arg(now[address]), "", true)
        }
        for (const address in connected) {
            if (now[address] === undefined)
                speak(qsTr("%1 s’est déconnecté.").arg(connected[address]), "", true)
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

    // ── Téléchargements ──────────────────────────────────
    Connections {
        target: HomeInfo

        function onDownloadFinished(name) {
            companion.speak(qsTr("C’est arrivé !"), qsTr("« %1 » est téléchargé.").arg(name), true,
                [{ label: qsTr("Ouvrir le dossier"), run: () => Qt.openUrlExternally("file://" + HomeInfo.downloadsFolder) }])
        }
    }

    // ── Le temps qui passe ───────────────────────────────
    property double startedAt: Date.now()
    property string lateNight: ""

    Timer {
        interval: 60000
        running: true
        repeat: true
        onTriggered: {
            const now = new Date()
            // Une fois par nuit
            if (now.getHours() >= 0 && now.getHours() < 4 && companion.lateNight !== now.toDateString()) {
                if (companion.speak(qsTr("Il se fait tard."), qsTr("Je reste avec toi, mais pense à dormir un peu."), false))
                    companion.lateNight = now.toDateString()
            }
            // Bavarde : une pause proposée toutes les deux heures
            if (companion.chatty && now.getTime() - companion.startedAt > 2 * 3600 * 1000) {
                if (companion.speak(qsTr("Et si on soufflait deux minutes ?"), qsTr("Ça fait un moment qu’on travaille."), false))
                    companion.startedAt = now.getTime()
            }
        }
    }
}
