pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiInstall

// nashi-install : installe Nashi OS sur un disque entier depuis la clé
// live. Langue, clavier, fuseau, disque et compte se choisissent étape
// par étape ; rien n'est écrit sur le disque avant « Installer ».
NWindow {
    id: window

    title: qsTr("Installer Nashi OS")
    iconSource: "qrc:/nashi/icons/org.nashi.Install.svg"
    width: 820
    height: 620
    minimumWidth: 600
    minimumHeight: 520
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
        case "user": return qsTr("Création de votre compte…")
        case "boot": return qsTr("Installation du démarrage…")
        case "finish": return qsTr("Finalisation…")
        default: return qsTr("Préparation…")
        }
    }

    function errorText(code) {
        switch (code) {
        case "auth": return qsTr("L’autorisation a été refusée : rien n’a été modifié.")
        case "notlive": return qsTr("L’installation se lance seulement depuis la clé Nashi OS.")
        case "notuefi": return qsTr("Cet ordinateur a démarré en mode BIOS. Nashi OS demande un démarrage UEFI : activez-le dans les réglages du microprogramme, puis redémarrez sur la clé.")
        case "livedisk": return qsTr("Ce disque contient la clé Nashi OS : choisissez-en un autre.")
        case "mounted": return qsTr("Ce disque est en cours d’utilisation : choisissez-en un autre.")
        case "small": return qsTr("Ce disque est trop petit : il faut au moins 20 Go.")
        case "disk": return qsTr("Ce disque n’est plus disponible.")
        case "source":
        case "tools": return qsTr("La clé Nashi OS est incomplète : recréez-la à partir de l’image.")
        default: return qsTr("L’installation n’a pas abouti.")
        }
    }

    onStepChanged: {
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

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: window.contentMargin
        anchors.topMargin: 6
        spacing: 14

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: window.step

            // 0. Langue
            StepPage {
                title: qsTr("Bienvenue dans Nashi OS")
                subtitle: qsTr("Choisissez la langue de l’installation et du système.")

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
            StepPage {
                title: qsTr("Clavier")
                subtitle: qsTr("La disposition de votre clavier, pour l’écran de connexion et votre session.")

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
            StepPage {
                title: qsTr("Fuseau horaire")
                subtitle: qsTr("Recherchez une ville proche de chez vous.")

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
            StepPage {
                title: qsTr("Disque")
                subtitle: qsTr("Nashi OS occupera tout le disque choisi : tout son contenu sera effacé.")

                Repeater {
                    model: Installer.disks

                    delegate: Rectangle {
                        id: diskRow

                        required property var modelData
                        readonly property bool selected: modelData.path === window.disk

                        Layout.fillWidth: true
                        implicitHeight: diskColumn.implicitHeight + 24
                        radius: Theme.radiusMedium
                        color: selected ? Theme.accentSoftColor
                            : diskHover.hovered && modelData.usable ? Theme.surfaceHoverColor : Theme.cardColor
                        border.width: selected ? 2 : 0
                        border.color: Theme.accentColor
                        opacity: modelData.usable ? 1 : Theme.disabledOpacity

                        Accessible.role: Accessible.RadioButton
                        Accessible.name: window.diskLabel(modelData)
                        Accessible.checkable: true
                        Accessible.checked: selected

                        ColumnLayout {
                            id: diskColumn

                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.margins: 16
                            spacing: 2

                            Text {
                                Layout.fillWidth: true
                                textFormat: Text.PlainText
                                text: window.diskLabel(diskRow.modelData)
                                color: Theme.textColor
                                font.pixelSize: 14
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
            StepPage {
                title: qsTr("Votre compte")
                subtitle: qsTr("Il sert à ouvrir la session et à administrer l’ordinateur.")

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 14
                    rowSpacing: 8

                    component FieldLabel: Text {
                        Layout.alignment: Qt.AlignVCenter
                        color: Theme.textColor
                        font.pixelSize: 13
                    }

                    // Message sous un champ : une cellule vide le décale dans
                    // la colonne des champs
                    component Problem: Text {
                        Layout.fillWidth: true
                        Layout.topMargin: -4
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
                    Item { visible: usernameMessage.visible }
                    Problem {
                        id: usernameMessage
                        text: window.username !== "" ? window.usernameProblem : ""
                    }

                    FieldLabel { text: qsTr("Mot de passe") }
                    NTextField {
                        Layout.fillWidth: true
                        echoMode: TextInput.Password
                        text: window.password
                        Accessible.name: qsTr("Mot de passe")
                        onTextEdited: window.password = text
                    }

                    FieldLabel { text: qsTr("Confirmer") }
                    NTextField {
                        Layout.fillWidth: true
                        echoMode: TextInput.Password
                        text: window.confirmation
                        Accessible.name: qsTr("Confirmer le mot de passe")
                        onTextEdited: window.confirmation = text
                    }
                    Item { visible: passwordMessage.visible }
                    Problem {
                        id: passwordMessage
                        text: window.confirmation !== "" && !window.passwordsMatch
                            ? qsTr("Les deux mots de passe sont différents.") : ""
                    }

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
                    Item { visible: hostnameMessage.visible }
                    Problem {
                        id: hostnameMessage
                        text: window.hostname !== "" ? window.hostnameProblem : ""
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: 6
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
            StepPage {
                title: qsTr("Prêt à installer")
                subtitle: qsTr("Vérifiez vos choix. Rien n’a encore été modifié sur l’ordinateur.")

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

            // 6. Installation
            StepPage {
                title: Installer.errorCode !== "" ? qsTr("L’installation s’est arrêtée")
                                                 : qsTr("Installation de Nashi OS")
                subtitle: Installer.errorCode !== ""
                    ? window.errorText(Installer.errorCode)
                    : qsTr("Cela prend quelques minutes. Gardez l’ordinateur branché.")

                Item { Layout.fillHeight: true }

                Text {
                    Layout.fillWidth: true
                    visible: Installer.errorCode === ""
                    text: window.stepLabel(Installer.step)
                    color: Theme.textColor
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                }

                // Barre : la copie occupe l'essentiel du temps
                Rectangle {
                    Layout.fillWidth: true
                    visible: Installer.errorCode === ""
                    implicitHeight: 10
                    radius: 5
                    color: Theme.hairlineColor

                    readonly property real share: {
                        const order = ["check", "partition", "format", "copy", "system", "user", "boot", "finish"]
                        const index = order.indexOf(Installer.step)
                        if (index < 3)
                            return Math.max(0, index) * 0.02
                        if (index === 3)
                            return 0.06 + Installer.progress / 100 * 0.70
                        return 0.76 + (index - 4) * 0.06
                    }

                    Rectangle {
                        width: parent.width * parent.share
                        height: parent.height
                        radius: parent.radius
                        color: Theme.accentColor

                        Behavior on width {
                            NumberAnimation { duration: Theme.motionNormal }
                        }
                    }
                }

                Text {
                    Layout.fillWidth: true
                    visible: Installer.errorCode !== ""
                    textFormat: Text.PlainText
                    text: Installer.errorDetail !== "" ? qsTr("Détail : %1").arg(Installer.errorDetail) : ""
                    color: Theme.mutedTextColor
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }

                Text {
                    Layout.fillWidth: true
                    visible: Installer.errorCode !== "" && Installer.errorCode !== "auth"
                    textFormat: Text.PlainText
                    text: qsTr("Le journal complet est dans %1.").arg(Installer.logPath)
                    color: Theme.mutedTextColor
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }

                Item { Layout.fillHeight: true }
            }

            // 7. Fin
            StepPage {
                title: qsTr("Nashi OS est installé")
                subtitle: qsTr("Redémarrez, puis retirez la clé quand l’écran s’éteint. Vous retrouverez votre compte à l’écran de connexion.")

                Item { Layout.fillHeight: true }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            // Avancement dans les étapes de choix
            Row {
                spacing: 6
                visible: window.step <= window.summaryStep
                Layout.alignment: Qt.AlignVCenter

                Repeater {
                    model: window.summaryStep + 1

                    Rectangle {
                        required property int index

                        width: index === window.step ? 22 : 8
                        height: 8
                        radius: 4
                        color: index === window.step ? Theme.accentColor : Theme.hairlineColor

                        Behavior on width {
                            NumberAnimation { duration: Theme.motionFast }
                        }
                    }
                }
            }

            Item { Layout.fillWidth: true }

            NButton {
                visible: (window.step > 0 && window.step <= window.summaryStep)
                    || (window.step === window.installStep && Installer.errorCode !== "")
                text: qsTr("Retour")
                onClicked: window.step = window.step === window.installStep ? window.summaryStep : window.step - 1
            }

            NButton {
                visible: window.step < window.summaryStep
                primary: true
                enabled: window.canContinue
                text: qsTr("Suivant")
                onClicked: window.step += 1
            }

            NButton {
                visible: window.step === window.summaryStep
                primary: true
                text: qsTr("Installer")
                onClicked: {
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
