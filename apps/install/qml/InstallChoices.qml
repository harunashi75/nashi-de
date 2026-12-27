import QtQml
import NashiInstall

// Les réponses données aux questions, ce qui s'en déduit et ce qui leur manque.
// Les pages les lisent et les changent ; Main.qml mène d'une étape à l'autre
QtObject {
    property string layout: Installer.layoutForLanguage(Installer.language)
    property string variant: ""
    property string timezone: Installer.defaultTimezone
    property string disk: ""
    // Sur ce disque : « disk » (tout effacer), « free » (l'espace libre),
    // « partition » (à la place de celle-ci) ou « manual »
    property string mode: "disk"
    property string partition: ""
    // Chiffrement de la partition du système : une phrase secrète au démarrage
    property bool encrypt: false
    property string passphrase: ""
    property string passphraseConfirmation: ""
    // Le partitionnement manuel (installlogic.h) : le plan, le disque d'après
    // lequel il a été fait, et la rangée ouverte
    property var manual: []
    property var manualBase: []
    property int openRow: -1
    // Un /home gardé d'un autre disque (manuel)
    property string homePartition: ""
    // Mettre à jour pendant l'installation, s'il y a Internet
    property bool update: true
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
    readonly property bool online: Installer.network.networkConnected
    // Les /home d'avant, ext4 ou xfs, qu'on peut garder sur les autres disques
    readonly property var homeChoices: {
        const list = []
        for (const entry of mode === "manual" ? Installer.disks : []) {
            if (!entry.live && entry.path !== disk)
                list.push(...entry.partitions.filter(part => part.homeUsable))
        }
        return list
    }
    readonly property var selectedHome: homeChoices.find(entry => entry.path === homePartition)
    // Un /home existant sert, ici ou sur un autre disque, sans être formaté
    readonly property bool keptHomeUsed: mode === "manual"
        && (!!selectedHome || manual.some(entry => entry.use === "/home" && !entry.format))
    readonly property string manualProblem: mode === "manual" ? Installer.manualProblem(manual) : ""
    readonly property var planned: selectedDisk ? Installer.plannedLayout(selectedDisk, mode, partition, manual) : []
    readonly property var losses: selectedDisk ? Installer.lostPartitions(selectedDisk, mode, partition, manual) : []
    readonly property bool placeReady: !!selectedDisk && selectedDisk.usable && passphraseReady
        && (mode === "disk" || (mode === "free" && selectedDisk.freeUsable)
            || (mode === "partition" && !!selectedPartition && selectedPartition.usable)
            || (mode === "manual" && selectedDisk.manual && manualProblem === ""))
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
        homePartition = ""
        openRow = -1
    }

    // Le manuel part du disque tel qu'il est ; une partition EFI y sert déjà
    function startManual() {
        const layout = selectedDisk.layout
        const esp = layout.findIndex(entry => entry.esp)
        manualBase = layout
        manual = esp < 0 ? layout : Installer.manualUse(layout, esp, "efi")
        mode = "manual"
        partition = ""
        homePartition = ""
        openRow = -1
    }

    // Le disque a changé depuis le plan (clé branchée, partition modifiée
    // ailleurs) : le plan ne vaut plus rien
    function checkManual() {
        if (mode !== "manual")
            return
        if (!selectedDisk || !selectedDisk.usable || !selectedDisk.manual)
            mode = "disk"
        else if (JSON.stringify(selectedDisk.layout) !== JSON.stringify(manualBase))
            startManual()
    }

    function createPartition(index, bytes) {
        manual = Installer.manualCreate(manual, index, bytes, selectedDisk.size)
        openRow = manual[index]?.kind === "part" ? index : -1
        if (manual.some(entry => entry.use === "/home"))
            homePartition = ""
    }

    function deletePartition(index) {
        manual = Installer.manualDelete(manual, index, selectedDisk.size)
        openRow = -1
    }

    function usePartition(index, use) {
        manual = Installer.manualUse(manual, index, use)
        if (use === "/home")
            homePartition = ""
    }

    function formatPartition(index, format) {
        manual = Installer.manualFormat(manual, index, format)
    }

    // Un seul /home : celui d'un autre disque prend la place de celui du plan
    function keepHome(path) {
        const index = manual.findIndex(entry => entry.use === "/home")
        if (path !== "" && index >= 0)
            manual = Installer.manualUse(manual, index, "")
        homePartition = path
    }

    // « Sera effacé : Windows (280 Go), home (80 Go). », vide si rien ne l'est
    function lossText() {
        if (losses.length === 0)
            return ""
        return qsTr("Sera effacé définitivement : %1.")
            .arg(losses.map(entry => qsTr("%1 (%2)").arg(partitionTitle(entry)).arg(Installer.sizeLabel(entry.size))).join(", "))
    }

    // « Windows », sinon « EFI », « ntfs » ou « nvme0n1p3 »
    function partitionTitle(entry) {
        return entry.label || (entry.esp ? "EFI" : "") || entry.fstype || partitionName(entry)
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

    function placeLabel() {
        if (mode === "free")
            return qsTr("espace libre · %1").arg(selectedDisk ? selectedDisk.freeLabel : "")
        if (mode === "partition")
            return qsTr("à la place de %1 · %2").arg(partitionName(selectedPartition)).arg(partitionLabel(selectedPartition))
        if (mode === "manual")
            return qsTr("manuel")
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
            manual: mode === "manual" ? manual : [],
            diskLayout: mode === "manual" ? selectedDisk.layout : [],
            homePartition: selectedHome ? selectedHome.path : "",
            update: update && online,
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
