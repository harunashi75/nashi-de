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

    Dialog {
        id: screenConfirmation

        anchors.centerIn: Overlay.overlay
        width: Math.min(420, window.width - 48)
        padding: 20
        modal: true
        closePolicy: Popup.NoAutoClose
        title: "Conserver cette disposition ?"

        palette.window: Theme.cardColor
        palette.windowText: Theme.textColor
        palette.button: Theme.surfaceColor
        palette.buttonText: Theme.textColor

        background: Rectangle {
            radius: Theme.radiusMedium
            color: Theme.cardColor
            border.color: Theme.hairlineColor
        }

        header: Label {
            text: screenConfirmation.title
            color: Theme.textColor
            font.pixelSize: 16
            font.weight: Font.DemiBold
            topPadding: 18
            leftPadding: 20
            rightPadding: 20
        }

        contentItem: Text {
            text: "Rétablissement de l’affichage précédent dans "
                + (window.screenController?.secondsLeft ?? 0) + " s."
            color: Theme.textColor
            font.pixelSize: 14
            wrapMode: Text.WordWrap
        }

        footer: DialogButtonBox {
            background: Item {}
            Button {
                text: "Rétablir"
                DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
            }
            Button {
                text: "Conserver"
                highlighted: true
                palette.highlight: Theme.accentColor
                palette.highlightedText: Theme.inkColor
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
            }
        }

        onAccepted: window.screenController?.confirm()
        onRejected: window.screenController?.revert()
    }
    readonly property var groups: [
        { title: "Personnalisation", pages: [
            { id: "appearance", icon: "appearance", title: "Apparence", summary: "Thème et couleur d’accent", view: appearancePage },
            { id: "desktop", icon: "desktop", title: "Bureau et dock", summary: "Horloge, taille du dock", view: desktopPage },
            { id: "wallpaper", icon: "wallpaper", title: "Fond d’écran", summary: "Dégradés, couleurs et images", view: wallpaperPage }
        ] },
        { title: "Connectivité", pages: [
            { id: "network", icon: "network", title: "Réseau", summary: "Wi-Fi, VPN, DNS et adresses IP", view: networkPage },
            { id: "bluetooth", icon: "bluetooth", title: "Bluetooth", summary: "Appareils et connexion", view: bluetoothPage }
        ] },
        { title: "Matériel", pages: [
            { id: "display", icon: "display", title: "Affichage", summary: "Résolution, échelle, écrans, luminosité", view: displayPage },
            { id: "sound", icon: "sound", title: "Son", summary: "Sorties, entrées, micro et volume", view: soundPage },
            { id: "printers", icon: "printers", title: "Imprimantes", summary: "Imprimante par défaut, file d’impression", view: printersPage }
        ] },
        { title: "Système", pages: [
            { id: "region", icon: "region", title: "Langue, région et heure", summary: "Langue, formats, date, fuseau et synchronisation", view: regionPage },
            { id: "notifications", icon: "notifications", title: "Notifications", summary: "Ne pas déranger, alertes", view: notificationsPage },
            { id: "power", icon: "power", title: "Énergie", summary: "Veille, délais, capot, batterie et profils", view: powerPage },
            { id: "keyboard", icon: "keyboard", title: "Clavier et souris", summary: "Disposition, vitesse, pavé tactile", view: keyboardPage },
            { id: "shortcuts", icon: "keyboard", title: "Raccourcis", summary: "Lanceur, fenêtres, volume", view: shortcutsPage },
            { id: "account", icon: "account", title: "Compte", summary: "Session locale, verrouillage", view: accountPage },
            { id: "accessibility", icon: "accessibility", title: "Accessibilité", summary: "Confort visuel et animations", view: accessibilityPage },
            { id: "startup", icon: "power", title: "Démarrage", summary: "Applications et écran de connexion", view: startupPage },
            { id: "default-apps", icon: "default-apps", title: "Applications par défaut", summary: "Navigateur, courrier, documents et médias", view: defaultAppsPage },
            { id: "updates", icon: "updates", title: "Mises à jour", summary: "Dépôts et mises à jour système", view: updatesPage },
            { id: "about", icon: "about", title: "À propos", summary: "Version, informations système", view: aboutPage }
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
                Accessible.name: "Retour aux réglages"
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
                placeholderText: "Rechercher un réglage…"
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

            ScrollBar.vertical: ScrollBar {
                parent: contentLayout.parent
                x: contentLayout.x + flick.x + flick.width + 4
                y: contentLayout.y + flick.y
                height: flick.height
                policy: ScrollBar.AsNeeded
                width: 6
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

            PageHeader { title: "Réglages" }

            Text {
                visible: window.results.length === 0
                text: "Aucun réglage trouvé"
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

                    GridLayout {
                        id: cards

                        Layout.fillWidth: true
                        columns: Math.min(group.modelData.pages.length, Math.max(1, Math.floor((width + 9) / 229)))
                        columnSpacing: 9
                        rowSpacing: 9
                        uniformCellWidths: true

                        Repeater {
                            model: group.modelData.pages

                            delegate: NavItem {
                                required property var modelData
                                required property int index

                                Layout.fillWidth: true
                                Layout.minimumWidth: 0
                                Layout.preferredWidth: 220
                                Layout.column: index % cards.columns
                                Layout.row: Math.floor(index / cards.columns)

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
    Component { id: wallpaperPage; WallpaperPage {} }
    Component { id: networkPage; NetworkPage {} }
    Component { id: regionPage; RegionPage {} }
    Component { id: defaultAppsPage; DefaultAppsPage {} }
    Component { id: printersPage; PrintersPage {} }
    Component { id: updatesPage; UpdatesPage {} }
    Component { id: bluetoothPage; BluetoothPage {} }
    Component { id: shortcutsPage; ShortcutsPage {} }
    Component { id: accessibilityPage; AccessibilityPage {} }
    Component { id: desktopPage; DesktopPage {} }
    Component { id: notificationsPage; NotificationsPage {} }
    Component {
        id: keyboardPage
        KeyboardPage { onShortcutsRequested: window.navigate("shortcuts") }
    }
    Component { id: accountPage; AccountPage {} }
}
