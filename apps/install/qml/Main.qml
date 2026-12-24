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

    readonly property InstallChoices answers: InstallChoices {}

    readonly property bool cinema: step >= installStep
    readonly property bool failed: step === installStep && Installer.errorCode !== ""
    readonly property var stepNames: [qsTr("langue"), qsTr("clavier"), qsTr("heure"),
        qsTr("disque"), qsTr("toi"), qsTr("relis"), qsTr("installation")]

    // Ce qu'Airi dit à chaque étape : une phrase, puis une précision
    readonly property string headline: {
        switch (step) {
        case 0: return qsTr("Bonjour. Moi, c’est Airi.")
        case 1: return qsTr("Quel clavier as-tu sous les doigts ?")
        case 2: return qsTr("Tu es où dans le monde ?")
        case 3: return answers.moreChoices ? qsTr("Encore quelques choix.") : qsTr("Où est-ce que je m’installe ?")
        case 4: return answers.fullName.trim() === "" ? qsTr("Et toi, comment tu t’appelles ?")
                                              : qsTr("Enchantée, %1.").arg(answers.fullName.trim().split(" ")[0])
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
        case 3: return answers.moreChoices ? qsTr("Rien d’obligatoire : ce qui est proposé convient presque toujours.")
                     : answers.mode === "free" ? qsTr("Je m’installe dans l’espace libre : le reste du disque n’est pas touché.")
                     : answers.mode === "partition" ? qsTr("Je prends la place de cette partition : elle sera effacée, pas le reste.")
                     : qsTr("Je prends tout le disque choisi : ce qu’il contient sera effacé.")
        case 4: return answers.secretTyping ? qsTr("Je ne regarde pas, promis.")
                                    : qsTr("Ton compte ouvre la session et administre l’ordinateur.")
        case 5: return qsTr("Relis bien. Rien n’a encore été modifié.")
        case 6: return failed ? errorText(Installer.errorCode)
                              : qsTr("Quelques minutes. Garde l’ordinateur branché.")
        default: return qsTr("Redémarre, puis retire la clé quand l’écran s’éteint. On se retrouve à l’écran de connexion.")
        }
    }

    // Une petite joie à chaque étape franchie
    Timer {
        id: cheer
        interval: 900
    }

    readonly property bool canContinue: {
        switch (step) {
        case 0: return Installer.language !== "" && Installer.uefi
        case 1: return answers.layout !== ""
        case 2: return answers.timezone !== ""
        case 3: return !!answers.selectedDisk && answers.selectedDisk.usable
                    && (answers.mode === "disk" || (answers.mode === "free" && answers.selectedDisk.freeUsable)
                        || (answers.mode === "partition" && !!answers.selectedPartition && answers.selectedPartition.usable))
                    && answers.passphraseReady
        case 4: return answers.usernameProblem === "" && answers.hostnameProblem === "" && answers.passwordsMatch
        default: return true
        }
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

    function install() {
        window.step = window.installStep
        Installer.start(answers.request())
    }

    onStepChanged: {
        answers.secretTyping = false
        answers.moreChoices = false
        if (step > 0 && step < installStep)
            cheer.restart()
        if (step === 0)
            languageList.showCurrent()
        else if (step === 1)
            keyboardPage.showCurrent()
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
            window.answers.layout = Installer.layoutForLanguage(Installer.language)
            window.answers.variant = ""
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
            : window.answers.secretTyping ? "activity"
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
                : window.answers.secretTyping ? "sleep"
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

            KeyboardPage {
                id: keyboardPage

                anchors.fill: parent
                visible: window.step === 1
                choices: window.answers
            }

            // 2. Fuseau horaire
            ChoiceList {
                id: timezoneList

                anchors.fill: parent
                visible: window.step === 2

                choices: Installer.timezones
                currentId: window.answers.timezone
                placeholder: qsTr("une ville proche…")
                onChosen: id => window.answers.timezone = id
            }

            DiskPage {
                anchors.fill: parent
                visible: window.step === 3 && !window.answers.moreChoices
                choices: window.answers
            }

            MoreChoicesPage {
                anchors.fill: parent
                visible: window.step === 3 && window.answers.moreChoices
                choices: window.answers
            }

            AccountPage {
                anchors.fill: parent
                visible: window.step === 4
                choices: window.answers
            }

            SummaryPage {
                anchors.fill: parent
                visible: window.step === 5
                choices: window.answers
            }

            ProgressPage {
                anchors.fill: parent
                visible: window.step === window.installStep
                failed: window.failed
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
            text: window.answers.mode === "free" ? qsTr("maintiens pour installer")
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
