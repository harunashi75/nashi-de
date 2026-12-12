pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiInstall

// nashi-install : installe Nashi OS sur un disque entier depuis la clé
// live. Airi accompagne : elle pose une question à la fois (langue,
// clavier, heure, disque, compte), raconte l'installation et fête la fin.
// Rien n'est écrit sur le disque avant d'avoir maintenu « Installer ».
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
    // Elle détourne le regard pendant qu'on tape un mot de passe
    property bool secretTyping: false

    readonly property var stepNames: [qsTr("Langue"), qsTr("Clavier"), qsTr("Heure"),
        qsTr("Disque"), qsTr("Toi"), qsTr("Départ")]

    // Ce qu'Airi dit à chaque étape : une phrase, puis une précision
    readonly property string headline: {
        switch (step) {
        case 0: return qsTr("Salut, moi c’est Airi !")
        case 1: return qsTr("Quel clavier as-tu sous les doigts ?")
        case 2: return qsTr("Tu es où dans le monde ?")
        case 3: return qsTr("Où est-ce que je m’installe ?")
        case 4: return fullName.trim() === "" ? qsTr("Et toi, comment tu t’appelles ?")
                                              : qsTr("Enchantée, %1 !").arg(fullName.trim().split(" ")[0])
        case 5: return qsTr("On y va ?")
        case 6: return failed ? qsTr("Aïe… l’installation s’est arrêtée") : stepLabel(Installer.step)
        default: return qsTr("C’est fait, Nashi OS est installé !")
        }
    }
    readonly property string detail: {
        switch (step) {
        case 0: return qsTr("Je t’accompagne pendant toute l’installation. Dans quelle langue on se parle ?")
        case 1: return qsTr("Ce sera celui de l’écran de connexion et de ta session.")
        case 2: return qsTr("Choisis une ville proche : je réglerai l’heure.")
        case 3: return qsTr("Je prends tout le disque choisi : ce qu’il contient sera effacé.")
        case 4: return secretTyping ? qsTr("Je ne regarde pas, promis.")
                                    : qsTr("Ton compte ouvre la session et administre l’ordinateur.")
        case 5: return qsTr("Relis bien. Rien n’a encore été modifié sur l’ordinateur.")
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
        qsTr("Écris dans la barre « Demande » ce que tu veux : « ouvre le terminal », « accent soleil »…"),
        qsTr("Tape / dans la barre : je connais quelques tours."),
        qsTr("Une clé USB ? Demande-moi « éjecte la clé »."),
        qsTr("Tes notifications, c’est moi qui te les dirai."),
        qsTr("Change la couleur d’accent : le fond d’écran la suit.")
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
    readonly property string usernameProblem: Installer.usernameProblem(username)
    readonly property string hostnameProblem: Installer.hostnameProblem(hostname)
    readonly property bool passwordsMatch: password !== "" && password === confirmation

    readonly property bool canContinue: {
        switch (step) {
        case 0: return Installer.language !== ""
        case 1: return layout !== ""
        case 2: return timezone !== ""
        case 3: return !!selectedDisk && selectedDisk.usable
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
        case "source":
        case "tools": return qsTr("La clé Nashi OS est incomplète : recrée-la à partir de l’image.")
        default: return qsTr("L’installation n’a pas abouti.")
        }
    }

    onStepChanged: {
        secretTyping = false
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

    // Nashi Flow, aux couleurs de l'accent
    NWallpaper {
        anchors.fill: parent
        light: !Theme.darkMode
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: window.contentMargin
        anchors.topMargin: 6
        spacing: 16

        // Le chemin : les étapes passées se rouvrent d'un clic
        Row {
            Layout.alignment: Qt.AlignHCenter
            spacing: 6
            visible: !window.cinema

            Repeater {
                model: window.stepNames

                Rectangle {
                    id: chip

                    required property string modelData
                    required property int index
                    readonly property bool current: index === window.step
                    readonly property bool done: index < window.step

                    width: chipText.implicitWidth + 24
                    height: 30
                    radius: 15
                    color: current ? Theme.accentColor
                        : chipHover.hovered && done ? Theme.surfaceHoverColor : Theme.glassColor
                    border.width: 1
                    border.color: done ? Qt.alpha(Theme.accentColor, 0.6) : Theme.hairlineColor

                    Accessible.role: Accessible.PageTab
                    Accessible.name: modelData

                    Behavior on color { ColorAnimation { duration: Theme.motionFast } }

                    Text {
                        id: chipText

                        anchors.centerIn: parent
                        text: chip.done ? "✓ " + chip.modelData : chip.modelData
                        color: chip.current ? Theme.inkColor : chip.done ? Theme.textColor : Theme.mutedTextColor
                        font.pixelSize: 12
                        font.weight: chip.current ? Font.DemiBold : Font.Normal
                    }

                    HoverHandler {
                        id: chipHover
                        enabled: chip.done
                        cursorShape: Qt.PointingHandCursor
                    }
                    TapHandler {
                        enabled: chip.done
                        onTapped: window.step = chip.index
                    }
                }
            }
        }

        // Les questions : Airi à gauche, la réponse à droite
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !window.cinema
            spacing: 22

            Item {
                Layout.preferredWidth: Math.min(340, window.width * 0.32)
                Layout.fillHeight: true

                Rectangle {
                    id: speech

                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: guide.top
                    anchors.bottomMargin: 14
                    height: speechColumn.implicitHeight + 32
                    radius: Theme.radiusLarge
                    color: Theme.glassColor
                    border.width: 1
                    border.color: Qt.alpha(Theme.accentColor, 0.35)

                    // La pointe de la bulle
                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.verticalCenter: parent.bottom
                        width: 14
                        height: 14
                        rotation: 45
                        color: parent.color
                    }

                    ColumnLayout {
                        id: speechColumn

                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: 16
                        spacing: 8

                        Text {
                            Layout.fillWidth: true
                            textFormat: Text.PlainText
                            text: window.headline
                            color: Theme.textColor
                            font.pixelSize: 21
                            font.weight: Font.Bold
                            font.letterSpacing: -0.5
                            wrapMode: Text.WordWrap
                        }
                        Text {
                            Layout.fillWidth: true
                            textFormat: Text.PlainText
                            text: window.detail
                            color: Theme.mutedTextColor
                            font.pixelSize: 13
                            lineHeight: 1.2
                            wrapMode: Text.WordWrap
                        }
                    }
                }

                NAiri {
                    id: guide

                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    width: Math.min(230, parent.width * 0.8, parent.height * 0.42)
                    animated: !Theme.reduceMotion
                    shy: window.secretTyping
                    mood: cheer.running || window.step === 0 ? "happy"
                        : window.step === 3 ? "thinking" : "listening"
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: Theme.radiusXLarge
                color: Theme.glassColor
                border.width: 1
                border.color: Theme.hairlineColor

                StackLayout {
                    anchors.fill: parent
                    anchors.margins: 18
                    currentIndex: Math.min(window.step, window.summaryStep)

            // 0. Langue
            ColumnLayout {
                spacing: 10

                ChoiceList {
                    id: languageList

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    choices: Installer.languages
                    currentId: Installer.language
                    placeholder: qsTr("Rechercher une langue")
                    onChosen: id => Installer.setLanguage(id)
                }
            }

            // 1. Clavier
            ColumnLayout {
                spacing: 10

                ChoiceList {
                    id: layoutList

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    choices: Installer.layouts
                    currentId: window.layout
                    placeholder: qsTr("Rechercher une disposition")
                    onChosen: id => {
                        window.layout = id
                        window.variant = ""
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Text {
                        text: qsTr("Variante")
                        color: Theme.textColor
                        font.pixelSize: 13
                    }

                    NComboBox {
                        id: variantBox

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
            ColumnLayout {
                spacing: 10

                ChoiceList {
                    id: timezoneList

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    choices: Installer.timezones
                    currentId: window.timezone
                    placeholder: qsTr("Ex. Toronto, Paris")
                    onChosen: id => window.timezone = id
                }
            }

            // 3. Disque
            ColumnLayout {
                spacing: 10

                Repeater {
                    model: Installer.disks

                    delegate: Rectangle {
                        id: diskRow

                        required property var modelData
                        readonly property bool selected: modelData.path === window.disk

                        Layout.fillWidth: true
                        implicitHeight: 74
                        radius: Theme.radiusMedium
                        color: selected ? Theme.accentSoftColor
                            : diskHover.hovered && modelData.usable ? Theme.surfaceHoverColor : Theme.cardColor
                        border.width: selected || activeFocus ? 2 : 0
                        border.color: Theme.accentColor
                        opacity: modelData.usable ? 1 : Theme.disabledOpacity
                        activeFocusOnTab: modelData.usable

                        Accessible.role: Accessible.RadioButton
                        Accessible.name: window.diskLabel(modelData)
                        Accessible.checkable: true
                        Accessible.checked: selected

                        Keys.onSpacePressed: window.disk = modelData.path
                        Keys.onReturnPressed: window.disk = modelData.path

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 18
                            anchors.rightMargin: 18
                            spacing: 14

                            // Le voyant du disque
                            Rectangle {
                                implicitWidth: 22
                                implicitHeight: 22
                                radius: 11
                                color: "transparent"
                                border.width: 2
                                border.color: diskRow.selected ? Theme.accentColor : Theme.mutedTextColor

                                Rectangle {
                                    anchors.centerIn: parent
                                    width: 10
                                    height: 10
                                    radius: 5
                                    color: Theme.accentColor
                                    visible: diskRow.selected
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                Text {
                                    Layout.fillWidth: true
                                    textFormat: Text.PlainText
                                    text: diskRow.modelData.model !== "" ? diskRow.modelData.model : diskRow.modelData.path
                                    color: Theme.textColor
                                    font.pixelSize: 15
                                    font.weight: Font.DemiBold
                                    elide: Text.ElideRight
                                }
                                Text {
                                    Layout.fillWidth: true
                                    textFormat: Text.PlainText
                                    text: {
                                        const entry = diskRow.modelData
                                        const parts = [entry.path]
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
                                    color: Theme.mutedTextColor
                                    font.pixelSize: 12
                                    elide: Text.ElideRight
                                }
                            }

                            Text {
                                text: diskRow.modelData.sizeLabel
                                color: Theme.textColor
                                font.pixelSize: 20
                                font.weight: Font.Light
                            }
                        }

                        HoverHandler { id: diskHover }
                        TapHandler {
                            enabled: diskRow.modelData.usable
                            onTapped: window.disk = diskRow.modelData.path
                        }
                    }
                }

                Text {
                    Layout.fillWidth: true
                    visible: Installer.disks.length === 0
                    text: qsTr("Aucun disque trouvé.")
                    color: Theme.mutedTextColor
                    font.pixelSize: 13
                }

                NButton {
                    text: qsTr("Actualiser")
                    onClicked: Installer.refreshDisks()
                }

                Item { Layout.fillHeight: true }
            }

            // 4. Compte
            ColumnLayout {
                spacing: 6

                component FieldLabel: Text {
                    Layout.topMargin: 6
                    color: Theme.mutedTextColor
                    font.pixelSize: 12
                }
                component Problem: Text {
                    Layout.fillWidth: true
                    visible: text !== ""
                    color: Theme.dangerColor
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }

                FieldLabel { text: qsTr("Nom complet") }
                NTextField {
                    Layout.fillWidth: true
                    text: window.fullName
                    placeholderText: qsTr("Ex. Camille Martin")
                    Accessible.name: qsTr("Nom complet")
                    onTextEdited: {
                        window.fullName = text
                        if (!window.usernameEdited)
                            window.username = Installer.suggestUsername(text)
                        if (!window.hostnameEdited)
                            window.hostname = Installer.suggestHostname(window.username)
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12
                    uniformCellSizes: true

                    ColumnLayout {
                        Layout.alignment: Qt.AlignTop
                        spacing: 6

                        FieldLabel { text: qsTr("Nom d’utilisateur") }
                        NTextField {
                            Layout.fillWidth: true
                            text: window.username
                            Accessible.name: qsTr("Nom d’utilisateur")
                            onTextEdited: {
                                window.username = text
                                window.usernameEdited = true
                                if (!window.hostnameEdited)
                                    window.hostname = Installer.suggestHostname(text)
                            }
                        }
                        Problem { text: window.username !== "" ? window.usernameProblem : "" }
                    }
                    ColumnLayout {
                        Layout.alignment: Qt.AlignTop
                        spacing: 6

                        FieldLabel { text: qsTr("Nom de l’ordinateur") }
                        NTextField {
                            Layout.fillWidth: true
                            text: window.hostname
                            Accessible.name: qsTr("Nom de l’ordinateur")
                            onTextEdited: {
                                window.hostname = text
                                window.hostnameEdited = true
                            }
                        }
                        Problem { text: window.hostname !== "" ? window.hostnameProblem : "" }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12
                    uniformCellSizes: true

                    ColumnLayout {
                        spacing: 6

                        FieldLabel { text: qsTr("Mot de passe") }
                        NTextField {
                            Layout.fillWidth: true
                            echoMode: TextInput.Password
                            text: window.password
                            Accessible.name: qsTr("Mot de passe")
                            onTextEdited: window.password = text
                            onActiveFocusChanged: window.secretTyping = activeFocus
                        }
                    }
                    ColumnLayout {
                        spacing: 6

                        FieldLabel { text: qsTr("Confirmer") }
                        NTextField {
                            Layout.fillWidth: true
                            echoMode: TextInput.Password
                            text: window.confirmation
                            Accessible.name: qsTr("Confirmer le mot de passe")
                            onTextEdited: window.confirmation = text
                            onActiveFocusChanged: window.secretTyping = activeFocus
                        }
                    }
                }
                Problem {
                    text: window.confirmation !== "" && !window.passwordsMatch
                        ? qsTr("Les deux mots de passe sont différents.") : ""
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: 10
                    spacing: 12

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Text {
                            text: qsTr("Ouvrir la session automatiquement")
                            color: Theme.textColor
                            font.pixelSize: 13
                        }
                        Text {
                            Layout.fillWidth: true
                            text: qsTr("Sans mot de passe au démarrage. Le mot de passe reste demandé pour administrer l’ordinateur.")
                            color: Theme.mutedTextColor
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                        }
                    }

                    NSwitch {
                        checked: window.autologin
                        Accessible.name: qsTr("Ouvrir la session automatiquement")
                        onToggled: value => window.autologin = value
                    }
                }

                Item { Layout.fillHeight: true }
            }

            // 5. Résumé
            ColumnLayout {
                spacing: 10

                NCard {
                    Layout.fillWidth: true

                    component SummaryRow: RowLayout {
                        property string name: ""
                        property string value: ""

                        Layout.fillWidth: true
                        spacing: 12

                        Text {
                            Layout.preferredWidth: 150
                            text: parent.name
                            color: Theme.mutedTextColor
                            font.pixelSize: 13
                        }
                        Text {
                            Layout.fillWidth: true
                            textFormat: Text.PlainText
                            text: parent.value
                            color: Theme.textColor
                            font.pixelSize: 13
                            elide: Text.ElideRight
                        }
                    }

                    SummaryRow {
                        name: qsTr("Langue")
                        value: window.label(Installer.languages, Installer.language)
                    }
                    SummaryRow {
                        name: qsTr("Clavier")
                        value: {
                            const layoutName = window.label(Installer.layouts, window.layout)
                            return window.variant === "" ? layoutName
                                : qsTr("%1 · %2").arg(layoutName)
                                    .arg(window.label(Installer.variants(window.layout), window.variant))
                        }
                    }
                    SummaryRow {
                        name: qsTr("Fuseau horaire")
                        value: window.label(Installer.timezones, window.timezone)
                    }
                    SummaryRow {
                        name: qsTr("Compte")
                        value: window.fullName !== ""
                            ? qsTr("%1 (%2)").arg(window.fullName).arg(window.username) : window.username
                    }
                    SummaryRow {
                        name: qsTr("Ordinateur")
                        value: window.hostname
                    }
                    SummaryRow {
                        name: qsTr("Disque")
                        value: window.diskLabel(window.selectedDisk)
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: warning.implicitHeight + 24
                    radius: Theme.radiusMedium
                    color: Qt.alpha(Theme.dangerColor, 0.14)

                    Text {
                        id: warning

                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.margins: 14
                        textFormat: Text.PlainText
                        text: qsTr("Tout le contenu de « %1 » sera effacé définitivement.")
                            .arg(window.diskLabel(window.selectedDisk))
                        color: Theme.textColor
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                        wrapMode: Text.WordWrap
                    }
                }

                Item { Layout.fillHeight: true }
            }
                }
            }
        }

        // L'installation puis la fin : Airi au milieu de son souffle
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: window.cinema
            clip: true

            Item {
                id: stage

                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top
                anchors.bottom: words.top
                width: parent.width

                readonly property real ring: Math.min(width, height)

                AiriEnergy {
                    anchors.centerIn: parent
                    width: stage.ring
                    height: width
                    visible: !window.failed
                    accent: Theme.accentColor
                    NumberAnimation on time {
                        from: 0
                        to: 1
                        duration: 3840
                        loops: Animation.Infinite
                        running: window.cinema && !Theme.reduceMotion
                    }
                    NumberAnimation on turn {
                        from: 0
                        to: 1
                        duration: 8400
                        loops: Animation.Infinite
                        running: window.cinema && !Theme.reduceMotion
                    }
                }

                NAiri {
                    anchors.centerIn: parent
                    width: stage.ring * 0.42
                    animated: !Theme.reduceMotion
                    mood: window.failed ? "error" : window.step > window.installStep ? "happy" : "thinking"
                    trick: window.step > window.installStep ? "party" : ""
                }
            }

            // La fête : des confettis
            Repeater {
                model: window.step > window.installStep && !Theme.reduceMotion ? 60 : 0

                Rectangle {
                    id: confetti

                    required property int index
                    readonly property real start: Math.random()
                    property real fall: 0

                    x: start * parent.width + Math.sin(fall * 9 + index) * 18
                    y: -20 + fall * (parent.height + 20)
                    width: 8
                    height: 12
                    radius: 2
                    rotation: fall * 720 + index * 37
                    color: ["#c5b5ff", "#a8e6c4", "#ffb5c7", "#a9d4ff", "#f6d08b"][index % 5]

                    SequentialAnimation on fall {
                        loops: Animation.Infinite
                        PauseAnimation { duration: (confetti.index * 137) % 2500 }
                        NumberAnimation { from: 0; to: 1; duration: 2400 + (confetti.index * 53) % 1600 }
                    }
                }
            }

            ColumnLayout {
                id: words

                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                width: Math.min(640, parent.width)
                spacing: 8

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    textFormat: Text.PlainText
                    text: window.headline
                    color: Theme.textColor
                    font.pixelSize: 24
                    font.weight: Font.Bold
                    font.letterSpacing: -0.5
                    wrapMode: Text.WordWrap
                }
                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    textFormat: Text.PlainText
                    text: window.detail
                    color: Theme.mutedTextColor
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }

                // Barre : la copie occupe l'essentiel du temps
                RowLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: 6
                    visible: window.step === window.installStep && !window.failed
                    spacing: 12

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 10
                        radius: 5
                        color: Theme.hairlineColor

                        Rectangle {
                            width: parent.width * window.share
                            height: parent.height
                            radius: parent.radius
                            color: Theme.accentColor

                            Behavior on width {
                                NumberAnimation { duration: Theme.motionNormal }
                            }
                        }
                    }
                    Text {
                        text: qsTr("%1 %").arg(Math.round(window.share * 100))
                        color: Theme.textColor
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                    }
                }

                Text {
                    Layout.fillWidth: true
                    Layout.topMargin: 8
                    horizontalAlignment: Text.AlignHCenter
                    visible: window.step === window.installStep && !window.failed
                    textFormat: Text.PlainText
                    text: "💡 " + window.tips[window.tip]
                    color: Theme.accentTextColor
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    visible: window.failed && Installer.errorDetail !== ""
                    textFormat: Text.PlainText
                    text: qsTr("Détail : %1").arg(Installer.errorDetail)
                    color: Theme.mutedTextColor
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    visible: window.failed && Installer.errorCode !== "auth"
                    textFormat: Text.PlainText
                    text: qsTr("Le journal complet est dans %1.").arg(Installer.logPath)
                    color: Theme.mutedTextColor
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            NButton {
                visible: (window.step > 0 && window.step <= window.summaryStep) || window.failed
                text: qsTr("Retour")
                onClicked: window.step = window.failed ? window.summaryStep : window.step - 1
            }

            Item { Layout.fillWidth: true }

            NButton {
                visible: window.step < window.summaryStep
                primary: true
                enabled: window.canContinue
                text: qsTr("Suivant")
                onClicked: window.step += 1
            }

            HoldButton {
                visible: window.step === window.summaryStep
                text: qsTr("Maintiens pour effacer et installer")
                onTriggered: {
                    window.step = window.installStep
                    Installer.start({
                        disk: window.disk,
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
            }

            NButton {
                visible: window.step === 7
                primary: true
                text: qsTr("Redémarrer")
                onClicked: Installer.reboot()
            }
        }
    }
}
