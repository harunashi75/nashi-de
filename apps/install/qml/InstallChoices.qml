import QtQml
import NashiInstall

// Les réponses données aux questions, ce qui s'en déduit et ce qui leur manque.
// Les pages les lisent et les changent ; Main.qml mène d'une étape à l'autre
QtObject {
    property string layout: Installer.layoutForLanguage(Installer.language)
    property string variant: ""
    property string timezone: Installer.defaultTimezone
    property string disk: ""
    // Sur ce disque : « disk » (tout effacer), « free » (l'espace libre)
    // ou « partition » (à la place de celle-ci)
    property string mode: "disk"
    property string partition: ""
    // Chiffrement de la partition du système : une phrase secrète au démarrage
    property bool encrypt: false
    property string passphrase: ""
    property string passphraseConfirmation: ""
    // Version légère : sans plasma-workspace (ni PowerDevil, ni portail KDE)
    property bool light: false
    // « plus de choix » de l'étape disque : /home gardé, version légère
    property bool moreChoices: false
    property string homePartition: ""
    property string fullName: ""
    property string username: ""
    property bool usernameEdited: false
    property string hostname: ""
    property bool hostnameEdited: false
    property string password: ""
    property string confirmation: ""
    property bool autologin: false

    // Elle ferme les yeux pendant qu'on tape un mot de passe
    property bool secretTyping: false

    readonly property var selectedDisk: Installer.disks.find(entry => entry.path === disk)
    // Un /home d'avant, ext4 ou xfs, qu'on peut garder : ni sur le disque
    // effacé, ni à la place de la partition remplacée
    readonly property var homeChoices: {
        const list = []
        for (const entry of Installer.disks) {
            if (entry.live || (mode === "disk" && entry.path === disk))
                continue
            for (const part of entry.partitions) {
                if (part.homeUsable && !(mode === "partition" && part.path === partition))
                    list.push(part)
            }
        }
        return list
    }
    readonly property var selectedHome: homeChoices.find(entry => entry.path === homePartition)
    readonly property var selectedPartition: selectedDisk
        ? selectedDisk.partitions.find(entry => entry.path === partition) : undefined
    readonly property string usernameProblem: Installer.usernameProblem(username)
    readonly property string hostnameProblem: Installer.hostnameProblem(hostname)
    readonly property bool passwordsMatch: password !== "" && password === confirmation
    readonly property bool passphraseReady: !encrypt
        || (passphrase !== "" && passphrase === passphraseConfirmation)

    function label(list, id) {
        const entry = list.find(choice => choice.id === id)
        return entry ? entry.label : id
    }

    function diskLabel(entry) {
        if (!entry)
            return ""
        const name = entry.model !== "" ? entry.model : entry.path
        return qsTr("%1 · %2").arg(name).arg(entry.sizeLabel)
    }

    // Un disque choisi : l'espace libre d'abord s'il y en a assez, pour ne
    // rien effacer sans le demander
    function chooseDisk(entry) {
        disk = entry.path
        mode = entry.freeUsable ? "free" : "disk"
        partition = ""
    }

    // « ntfs « Windows » · 200 Go »
    function partitionLabel(entry) {
        if (!entry)
            return ""
        let kind = entry.fstype
        if (entry.label !== "")
            kind = (kind + " " + qsTr("« %1 »").arg(entry.label)).trim()
        return kind === "" ? entry.sizeLabel : qsTr("%1 · %2").arg(kind).arg(entry.sizeLabel)
    }

    // « nvme0n1p3 »
    function partitionName(entry) {
        return entry ? entry.path.replace("/dev/", "") : ""
    }

    // « /home gardé · légère » : ce qui change des choix proposés
    function choicesSummary() {
        const parts = []
        if (selectedHome)
            parts.push(qsTr("/home gardé"))
        if (light)
            parts.push(qsTr("légère"))
        return parts.join(" · ")
    }

    function placeLabel() {
        if (mode === "free")
            return qsTr("espace libre · %1").arg(selectedDisk ? selectedDisk.freeLabel : "")
        if (mode === "partition")
            return qsTr("à la place de %1 · %2").arg(partitionName(selectedPartition)).arg(partitionLabel(selectedPartition))
        return qsTr("tout le disque")
    }

    // Ce que nashi-install-run reçoit
    function request() {
        return {
            disk: disk,
            mode: mode,
            partition: mode === "partition" ? partition : "",
            encrypt: encrypt,
            passphrase: encrypt ? passphrase : "",
            light: light,
            homePartition: selectedHome ? selectedHome.path : "",
            hostname: hostname,
            username: username,
            fullName: fullName,
            password: password,
            locale: Installer.language,
            layout: layout,
            variant: variant,
            timezone: timezone,
            autologin: autologin
        }
    }
}
