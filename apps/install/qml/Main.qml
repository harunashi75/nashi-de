pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiInstall

// nashi-install : installe Nashi OS depuis la clé live, sur un disque
// entier ou à côté d'un autre système. En Calme (maquette design/calme/aura.html) : une question à la fois,
// des mots et des traits, la lumière d'Airi en haut et Nashi Aura derrière,
// qui travaille pendant l'installation. Rien n'est écrit sur le disque avant
// d'avoir maintenu « maintiens pour effacer et installer ».
NWindow {
    id: window

    title: qsTr("Installer Nashi OS")
    iconSource: "qrc:/nashi/icons/org.nashi.Install.svg"
    width: 1120
    height: 740
    minimumWidth: 780
    minimumHeight: 600
    visible: true

    // Étapes : 0 langue, 1 clavier, 2 fuseau, 3 disque, 4 compte,
    // 5 résumé, 6 installation, 7 fin
    property int step: 0
    readonly property int summaryStep: 5
    readonly property int installStep: 6

    // Choix en cours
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
    // « plus de choix » de l'étape disque : système de fichiers, /home, légère
    property bool moreChoices: false
    property string filesystem: "ext4"
    property string homePartition: ""
    property string fullName: ""
    property string username: ""
    property bool usernameEdited: false
    property string hostname: ""
    property bool hostnameEdited: false
    property string password: ""
    property string confirmation: ""
    property bool autologin: false

    readonly property bool cinema: step >= installStep
    readonly property bool failed: step === installStep && Installer.errorCode !== ""
    // Elle ferme les yeux pendant qu'on tape un mot de passe
    property bool secretTyping: false

    readonly property var stepNames: [qsTr("langue"), qsTr("clavier"), qsTr("heure"),
        qsTr("disque"), qsTr("toi"), qsTr("relis"), qsTr("installation")]

    // Ce qu'Airi dit à chaque étape : une phrase, puis une précision
    readonly property string headline: {
        switch (step) {
        case 0: return qsTr("Bonjour. Moi, c’est Airi.")
        case 1: return qsTr("Quel clavier as-tu sous les doigts ?")
        case 2: return qsTr("Tu es où dans le monde ?")
        case 3: return moreChoices ? qsTr("Encore quelques choix.") : qsTr("Où est-ce que je m’installe ?")
        case 4: return fullName.trim() === "" ? qsTr("Et toi, comment tu t’appelles ?")
                                              : qsTr("Enchantée, %1.").arg(fullName.trim().split(" ")[0])
        case 5: return qsTr("On y va ?")
        case 6: return failed ? qsTr("L’installation s’est arrêtée.") : stepLabel(Installer.step)
        default: return qsTr("C’est fait.")
        }
    }
    readonly property string detail: {
        switch (step) {
        case 0: return Installer.uefi
                ? qsTr("Je t’accompagne pendant l’installation. Dans quelle langue on se parle ?")
                : qsTr("Cet ordinateur a démarré la clé en mode BIOS, et je ne m’installe qu’en UEFI. Redémarre et choisis l’entrée « UEFI » de la clé dans le menu de démarrage (souvent F12, F11 ou Échap), ou active l’UEFI dans les réglages du microprogramme. Tu peux continuer d’essayer Nashi OS sans l’installer.")
        case 1: return qsTr("Ce sera aussi celui de l’écran de connexion.")
        case 2: return qsTr("Une ville proche suffit : je réglerai l’heure.")
        case 3: return moreChoices ? qsTr("Rien d’obligatoire : ce qui est proposé convient presque toujours.")
                     : mode === "free" ? qsTr("Je m’installe dans l’espace libre : le reste du disque n’est pas touché.")
                     : mode === "partition" ? qsTr("Je prends la place de cette partition : elle sera effacée, pas le reste.")
                     : qsTr("Je prends tout le disque choisi : ce qu’il contient sera effacé.")
        case 4: return secretTyping ? qsTr("Je ne regarde pas, promis.")
                                    : qsTr("Ton compte ouvre la session et administre l’ordinateur.")
        case 5: return qsTr("Relis bien. Rien n’a encore été modifié.")
        case 6: return failed ? errorText(Installer.errorCode)
                              : qsTr("Quelques minutes. Garde l’ordinateur branché.")
        default: return qsTr("Redémarre, puis retire la clé quand l’écran s’éteint. On se retrouve à l’écran de connexion.")
        }
    }

    // La part du travail déjà faite : la copie en occupe l'essentiel
    readonly property real share: {
        if (step > installStep)
            return 1
        const order = ["check", "partition", "format", "copy", "system", "user", "boot", "finish"]
        const index = order.indexOf(Installer.step)
        if (index < 3)
            return Math.max(0, index) * 0.02
        if (index === 3)
            return 0.06 + Installer.progress / 100 * 0.70
        return 0.76 + (index - 4) * 0.06
    }

    // Pendant la copie : quelques mots sur ce qui attend
    readonly property var tips: [
        qsTr("Écris ce que tu veux dans la ligne en bas : « ouvre le terminal », « accent soleil »…"),
        qsTr("Le fond respire avec toi. Il se tait quand tu travailles."),
        qsTr("Une clé USB ? Dis-moi « éjecte la clé »."),
        qsTr("Tes notifications, c’est moi qui te les dirai."),
        qsTr("Clic droit sur n’importe quoi : ses verbes, rien de plus.")
    ]
    property int tip: 0
    Timer {
        interval: 7000
        repeat: true
        running: window.step === window.installStep && !window.failed
        onTriggered: window.tip = (window.tip + 1) % window.tips.length
    }

    // Une petite joie à chaque étape franchie
    Timer {
        id: cheer
        interval: 900
    }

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
    // Ce qui reste d'un autre système quand Nashi ne prend pas tout
    readonly property bool sharing: mode !== "disk"
    readonly property string usernameProblem: Installer.usernameProblem(username)
    readonly property string hostnameProblem: Installer.hostnameProblem(hostname)
    readonly property bool passwordsMatch: password !== "" && password === confirmation
    readonly property bool passphraseReady: !encrypt
        || (passphrase !== "" && passphrase === passphraseConfirmation)

    readonly property bool canContinue: {
        switch (step) {
        case 0: return Installer.language !== "" && Installer.uefi
        case 1: return layout !== ""
        case 2: return timezone !== ""
        case 3: return !!selectedDisk && selectedDisk.usable
                    && (mode === "disk" || (mode === "free" && selectedDisk.freeUsable)
                        || (mode === "partition" && !!selectedPartition && selectedPartition.usable))
                    && passphraseReady
        case 4: return usernameProblem === "" && hostnameProblem === "" && passwordsMatch
        default: return true
        }
    }

    function label(choices, id) {
        const entry = choices.find(choice => choice.id === id)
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

    // « btrfs · /home gardé · légère » : ce qui change des choix proposés
    function choicesSummary() {
        const parts = []
        if (filesystem !== "ext4")
            parts.push(filesystem)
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

    function stepLabel(id) {
        switch (id) {
        case "check": return qsTr("Vérification de l’ordinateur…")
        case "partition": return qsTr("Préparation du disque…")
        case "format": return qsTr("Formatage…")
        case "copy": return qsTr("Copie du système…")
        case "system": return qsTr("Configuration du système…")
        case "user": return qsTr("Création de ton compte…")
        case "boot": return qsTr("Installation du démarrage…")
        case "finish": return qsTr("Finalisation…")
        default: return qsTr("Préparation…")
        }
    }

    function errorText(code) {
        switch (code) {
        case "auth": return qsTr("L’autorisation a été refusée : rien n’a été modifié.")
        case "notlive": return qsTr("L’installation se lance seulement depuis la clé Nashi OS.")
        case "notuefi": return qsTr("Cet ordinateur a démarré en mode BIOS. Nashi OS demande un démarrage UEFI : active-le dans les réglages du microprogramme, puis redémarre sur la clé.")
        case "livedisk": return qsTr("Ce disque contient la clé Nashi OS : choisis-en un autre.")
        case "mounted": return qsTr("Ce disque est en cours d’utilisation : choisis-en un autre.")
        case "small": return qsTr("Ce disque est trop petit : il faut au moins 20 Go.")
        case "disk": return qsTr("Ce disque n’est plus disponible.")
        case "notgpt": return qsTr("Ce disque utilise une ancienne table de partitions (MBR) : je ne peux m’y installer qu’en prenant tout le disque.")
        case "nospace": return qsTr("Il n’y a pas assez de place : il faut au moins 21 Go. Rien n’a été modifié.")
        case "partition": return qsTr("Cette partition n’est plus disponible : choisis-en une autre.")
        case "home": return qsTr("Le /home à garder n’est plus utilisable : choisis-en un autre, ou aucun.")
        case "source":
        case "tools": return qsTr("La clé Nashi OS est incomplète : recrée-la à partir de l’image.")
        default: return qsTr("L’installation n’a pas abouti.")
        }
    }

    function plain(text) {
        return String(text ?? "").replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;")
    }

    function install() {
        window.step = window.installStep
        Installer.start({
            disk: window.disk,
            mode: window.mode,
            partition: window.mode === "partition" ? window.partition : "",
            encrypt: window.encrypt,
            passphrase: window.encrypt ? window.passphrase : "",
            light: window.light,
            filesystem: window.filesystem,
            homePartition: window.selectedHome ? window.selectedHome.path : "",
            hostname: window.hostname,
            username: window.username,
            fullName: window.fullName,
            password: window.password,
            locale: Installer.language,
            layout: window.layout,
            variant: window.variant,
            timezone: window.timezone,
            autologin: window.autologin
        })
    }

    onStepChanged: {
        secretTyping = false
        moreChoices = false
        if (step > 0 && step < installStep)
            cheer.restart()
        if (step === 0)
            languageList.showCurrent()
        else if (step === 1)
            layoutList.showCurrent()
        else if (step === 2)
            timezoneList.showCurrent()
        else if (step === 3)
            Installer.refreshDisks()
    }

    // Pas de fermeture en pleine installation : le disque serait à moitié écrit
    onClosing: close => close.accepted = !Installer.running

    Connections {
        target: Installer
        function onStateChanged() {
            if (Installer.finished)
                window.step = 7
        }
        // La langue proposée pour le clavier suit la langue choisie
        function onLanguageChanged() {
            window.layout = Installer.layoutForLanguage(Installer.language)
            window.variant = ""
        }
    }

    // Nashi Aura : calme pendant les questions, au travail pendant
    // l'installation, ouverte à la fin
    Aura {
        anchors.fill: parent
        anchors.bottomMargin: window.maximized ? 0 : 1
        mood: window.failed ? "focus"
            : window.step > window.installStep ? "listening"
            : window.step === window.installStep ? "executing"
            : window.secretTyping ? "activity"
            : "rest"
        light: !Theme.darkMode
        accent: Theme.accentColor
        background: Theme.windowColor
        still: Theme.reduceMotion
    }

    // Le ciel de Calme Horizon, par-dessus l'aura
    NSky {
        anchors.fill: parent
        light: !Theme.darkMode
        accent: Theme.accentColor
        still: Theme.reduceMotion
    }

    // ============================================================
    // Les étapes, en mots : les passées se rouvrent d'un clic
    // ============================================================

    Row {
        id: steps

        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: 6
        spacing: 18

        Repeater {
            model: window.stepNames

            Text {
                id: stepWord

                required property string modelData
                required property int index
                readonly property bool current: index === Math.min(window.step, window.installStep)
                readonly property bool done: index < window.step
                readonly property bool reachable: done && !window.cinema

                text: modelData
                color: current ? Theme.textColor
                    : reachable && stepHover.hovered ? Theme.textColor
                    : done ? Theme.mutedTextColor : Theme.subtleTextColor
                font.pixelSize: 13
                Accessible.role: Accessible.PageTab
                Accessible.name: modelData

                Behavior on color { ColorAnimation { duration: Theme.motionFast } }

                HoverHandler {
                    id: stepHover
                    enabled: stepWord.reachable
                    cursorShape: Qt.PointingHandCursor
                }
                TapHandler {
                    enabled: stepWord.reachable
                    onTapped: window.step = stepWord.index
                }
            }
        }
    }

    // ============================================================
    // Une question à la fois
    // ============================================================

    ColumnLayout {
        anchors.top: steps.bottom
        anchors.bottom: nav.top
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.topMargin: 28
        anchors.bottomMargin: 18
        width: Math.min(620, parent.width - 80)
        spacing: 0

        // L'installation se raconte plus bas, au milieu
        Item {
            Layout.preferredHeight: window.cinema ? Math.max(0, (parent.height - 300) * 0.4) : 0
        }

        NAiriLight {
            Layout.alignment: Qt.AlignHCenter
            Layout.bottomMargin: 26
            visible: window.step !== window.installStep || window.failed
            size: 30
            animated: !Theme.reduceMotion
            light: Theme.darkMode ? Theme.accentColor : Theme.accentTextColor
            ink: Theme.textColor
            background: Theme.windowColor
            bad: Theme.dangerColor
            mood: window.failed ? "sad"
                : window.secretTyping ? "sleep"
                : cheer.running || window.step > window.installStep ? "happy"
                : "idle"
        }

        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            textFormat: Text.PlainText
            text: window.headline
            color: Theme.textColor
            font.pixelSize: 30
            font.weight: Font.Light
            font.letterSpacing: -0.3
            wrapMode: Text.WordWrap
        }

        Text {
            Layout.fillWidth: true
            Layout.topMargin: 8
            horizontalAlignment: Text.AlignHCenter
            textFormat: Text.PlainText
            text: window.detail
            color: Theme.mutedTextColor
            font.pixelSize: 15
            lineHeight: 1.15
            wrapMode: Text.WordWrap
        }

        // Une page par étape, à la place de la précédente
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 26

            // 0. Langue
            ChoiceList {
                id: languageList

                anchors.fill: parent
                visible: window.step === 0

                choices: Installer.languages
                currentId: Installer.language
                placeholder: qsTr("une autre langue…")
                onChosen: id => Installer.setLanguage(id)
            }

            // 1. Clavier
            ColumnLayout {
                anchors.fill: parent
                visible: window.step === 1
                spacing: 14

                ChoiceList {
                    id: layoutList

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    choices: Installer.layouts
                    currentId: window.layout
                    placeholder: qsTr("une autre disposition…")
                    onChosen: id => {
                        window.layout = id
                        window.variant = ""
                    }
                }

                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.fillWidth: false
                    Layout.preferredWidth: 360
                    spacing: 14

                    Text {
                        text: qsTr("variante")
                        color: Theme.subtleTextColor
                        font.pixelSize: 13
                    }

                    NComboBox {
                        Layout.fillWidth: true
                        model: Installer.variants(window.layout)
                        textRole: "label"
                        valueRole: "id"
                        currentIndex: Math.max(0, model.findIndex(entry => entry.id === window.variant))
                        Accessible.name: qsTr("Variante du clavier")
                        onActivated: index => window.variant = model[index].id
                    }
                }
            }

            // 2. Fuseau horaire
            ChoiceList {
                id: timezoneList

                anchors.fill: parent
                visible: window.step === 2

                choices: Installer.timezones
                currentId: window.timezone
                placeholder: qsTr("une ville proche…")
                onChosen: id => window.timezone = id
            }

            // 3. Disque : des mots, la lumière devant le choisi
            ColumnLayout {
                anchors.fill: parent
                visible: window.step === 3 && !window.moreChoices
                spacing: 4

                Repeater {
                    model: Installer.disks

                    delegate: Item {
                        id: diskRow

                        required property var modelData
                        readonly property bool selected: modelData.path === window.disk
                        readonly property bool lit: selected || diskHover.hovered || activeFocus

                        Layout.alignment: Qt.AlignHCenter
                        implicitWidth: diskLine.implicitWidth
                        implicitHeight: 34
                        activeFocusOnTab: modelData.usable

                        Accessible.role: Accessible.RadioButton
                        Accessible.name: window.diskLabel(modelData)
                        Accessible.checkable: true
                        Accessible.checked: selected

                        Keys.onSpacePressed: window.chooseDisk(modelData)
                        Keys.onReturnPressed: window.chooseDisk(modelData)

                        Row {
                            id: diskLine

                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 10

                            Rectangle {
                                anchors.verticalCenter: parent.verticalCenter
                                width: 5
                                height: 5
                                radius: 2.5
                                color: diskRow.selected ? Theme.accentTextColor : "transparent"
                            }
                            Text {
                                id: diskName

                                textFormat: Text.PlainText
                                text: diskRow.modelData.model !== "" ? diskRow.modelData.model : diskRow.modelData.path
                                color: !diskRow.modelData.usable ? Theme.subtleTextColor
                                    : diskRow.lit ? Theme.textColor : Theme.mutedTextColor
                                font.pixelSize: 16
                                font.underline: diskRow.activeFocus
                            }
                            Text {
                                anchors.baseline: diskName.baseline
                                textFormat: Text.PlainText
                                text: {
                                    const entry = diskRow.modelData
                                    const parts = [entry.sizeLabel]
                                    if (entry.transport !== "")
                                        parts.push(entry.transport.toUpperCase())
                                    if (entry.live)
                                        parts.push(qsTr("clé Nashi OS"))
                                    else if (entry.inUse)
                                        parts.push(qsTr("en cours d’utilisation"))
                                    else if (entry.tooSmall)
                                        parts.push(qsTr("trop petit (20 Go au moins)"))
                                    else if (entry.removable)
                                        parts.push(qsTr("amovible"))
                                    return parts.join(" · ")
                                }
                                color: Theme.subtleTextColor
                                font.pixelSize: 13
                            }
                        }

                        HoverHandler {
                            id: diskHover
                            enabled: diskRow.modelData.usable
                            cursorShape: Qt.PointingHandCursor
                        }
                        TapHandler {
                            enabled: diskRow.modelData.usable
                            onTapped: window.chooseDisk(diskRow.modelData)
                        }
                    }
                }

                // Sur le disque choisi : où, exactement
                component PlaceChoice: Item {
                    id: choice

                    property string title: ""
                    property string note: ""
                    property bool chosen: false
                    property bool available: true
                    readonly property bool lit: chosen || choiceHover.hovered || activeFocus
                    signal picked()

                    Layout.alignment: Qt.AlignHCenter
                    implicitWidth: choiceLine.implicitWidth
                    implicitHeight: 28
                    activeFocusOnTab: available

                    Accessible.role: Accessible.RadioButton
                    Accessible.name: title + " " + note
                    Accessible.checkable: true
                    Accessible.checked: chosen

                    Keys.onSpacePressed: if (available) choice.picked()
                    Keys.onReturnPressed: if (available) choice.picked()

                    Row {
                        id: choiceLine

                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 10

                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            width: 5
                            height: 5
                            radius: 2.5
                            color: choice.chosen ? Theme.accentTextColor : "transparent"
                        }
                        Text {
                            id: choiceTitle

                            textFormat: Text.PlainText
                            text: choice.title
                            color: !choice.available ? Theme.subtleTextColor
                                : choice.lit ? Theme.textColor : Theme.mutedTextColor
                            font.pixelSize: 14
                            font.underline: choice.activeFocus
                        }
                        Text {
                            anchors.baseline: choiceTitle.baseline
                            textFormat: Text.PlainText
                            text: choice.note
                            color: Theme.subtleTextColor
                            font.pixelSize: 12
                        }
                    }

                    HoverHandler {
                        id: choiceHover
                        enabled: choice.available
                        cursorShape: Qt.PointingHandCursor
                    }
                    TapHandler {
                        enabled: choice.available
                        onTapped: choice.picked()
                    }
                }

                Text {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 18
                    visible: !!window.selectedDisk && window.selectedDisk.usable
                    text: qsTr("et sur ce disque ?")
                    color: Theme.subtleTextColor
                    font.pixelSize: 13
                }

                PlaceChoice {
                    visible: !!window.selectedDisk && window.selectedDisk.usable && window.selectedDisk.gpt
                    available: !!window.selectedDisk && window.selectedDisk.freeUsable
                    chosen: window.mode === "free"
                    title: qsTr("dans l’espace libre")
                    note: !window.selectedDisk ? ""
                        : window.selectedDisk.freeUsable
                            ? qsTr("%1 · rien n’est effacé").arg(window.selectedDisk.freeLabel)
                            : qsTr("%1 · pas assez (21 Go au moins)").arg(window.selectedDisk.freeLabel)
                    onPicked: {
                        window.mode = "free"
                        window.partition = ""
                    }
                }

                Repeater {
                    model: window.selectedDisk && window.selectedDisk.usable && window.selectedDisk.gpt
                        ? window.selectedDisk.partitions : []

                    delegate: PlaceChoice {
                        required property var modelData

                        visible: modelData.usable || modelData.size >= 1000000000
                        available: modelData.usable
                        chosen: window.mode === "partition" && window.partition === modelData.path
                        title: qsTr("à la place de %1").arg(window.partitionName(modelData))
                        note: modelData.usable ? qsTr("%1 · effacée").arg(window.partitionLabel(modelData))
                                               : qsTr("%1 · trop petite").arg(window.partitionLabel(modelData))
                        onPicked: {
                            window.mode = "partition"
                            window.partition = modelData.path
                        }
                    }
                }

                PlaceChoice {
                    visible: !!window.selectedDisk && window.selectedDisk.usable
                    chosen: window.mode === "disk"
                    title: qsTr("tout le disque")
                    note: qsTr("tout est effacé")
                    onPicked: {
                        window.mode = "disk"
                        window.partition = ""
                    }
                }

                // Chiffrer : une phrase secrète, demandée à chaque démarrage
                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 16
                    visible: !!window.selectedDisk && window.selectedDisk.usable
                    spacing: 14

                    Text {
                        text: qsTr("chiffrer le système")
                        color: Theme.mutedTextColor
                        font.pixelSize: 14
                    }
                    NSwitch {
                        checked: window.encrypt
                        Accessible.name: qsTr("Chiffrer le système")
                        onToggled: value => window.encrypt = value
                    }
                }

                GridLayout {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 4
                    visible: window.encrypt && !!window.selectedDisk && window.selectedDisk.usable
                    columns: 2
                    columnSpacing: 22
                    rowSpacing: 4

                    Text {
                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        text: qsTr("phrase secrète")
                        color: Theme.subtleTextColor
                        font.pixelSize: 13
                    }
                    NTextField {
                        Layout.preferredWidth: 280
                        echoMode: TextInput.Password
                        text: window.passphrase
                        Accessible.name: qsTr("Phrase secrète du chiffrement")
                        onTextEdited: window.passphrase = text
                        onActiveFocusChanged: window.secretTyping = activeFocus
                    }
                    Text {
                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        text: qsTr("encore")
                        color: Theme.subtleTextColor
                        font.pixelSize: 13
                    }
                    NTextField {
                        Layout.preferredWidth: 280
                        echoMode: TextInput.Password
                        text: window.passphraseConfirmation
                        Accessible.name: qsTr("Confirmer la phrase secrète")
                        onTextEdited: window.passphraseConfirmation = text
                        onActiveFocusChanged: window.secretTyping = activeFocus
                    }
                }

                Text {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 4
                    Layout.maximumWidth: 460
                    visible: window.encrypt && !!window.selectedDisk && window.selectedDisk.usable
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: window.passphraseConfirmation !== "" && window.passphrase !== window.passphraseConfirmation
                        ? qsTr("Les deux phrases sont différentes.")
                        : window.passphrase !== "" && window.passphrase.length < 8
                            ? qsTr("Courte : 8 caractères ou plus la rendent difficile à deviner.")
                            : qsTr("Demandée à chaque démarrage, avant tout le reste. Perdue, tes fichiers le sont aussi : je ne peux pas la retrouver.")
                    color: window.passphraseConfirmation !== "" && window.passphrase !== window.passphraseConfirmation
                        ? Theme.dangerColor : Theme.subtleTextColor
                    font.pixelSize: 12
                }

                // Le reste, à part : système de fichiers, /home, version légère
                NButton {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 10
                    visible: !!window.selectedDisk && window.selectedDisk.usable
                    text: window.filesystem !== "ext4" || window.selectedHome || window.light
                        ? qsTr("plus de choix · %1").arg(window.choicesSummary())
                        : qsTr("plus de choix…")
                    onClicked: window.moreChoices = true
                }

                Text {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 4
                    visible: !!window.selectedDisk && window.selectedDisk.usable && !window.selectedDisk.gpt
                    text: qsTr("Table de partitions ancienne (MBR) : seulement tout le disque.")
                    color: Theme.subtleTextColor
                    font.pixelSize: 12
                }

                Text {
                    Layout.alignment: Qt.AlignHCenter
                    visible: Installer.disks.length === 0
                    text: qsTr("Aucun disque trouvé.")
                    color: Theme.mutedTextColor
                    font.pixelSize: 14
                }

                NButton {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 10
                    text: qsTr("actualise")
                    onClicked: Installer.refreshDisks()
                }

                Item { Layout.fillHeight: true }
            }

            // 3 bis. Plus de choix : système de fichiers, /home gardé, légère
            ColumnLayout {
                anchors.fill: parent
                visible: window.step === 3 && window.moreChoices
                spacing: 4

                Text {
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("système de fichiers")
                    color: Theme.subtleTextColor
                    font.pixelSize: 13
                }
                PlaceChoice {
                    chosen: window.filesystem === "ext4"
                    title: qsTr("ext4")
                    note: qsTr("le plus simple, éprouvé")
                    onPicked: window.filesystem = "ext4"
                }
                PlaceChoice {
                    chosen: window.filesystem === "btrfs"
                    title: qsTr("btrfs")
                    note: qsTr("compressé, prêt pour les instantanés")
                    onPicked: window.filesystem = "btrfs"
                }

                Text {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 18
                    text: qsTr("tes fichiers (/home)")
                    color: Theme.subtleTextColor
                    font.pixelSize: 13
                }
                PlaceChoice {
                    chosen: !window.selectedHome
                    title: qsTr("avec le système")
                    note: qsTr("nouveaux")
                    onPicked: window.homePartition = ""
                }
                Repeater {
                    model: window.homeChoices

                    delegate: PlaceChoice {
                        required property var modelData

                        chosen: window.homePartition === modelData.path
                        title: qsTr("garder %1").arg(window.partitionName(modelData))
                        note: qsTr("%1 · rien n’y est effacé").arg(window.partitionLabel(modelData))
                        onPicked: window.homePartition = modelData.path
                    }
                }
                Text {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.maximumWidth: 460
                    visible: !!window.selectedHome
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: window.encrypt
                        ? qsTr("Ton dossier y est repris s’il porte le même nom de compte. Ce /home-là n’est pas chiffré.")
                        : qsTr("Ton dossier y est repris s’il porte le même nom de compte.")
                    color: Theme.subtleTextColor
                    font.pixelSize: 12
                }

                // Légère : sans les morceaux de Plasma que Nashi peut remplacer
                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 18
                    spacing: 14

                    Text {
                        text: qsTr("version légère")
                        color: Theme.mutedTextColor
                        font.pixelSize: 14
                    }
                    NSwitch {
                        checked: window.light
                        Accessible.name: qsTr("Version légère, sans Plasma")
                        onToggled: value => window.light = value
                    }
                }

                Text {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 4
                    Layout.maximumWidth: 460
                    visible: window.light
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: qsTr("Sans Plasma : je gère moi-même l’écran et la veille. Le partage d’écran (appels, OBS) n’y est pas.")
                    color: Theme.subtleTextColor
                    font.pixelSize: 12
                }

                NButton {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 14
                    primary: true
                    text: qsTr("c’est bon")
                    onClicked: window.moreChoices = false
                }

                Item { Layout.fillHeight: true }
            }

            // 4. Compte : des lignes soulignées, leur nom en pâle devant
            ColumnLayout {
                anchors.fill: parent
                visible: window.step === 4
                spacing: 0

                component FieldName: Text {
                    Layout.column: 0
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                    color: Theme.subtleTextColor
                    font.pixelSize: 13
                }
                component Problem: Text {
                    Layout.column: 1
                    Layout.maximumWidth: 300
                    visible: text !== ""
                    color: Theme.dangerColor
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }

                GridLayout {
                    Layout.alignment: Qt.AlignHCenter
                    columns: 2
                    columnSpacing: 22
                    rowSpacing: 6

                    FieldName { Layout.row: 0; text: qsTr("nom") }
                    NTextField {
                        Layout.row: 0
                        Layout.column: 1
                        Layout.preferredWidth: 300
                        text: window.fullName
                        placeholderText: qsTr("Camille Martin")
                        Accessible.name: qsTr("Nom complet")
                        onTextEdited: {
                            window.fullName = text
                            if (!window.usernameEdited)
                                window.username = Installer.suggestUsername(text)
                            if (!window.hostnameEdited)
                                window.hostname = Installer.suggestHostname(window.username)
                        }
                    }

                    FieldName { Layout.row: 1; text: qsTr("identifiant") }
                    NTextField {
                        Layout.row: 1
                        Layout.column: 1
                        Layout.preferredWidth: 300
                        text: window.username
                        Accessible.name: qsTr("Nom d’utilisateur")
                        onTextEdited: {
                            window.username = text
                            window.usernameEdited = true
                            if (!window.hostnameEdited)
                                window.hostname = Installer.suggestHostname(text)
                        }
                    }
                    Problem {
                        Layout.row: 2
                        text: window.username !== "" ? window.usernameProblem : ""
                    }

                    FieldName { Layout.row: 3; text: qsTr("ordinateur") }
                    NTextField {
                        Layout.row: 3
                        Layout.column: 1
                        Layout.preferredWidth: 300
                        text: window.hostname
                        Accessible.name: qsTr("Nom de l’ordinateur")
                        onTextEdited: {
                            window.hostname = text
                            window.hostnameEdited = true
                        }
                    }
                    Problem {
                        Layout.row: 4
                        text: window.hostname !== "" ? window.hostnameProblem : ""
                    }

                    FieldName { Layout.row: 5; text: qsTr("mot de passe") }
                    NTextField {
                        Layout.row: 5
                        Layout.column: 1
                        Layout.preferredWidth: 300
                        echoMode: TextInput.Password
                        text: window.password
                        Accessible.name: qsTr("Mot de passe")
                        onTextEdited: window.password = text
                        onActiveFocusChanged: window.secretTyping = activeFocus
                    }

                    FieldName { Layout.row: 6; text: qsTr("encore") }
                    NTextField {
                        Layout.row: 6
                        Layout.column: 1
                        Layout.preferredWidth: 300
                        echoMode: TextInput.Password
                        text: window.confirmation
                        Accessible.name: qsTr("Confirmer le mot de passe")
                        onTextEdited: window.confirmation = text
                        onActiveFocusChanged: window.secretTyping = activeFocus
                    }
                    Problem {
                        Layout.row: 7
                        text: window.confirmation !== "" && !window.passwordsMatch
                            ? qsTr("Les deux mots de passe sont différents.") : ""
                    }
                }

                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 22
                    spacing: 14

                    Text {
                        text: qsTr("ouvrir la session sans mot de passe")
                        color: Theme.mutedTextColor
                        font.pixelSize: 14
                    }
                    NSwitch {
                        checked: window.autologin
                        Accessible.name: qsTr("Ouvrir la session automatiquement")
                        onToggled: value => window.autologin = value
                    }
                }
                Text {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 4
                    visible: window.autologin
                    text: qsTr("Le mot de passe reste demandé pour administrer l’ordinateur.")
                    color: Theme.subtleTextColor
                    font.pixelSize: 12
                }

                Item { Layout.fillHeight: true }
            }

            // 5. Résumé
            ColumnLayout {
                anchors.fill: parent
                visible: window.step === 5
                spacing: 0

                GridLayout {
                    Layout.alignment: Qt.AlignHCenter
                    columns: 2
                    columnSpacing: 26
                    rowSpacing: 8

                    component Name: Text {
                        Layout.alignment: Qt.AlignRight
                        color: Theme.subtleTextColor
                        font.pixelSize: 14
                    }
                    component Value: Text {
                        Layout.maximumWidth: 360
                        textFormat: Text.PlainText
                        color: Theme.textColor
                        font.pixelSize: 15
                        elide: Text.ElideRight
                    }

                    Name { text: qsTr("langue") }
                    Value { text: window.label(Installer.languages, Installer.language) }
                    Name { text: qsTr("clavier") }
                    Value {
                        text: {
                            const layoutName = window.label(Installer.layouts, window.layout)
                            return window.variant === "" ? layoutName
                                : qsTr("%1 · %2").arg(layoutName)
                                    .arg(window.label(Installer.variants(window.layout), window.variant))
                        }
                    }
                    Name { text: qsTr("heure") }
                    Value { text: window.label(Installer.timezones, window.timezone) }
                    Name { text: qsTr("compte") }
                    Value {
                        text: window.fullName !== ""
                            ? qsTr("%1 (%2)").arg(window.fullName).arg(window.username) : window.username
                    }
                    Name { text: qsTr("ordinateur") }
                    Value { text: window.hostname }
                    Name { text: qsTr("disque") }
                    Value { text: window.diskLabel(window.selectedDisk) }
                    Name { text: qsTr("place") }
                    Value { text: window.placeLabel() }
                    Name { text: qsTr("chiffrement") }
                    Value { text: window.encrypt ? qsTr("oui · phrase secrète au démarrage") : qsTr("non") }
                    Name { text: qsTr("fichiers") }
                    Value {
                        text: window.selectedHome
                            ? qsTr("%1 · /home gardé sur %2").arg(window.filesystem).arg(window.partitionName(window.selectedHome))
                            : window.filesystem
                    }
                    Name { text: qsTr("version") }
                    Value { text: window.light ? qsTr("légère · sans Plasma") : qsTr("complète") }
                }

                Text {
                    Layout.fillWidth: true
                    Layout.topMargin: 26
                    horizontalAlignment: Text.AlignHCenter
                    textFormat: Text.StyledText
                    text: {
                        const erased = "<font color='%1'>%2</font>".arg(Theme.dangerColor)
                        if (window.mode === "free")
                            return qsTr("Rien n’est effacé : je m’installe dans l’espace libre de « %1 ». Les autres systèmes restent au menu du démarrage.")
                                .arg(window.plain(window.diskLabel(window.selectedDisk)))
                        if (window.mode === "partition")
                            return qsTr("La partition %1 (%2) sera %3. Le reste du disque est gardé.")
                                .arg(window.plain(window.partitionName(window.selectedPartition)))
                                .arg(window.plain(window.partitionLabel(window.selectedPartition)))
                                .arg(erased.arg(qsTr("effacée définitivement")))
                        return qsTr("Tout le contenu de « %1 » sera %2.")
                            .arg(window.plain(window.diskLabel(window.selectedDisk)))
                            .arg(erased.arg(qsTr("effacé définitivement")))
                    }
                    color: Theme.mutedTextColor
                    font.pixelSize: 14
                    wrapMode: Text.WordWrap
                }

                Item { Layout.fillHeight: true }
            }

            // 6. L'installation : un trait de lumière, et quelques mots
            ColumnLayout {
                anchors.fill: parent
                visible: window.step === 6
                spacing: 0

                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 8
                    visible: !window.failed
                    implicitWidth: 420
                    implicitHeight: 1
                    color: Theme.lineColor

                    Rectangle {
                        width: parent.width * window.share
                        height: 1
                        color: Theme.accentColor

                        Behavior on width {
                            NumberAnimation { duration: Theme.motionSlow }
                        }

                        // Une lueur au bout du trait
                        Rectangle {
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            width: 12
                            height: 3
                            radius: 1.5
                            color: Theme.accentColor
                            opacity: 0.45
                        }
                    }
                }

                Text {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 10
                    visible: !window.failed
                    text: qsTr("%1 %").arg(Math.round(window.share * 100))
                    color: Theme.subtleTextColor
                    font.pixelSize: 12
                }

                Text {
                    id: tipText

                    Layout.fillWidth: true
                    Layout.topMargin: 42
                    horizontalAlignment: Text.AlignHCenter
                    visible: !window.failed
                    textFormat: Text.PlainText
                    text: window.tips[window.tip]
                    color: Theme.subtleTextColor
                    font.pixelSize: 14
                    wrapMode: Text.WordWrap
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    visible: window.failed && Installer.errorDetail !== ""
                    textFormat: Text.PlainText
                    text: qsTr("Détail : %1").arg(Installer.errorDetail)
                    color: Theme.mutedTextColor
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
                Text {
                    Layout.fillWidth: true
                    Layout.topMargin: 6
                    horizontalAlignment: Text.AlignHCenter
                    visible: window.failed && Installer.errorCode !== "auth"
                    textFormat: Text.PlainText
                    text: qsTr("Le journal complet est dans %1.").arg(Installer.logPath)
                    color: Theme.subtleTextColor
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }

                Item { Layout.fillHeight: true }
            }

        }
    }

    // ============================================================
    // En bas : des mots
    // ============================================================

    Row {
        id: nav

        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 30
        spacing: 34

        NButton {
            anchors.verticalCenter: parent.verticalCenter
            visible: (window.step > 0 && window.step <= window.summaryStep) || window.failed
            text: qsTr("retour")
            onClicked: window.step = window.failed ? window.summaryStep : window.step - 1
        }

        NButton {
            anchors.verticalCenter: parent.verticalCenter
            visible: window.step < window.summaryStep
            primary: true
            enabled: window.canContinue
            text: qsTr("suivant")
            onClicked: window.step += 1
        }

        HoldButton {
            anchors.verticalCenter: parent.verticalCenter
            visible: window.step === window.summaryStep
            text: window.mode === "free" ? qsTr("maintiens pour installer")
                                         : qsTr("maintiens pour effacer et installer")
            onTriggered: window.install()
        }

        NButton {
            anchors.verticalCenter: parent.verticalCenter
            visible: window.step === 7
            primary: true
            text: qsTr("redémarre")
            onClicked: Installer.reboot()
        }
    }
}
