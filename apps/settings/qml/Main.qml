pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiSettings

NWindow {
    id: window

    title: "Nashi Settings"
    iconSource: "qrc:/nashi/icons/org.nashi.Settings.svg"
    glyphSource: "qrc:/qt/qml/NashiKit/icons/app-settings.svg"
    width: 940
    height: 680
    minimumWidth: 620
    minimumHeight: 420
    visible: true

    // Also set by --page for links from the shell.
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
            font.pixelSize: 14
            wrapMode: Text.WordWrap
        }

        standardButtons: Dialog.Ok | Dialog.Cancel
        Component.onCompleted: {
            standardButton(Dialog.Ok).text = qsTr("Conserver")
            standardButton(Dialog.Cancel).text = qsTr(qsTr("Rétablir"))
        }

        onAccepted: window.screenController?.confirm()
        onRejected: window.screenController?.revert()
    }
    readonly property var groups: [
        { title: qsTr("Personnalisation"), pages: [
            { id: "appearance", icon: "appearance", title: qsTr("Apparence"), summary: qsTr("Thème, couleurs, fond d’écran"), view: appearancePage },
            { id: "desktop", icon: "desktop", title: qsTr("Bureau et dock"), summary: qsTr("Accueil, barre « Demande » ou dock"), view: desktopPage },
            { id: "windows", icon: "windows", title: qsTr("Fenêtres"), summary: qsTr("Spatial, Alt+Tab, mosaïque, effets, règles"), view: windowsPage }
        ] },
        { title: qsTr("Connectivité"), pages: [
            { id: "network", icon: "network", title: qsTr("Réseau"), summary: qsTr("Wi-Fi, VPN, DNS et adresses IP"), view: networkPage },
            { id: "bluetooth", icon: "bluetooth", title: qsTr("Bluetooth"), summary: qsTr("Appareils et connexion"), view: bluetoothPage }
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
            { id: "permissions", icon: "permissions", title: qsTr("Permissions"), summary: qsTr("Ce que les autres programmes peuvent demander"), view: permissionsPage },
            { id: "updates", icon: "updates", title: qsTr("Mises à jour"), summary: qsTr("Dépôts et mises à jour système"), view: updatesPage },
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
        const query = normalize(search.text)
        return groups.map(group => ({
            title: group.title,
            pages: group.pages.filter(entry =>
                normalize([entry.title, entry.summary, group.title].join(" ")).includes(query))
        })).filter(group => group.pages.length > 0)
    }

    function normalize(value) {
        return value.trim().toLowerCase().normalize("NFD").replace(/[\u0300-\u036f]/g, "")
    }

    function navigate(id) {
        search.clear()
        page = id
        flick.contentY = 0
        if (id === "home")
            search.forceActiveFocus()
        else
            back.forceActiveFocus(Qt.OtherFocusReason)
    }

    ColumnLayout {
        id: contentLayout

        anchors.fill: parent
        anchors.margins: window.contentMargin
        anchors.topMargin: WindowMetrics.ContentTopMargin
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Button {
                id: back

                visible: !!window.selectedPage && search.text === ""
                implicitWidth: 42
                implicitHeight: 42
                Accessible.name: qsTr("Retour aux réglages")
                icon.source: "qrc:/qt/qml/NashiKit/icons/settings-back.svg"
                icon.color: Theme.textColor
                icon.width: 21
                icon.height: 21
                background: Rectangle {
                    radius: height / 2
                    color: back.hovered ? Theme.surfaceHoverColor : Theme.surfaceColor
                    border.width: back.visualFocus ? 2 : 0
                    border.color: Theme.accentColor
                }
                onClicked: window.navigate("home")
            }

            NTextField {
                id: search

                Layout.fillWidth: true
                implicitHeight: 42
                placeholderText: qsTr("Rechercher un réglage…")
                Accessible.name: placeholderText
                selectByMouse: true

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
        }

        Flickable {
            id: flick

            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: width
            contentHeight: pageLoader.height + 12
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: NScrollBar {
                parent: contentLayout.parent
                x: contentLayout.x + flick.x + flick.width + 4
                y: contentLayout.y + flick.y
                height: flick.height
            }

            Loader {
                id: pageLoader

                y: 4
                width: flick.width
                sourceComponent: window.selectedPage && search.text === ""
                    ? window.selectedPage.view : homePage
                onLoaded: flick.contentY = 0
            }
        }

        Text {
            text: "Nashi DE " + SystemInfo.nashiVersion
            color: Theme.mutedTextColor
            font.pixelSize: 11
        }
    }

    Component {
        id: homePage

        ColumnLayout {
            spacing: 0

            PageHeader { title: qsTr("Réglages") }

            Text {
                visible: window.results.length === 0
                text: qsTr("Aucun réglage trouvé")
                color: Theme.mutedTextColor
                font.pixelSize: 14
            }

            Repeater {
                model: window.results

                delegate: ColumnLayout {
                    id: group

                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 9

                    SectionLabel {
                        Layout.leftMargin: 4
                        text: group.modelData.title
                    }

                    // Tuiles carrées : mêmes colonnes et même taille dans
                    // toutes les catégories, quelle que soit la largeur.
                    Grid {
                        id: cards

                        readonly property int minimumSide: 156
                        readonly property real side: Math.floor((width - (columns - 1) * spacing) / columns)

                        Layout.fillWidth: true
                        Layout.bottomMargin: 8
                        columns: Math.max(1, Math.floor((width + spacing) / (minimumSide + spacing)))
                        spacing: 9

                        Repeater {
                            model: group.modelData.pages

                            delegate: NavItem {
                                required property var modelData

                                width: cards.side
                                height: cards.side
                                text: modelData.title
                                summary: modelData.summary
                                iconSource: "qrc:/qt/qml/NashiKit/icons/settings-" + modelData.icon + ".svg"
                                onClicked: window.navigate(modelData.id)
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
    Component { id: permissionsPage; PermissionsPage {} }
    Component {
        id: keyboardPage
        KeyboardPage { onShortcutsRequested: window.navigate("shortcuts") }
    }
    Component { id: accountPage; AccountPage {} }
}
