pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiSettings

NWindow {
    id: window

    title: selectedPage ? qsTr("%1 — Réglages").arg(selectedPage.title) : qsTr("Réglages")
    headerTitle: false
    iconSource: "qrc:/nashi/icons/org.nashi.Settings.svg"
    glyphSource: "qrc:/qt/qml/NashiKit/icons/app-settings.svg"
    width: 1080
    height: 760
    minimumWidth: 620
    minimumHeight: 420
    visible: true

    // Also set by --page for links from the shell.
    // « home » : la liste de tous les réglages
    property string page: "home"
    property var screenController: null
    property bool closeAfterScreenTest: false

    onClosing: event => {
        if (!screenController || (!screenController.busy && !screenController.preview))
            return
        event.accepted = false
        closeAfterScreenTest = true
        if (screenController.preview)
            screenController.revert()
    }

    Connections {
        target: window.screenController
        function onTransactionChanged() {
            if (window.closeAfterScreenTest) {
                if (window.screenController.preview)
                    window.screenController.revert()
                else if (!window.screenController.busy)
                    Qt.callLater(() => window.close())
                return
            }
            if (window.screenController.preview)
                screenConfirmation.open()
            else
                screenConfirmation.close()
        }
    }

    NDialog {
        id: screenConfirmation

        anchors.centerIn: Overlay.overlay
        width: Math.min(420, window.width - 48)
        modal: true
        closePolicy: Popup.NoAutoClose
        title: qsTr("Conserver cette disposition ?")

        contentItem: Text {
            text: qsTr("Rétablissement de l’affichage précédent dans %1 s.").arg(window.screenController?.secondsLeft ?? 0)
            color: Theme.textColor
            font.pixelSize: Theme.scaled(14)
            wrapMode: Text.WordWrap
        }

        standardButtons: Dialog.Ok | Dialog.Cancel
        Component.onCompleted: {
            standardButton(Dialog.Ok).text = qsTr("Conserver")
            standardButton(Dialog.Cancel).text = qsTr("Rétablir")
        }

        onAccepted: window.screenController?.confirm()
        onRejected: window.screenController?.revert()
    }
    readonly property var groups: [
        { title: qsTr("Personnalisation"), pages: [
            { id: "appearance", icon: "appearance", title: qsTr("Apparence"), summary: qsTr("Thème, couleurs, fond d’écran"), view: appearancePage },
            { id: "desktop", icon: "desktop", title: qsTr("Bureau"), summary: qsTr("L’écran de repos et la ligne d’intention"), view: desktopPage },
            { id: "windows", icon: "windows", title: qsTr("Fenêtres"), summary: qsTr("Spatial, Alt+Tab, mosaïque, effets, règles"), view: windowsPage }
        ] },
        { title: qsTr("Connectivité"), pages: [
            { id: "network", icon: "network", title: qsTr("Réseau"), summary: qsTr("Wi-Fi, VPN, DNS et adresses IP"), view: networkPage },
            { id: "bluetooth", icon: "bluetooth", title: qsTr("Bluetooth"), summary: qsTr("Appareils et connexion"), view: bluetoothPage },
            { id: "web", icon: "web", title: qsTr("Web"), summary: qsTr("Moteur de recherche de la ligne"), view: webPage }
        ] },
        { title: qsTr("Matériel"), pages: [
            { id: "display", icon: "display", title: qsTr("Affichage"), summary: qsTr("Résolution, échelle, écrans, luminosité, veilleuse"), view: displayPage },
            { id: "sound", icon: "sound", title: qsTr("Son"), summary: qsTr("Sorties, entrées, micro et volume"), view: soundPage },
            { id: "printers", icon: "printers", title: qsTr("Imprimantes"), summary: qsTr("Imprimante par défaut, file d’impression"), view: printersPage }
        ] },
        { title: qsTr("Système"), pages: [
            { id: "region", icon: "region", title: qsTr("Langue, région et heure"), summary: qsTr("Langue, formats, date, fuseau et synchronisation"), view: regionPage },
            { id: "airi", icon: "airi", title: qsTr("Airi"), summary: qsTr("Souvenirs, rappels, espace de travail"), view: airiPage },
            { id: "notifications", icon: "notifications", title: qsTr("Notifications"), summary: qsTr("Ne pas déranger, alertes"), view: notificationsPage },
            { id: "power", icon: "power", title: qsTr("Énergie"), summary: qsTr("Veille, délais, capot, batterie et profils"), view: powerPage },
            { id: "keyboard", icon: "keyboard", title: qsTr("Clavier et souris"), summary: qsTr("Disposition, vitesse, pavé tactile, gestes"), view: keyboardPage },
            { id: "shortcuts", icon: "keyboard", title: qsTr("Raccourcis"), summary: qsTr("Lanceur, fenêtres, captures"), view: shortcutsPage },
            { id: "account", icon: "account", title: qsTr("Compte"), summary: qsTr("Profil, mot de passe, autres comptes"), view: accountPage },
            { id: "accessibility", icon: "accessibility", title: qsTr("Accessibilité"), summary: qsTr("Confort visuel et animations"), view: accessibilityPage },
            { id: "startup", icon: "power", title: qsTr("Démarrage"), summary: qsTr("Applications au démarrage, écran de connexion"), view: startupPage },
            { id: "default-apps", icon: "default-apps", title: qsTr("Applications par défaut"), summary: qsTr("Navigateur, courrier, documents et médias"), view: defaultAppsPage },
            { id: "memory", icon: "memory", title: qsTr("Mémoire"), summary: qsTr("Ce dont Nashi se souvient : pause, durée, tout oublier"), view: memoryPage },
            { id: "permissions", icon: "permissions", title: qsTr("Permissions"), summary: qsTr("Ce que les autres programmes peuvent demander"), view: permissionsPage },
            { id: "updates", icon: "updates", title: qsTr("Mises à jour"), summary: qsTr("Le système et les logiciels"), view: updatesPage },
            { id: "about", icon: "about", title: qsTr("À propos"), summary: qsTr("Version, informations système"), view: aboutPage }
        ] }
    ]

    readonly property var selectedPage: {
        for (const group of groups) {
            const entry = group.pages.find(candidate => candidate.id === page)
            if (entry)
                return entry
        }
        return null
    }
    readonly property var results: {
        const query = TextFold.fold(search.text.trim())
        return groups.map(group => ({
            title: group.title,
            pages: group.pages.filter(entry =>
                TextFold.fold([entry.title, entry.summary, group.title].join(" ")).includes(query))
        })).filter(group => group.pages.length > 0)
    }

    function navigate(id) {
        search.clear()
        page = id
        flick.contentY = 0
        if (id === "home")
            search.forceActiveFocus()
        else
            contentLayout.forceActiveFocus(Qt.OtherFocusReason)
    }

    // Taper cherche un réglage, où qu'on soit ; Échap revient
    Shortcut { sequences: [StandardKey.Find]; onActivated: search.forceActiveFocus() }
    Shortcut {
        sequence: "Escape"
        enabled: search.text === "" && window.page !== "home" && !search.activeFocus
        onActivated: window.navigate("home")
    }

    Item {
        id: contentLayout

        anchors.fill: parent

        // Une page vient de s'ouvrir : Tab entre dedans, pas dans la barre de
        // la fenêtre
        Keys.onTabPressed: event => {
            const first = window.activeFocusItem === contentLayout && pageLoader.item
                ? pageLoader.item.nextItemInFocusChain(true) : null
            event.accepted = first !== null
            if (first)
                first.forceActiveFocus(Qt.TabFocusReason)
        }

        Flickable {
            id: flick

            anchors.fill: parent
            anchors.topMargin: 24
            contentWidth: width
            contentHeight: column.height + 40
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: NScrollBar {}

            Column {
                id: column

                x: (flick.width - width) / 2
                width: window.pageWidth
                spacing: 0

                // La recherche : invisible tant qu'on n'a rien tapé
                TextInput {
                    id: search

                    width: parent.width
                    height: text !== "" ? implicitHeight + 14 : 0
                    opacity: text !== "" ? 1 : 0
                    focus: window.page === "home"
                    color: Theme.accentColor
                    font.pixelSize: Theme.fontSmall
                    Accessible.name: qsTr("Rechercher un réglage")

                    onTextChanged: flick.contentY = 0
                    onAccepted: {
                        if (text.trim() !== "" && window.results.length > 0)
                            window.navigate(window.results[0].pages[0].id)
                    }
                    Keys.onEscapePressed: {
                        if (text !== "")
                            clear()
                        else
                            window.navigate("home")
                    }
                }

                Loader {
                    id: pageLoader

                    width: parent.width
                    sourceComponent: window.selectedPage && search.text === ""
                        ? window.selectedPage.view : homePage
                    onLoaded: flick.contentY = 0
                }
            }
        }
    }

    Component {
        id: homePage

        ColumnLayout {
            spacing: 0

            PageHeader {
                home: true
                title: qsTr("Réglages")
                subtitle: window.results.length === 0 && !sentences.found ? qsTr("Rien ne correspond à « %1 ».").arg(search.text)
                    : search.text !== "" ? qsTr("Entrée ouvre le premier ; Échap remet tout.")
                    : qsTr("Tape pour chercher. Nashi DE %1.").arg(SystemInfo.nashiVersion)
            }

            ErrorBanner { id: homeError }

            // Ce qu'on change le plus, en phrases ; en cherchant, celles qui
            // répondent, puis les pages
            Sentences {
                id: sentences

                Layout.fillWidth: true
                entries: window.groups.reduce((all, group) => all.concat(group.pages), [])
                filter: search.text
                onAsked: id => window.navigate(id)
                onFailed: message => homeError.show(message)
            }

            Repeater {
                model: search.text.trim() !== "" ? window.results : []

                delegate: ColumnLayout {
                    id: group

                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 0

                    SectionLabel {
                        text: group.modelData.title.toLowerCase()
                    }

                    Repeater {
                        model: group.modelData.pages

                        // Une page : son nom, ce qu'on y règle en pâle
                        delegate: Item {
                            id: entry

                            required property var modelData

                            Layout.fillWidth: true
                            implicitHeight: 46

                            activeFocusOnTab: true
                            Accessible.role: Accessible.Button
                            Accessible.name: modelData.title
                            Accessible.description: modelData.summary
                            Accessible.onPressAction: window.navigate(modelData.id)
                            Keys.onReturnPressed: window.navigate(modelData.id)
                            Keys.onEnterPressed: window.navigate(modelData.id)
                            Keys.onSpacePressed: window.navigate(modelData.id)

                            HoverHandler { id: entryHover; cursorShape: Qt.PointingHandCursor }
                            TapHandler { onTapped: window.navigate(entry.modelData.id) }

                            Rectangle {
                                anchors.fill: parent
                                anchors.leftMargin: -8
                                anchors.rightMargin: -8
                                radius: Theme.radiusSmall
                                color: entryHover.hovered || entry.activeFocus ? Theme.veilColor : "transparent"
                                Behavior on color { ColorAnimation { duration: Theme.motionFast } }
                            }

                            Text {
                                id: name

                                anchors.left: parent.left
                                anchors.verticalCenter: parent.verticalCenter
                                text: entry.modelData.title
                                color: Theme.textColor
                                font.pixelSize: Theme.scaled(17)
                                font.underline: entry.activeFocus
                            }
                            Text {
                                anchors.right: parent.right
                                anchors.left: name.right
                                anchors.leftMargin: 24
                                anchors.baseline: name.baseline
                                horizontalAlignment: Text.AlignRight
                                elide: Text.ElideRight
                                text: entry.modelData.summary
                                color: entryHover.hovered ? Theme.mutedTextColor : Theme.subtleTextColor
                                font.pixelSize: Theme.fontSmall
                            }
                        }
                    }
                }
            }
        }
    }

    Component { id: appearancePage; AppearancePage {} }
    Component { id: soundPage; SoundPage {} }
    Component {
        id: displayPage
        DisplayPage {
            Component.onCompleted: window.screenController = ScreenSettings
        }
    }
    Component { id: powerPage; PowerPage {} }
    Component { id: startupPage; StartupPage {} }
    Component { id: aboutPage; AboutPage {} }
    Component { id: networkPage; NetworkPage {} }
    Component { id: regionPage; RegionPage {} }
    Component { id: defaultAppsPage; DefaultAppsPage {} }
    Component { id: printersPage; PrintersPage {} }
    Component { id: updatesPage; UpdatesPage {} }
    Component { id: bluetoothPage; BluetoothPage {} }
    Component { id: shortcutsPage; ShortcutsPage {} }
    Component { id: accessibilityPage; AccessibilityPage {} }
    Component { id: desktopPage; DesktopPage {} }
    Component { id: windowsPage; WindowsPage {} }
    Component { id: notificationsPage; NotificationsPage {} }
    Component { id: airiPage; AiriPage {} }
    Component { id: webPage; WebPage {} }
    Component { id: memoryPage; MemoryPage {} }
    Component { id: permissionsPage; PermissionsPage {} }
    Component {
        id: keyboardPage
        KeyboardPage { onShortcutsRequested: window.navigate("shortcuts") }
    }
    Component { id: accountPage; AccountPage {} }
}
