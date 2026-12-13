pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiUI
import NashiKit

// Lanceur (maquette Nashi DE 1.3 : #launcher), ouvert par le bouton ◉
// du dock : recherche, « Applications », la grille des apps, puis
// « Session locale » et le bouton Paramètres.
// Les applications sont rangées par catégorie ; une recherche donne une
// seule grille. Clic : lancer ; clic droit : menu (ouvrir, épingler).
Rectangle {
    id: launcherRoot

    signal closeRequested()
    property int maximumHeight: 560
    property var recentApps: []
    property var sections: []
    readonly property bool searching: searchInput.text.trim() !== ""
    // Résultats d'applications branchés seulement pendant une recherche :
    // vider le champ ne recrée pas toute la liste (lag à la réouverture)
    property bool listApps: false

    readonly property string query: searchInput.text.trim()
    readonly property string calculation: searching ? LauncherSearch.calculate(query) : ""
    readonly property var actionResults: searching ? matchActions(query) : []
    // Action à confirmer d'un second clic (déconnexion, extinction…)
    property string pendingAction: ""
    property bool copied: false

    // Actions système et pages des Réglages, trouvées par mots-clés
    readonly property var systemActions: [
        { id: "lock", title: qsTr("Verrouiller l’écran"), subtitle: qsTr("Session"), glyph: "action-lock", keywords: "verrouiller lock ecran", available: PowerControl.canLock },
        { id: "sleep", title: qsTr("Mettre en veille"), subtitle: qsTr("Session"), glyph: "action-suspend", keywords: "veille suspendre sleep suspend", available: PowerControl.canSuspend },
        { id: "hibernate", title: qsTr("Hiberner"), subtitle: qsTr("Session"), glyph: "action-suspend", keywords: "hiberner hibernation hibernate", available: PowerControl.canHibernate },
        { id: "logout", title: qsTr("Se déconnecter"), subtitle: qsTr("Session"), glyph: "action-logout", keywords: "deconnecter deconnexion quitter session logout", available: true, confirm: true },
        { id: "reboot", title: qsTr("Redémarrer"), subtitle: qsTr("Session"), glyph: "action-restart", keywords: "redemarrer reboot restart", available: PowerControl.canReboot, confirm: true },
        { id: "off", title: qsTr("Éteindre"), subtitle: qsTr("Session"), glyph: "shell-power", keywords: "eteindre arreter shutdown poweroff", available: PowerControl.canPowerOff, confirm: true },
        { id: "theme", title: Theme.darkMode ? qsTr("Passer en mode clair") : qsTr("Passer en mode sombre"), subtitle: qsTr("Apparence"), glyph: Theme.darkMode ? "shell-sun" : "shell-moon", keywords: "theme mode sombre clair dark light apparence", available: true },
        { id: "dnd", title: ThemeManager.doNotDisturb ? qsTr("Réactiver les notifications") : qsTr("Ne pas déranger"), subtitle: qsTr("Notifications"), glyph: "shell-bell-off", keywords: "ne pas deranger notifications silence dnd", available: true },
        { id: "desktop", title: qsTr("Afficher le bureau"), subtitle: qsTr("Fenêtres"), glyph: "settings-desktop", keywords: "afficher bureau desktop masquer fenetres", available: true },
        { id: "overview", title: qsTr("Vue d’ensemble"), subtitle: qsTr("Fenêtres et espaces de travail"), glyph: "shell-overview", keywords: "vue ensemble overview espaces travail bureaux fenetres", available: true },
        { id: "settings:appearance", title: qsTr("Apparence"), subtitle: qsTr("Réglages"), glyph: "settings-appearance", keywords: "apparence theme couleurs accent fond ecran wallpaper", available: true },
        { id: "settings:desktop", title: qsTr("Bureau et dock"), subtitle: qsTr("Réglages"), glyph: "settings-desktop", keywords: "bureau dock horloge", available: true },
        { id: "settings:windows", title: qsTr("Fenêtres"), subtitle: qsTr("Réglages"), glyph: "settings-windows", keywords: "fenetres alt tab mosaique effets coin actif", available: true },
        { id: "settings:network", title: qsTr("Réseau"), subtitle: qsTr("Réglages"), glyph: "settings-network", keywords: "reseau wifi internet vpn ethernet", available: true },
        { id: "settings:bluetooth", title: qsTr("Bluetooth"), subtitle: qsTr("Réglages"), glyph: "settings-bluetooth", keywords: "bluetooth appareils casque", available: true },
        { id: "settings:display", title: qsTr("Affichage"), subtitle: qsTr("Réglages"), glyph: "settings-display", keywords: "affichage ecran ecrans resolution echelle luminosite veilleuse", available: true },
        { id: "settings:sound", title: qsTr("Son"), subtitle: qsTr("Réglages"), glyph: "settings-sound", keywords: "son audio volume micro haut parleurs", available: true },
        { id: "settings:printers", title: qsTr("Imprimantes"), subtitle: qsTr("Réglages"), glyph: "settings-printers", keywords: "imprimantes impression printer", available: true },
        { id: "settings:region", title: qsTr("Langue, région et heure"), subtitle: qsTr("Réglages"), glyph: "settings-region", keywords: "langue region heure date fuseau formats", available: true },
        { id: "settings:notifications", title: qsTr("Notifications"), subtitle: qsTr("Réglages"), glyph: "settings-notifications", keywords: "notifications alertes", available: true },
        { id: "settings:power", title: qsTr("Énergie"), subtitle: qsTr("Réglages"), glyph: "settings-power", keywords: "energie batterie veille alimentation capot", available: true },
        { id: "settings:keyboard", title: qsTr("Clavier et souris"), subtitle: qsTr("Réglages"), glyph: "settings-keyboard", keywords: "clavier souris pave tactile touchpad disposition", available: true },
        { id: "settings:shortcuts", title: qsTr("Raccourcis"), subtitle: qsTr("Réglages"), glyph: "settings-keyboard", keywords: "raccourcis clavier shortcuts", available: true },
        { id: "settings:account", title: qsTr("Compte"), subtitle: qsTr("Réglages"), glyph: "settings-account", keywords: "compte utilisateur mot passe", available: true },
        { id: "settings:accessibility", title: qsTr("Accessibilité"), subtitle: qsTr("Réglages"), glyph: "settings-accessibility", keywords: "accessibilite animations transparence", available: true },
        { id: "settings:default-apps", title: qsTr("Applications par défaut"), subtitle: qsTr("Réglages"), glyph: "settings-default-apps", keywords: "applications defaut navigateur courrier", available: true },
        { id: "settings:updates", title: qsTr("Mises à jour"), subtitle: qsTr("Réglages"), glyph: "settings-updates", keywords: "mises jour updates paquets", available: true },
        { id: "settings:about", title: qsTr("À propos"), subtitle: qsTr("Réglages"), glyph: "settings-about", keywords: "propos version systeme", available: true }
    ]

    // Minuscules sans accents : « éteindre » trouve « Eteindre »
    function simplify(text) {
        return text.toLowerCase().normalize("NFD").replace(/[\u0300-\u036f]/g, "")
    }

    // Chaque mot tapé doit commencer un mot du titre ou des mots-clés
    function matchActions(text) {
        const words = simplify(text).split(/\s+/).filter(word => word.length > 0)
        if (words.length === 0 || (words.length === 1 && words[0].length < 2))
            return []
        return systemActions.filter(action => {
            if (!action.available)
                return false
            const haystack = simplify(action.title + " " + action.keywords).split(/[\s’'-]+/)
            return words.every(word => haystack.some(candidate => candidate.startsWith(word)))
        }).slice(0, 5)
    }

    function runAction(action) {
        if (action.confirm && pendingAction !== action.id) {
            pendingAction = action.id
            return
        }
        pendingAction = ""
        closeRequested()
        const id = action.id
        if (id.startsWith("settings:"))
            AppLauncher.openSettings(id.slice(9))
        else if (id === "lock")
            PowerControl.lock()
        else if (id === "sleep")
            PowerControl.suspend()
        else if (id === "hibernate")
            PowerControl.hibernate()
        else if (id === "logout")
            PowerControl.logout()
        else if (id === "reboot")
            PowerControl.reboot()
        else if (id === "off")
            PowerControl.powerOff()
        else if (id === "theme")
            Theme.darkMode ? ThemeManager.setLightMode() : ThemeManager.setDarkMode()
        else if (id === "dnd")
            ThemeManager.doNotDisturb = !ThemeManager.doNotDisturb
        else if (id === "desktop")
            AppLauncher.showDesktop()
        else if (id === "overview")
            AppLauncher.toggleOverview()
    }

    function copyCalculation() {
        // Copie sans espaces de milliers, avec la virgule décimale
        AppLauncher.copyText(calculation.replace(/[\s\u00a0\u202f]/g, ""))
        copied = true
    }

    function activateFirst() {
        if (!searching)
            return
        if (calculation !== "") {
            copyCalculation()
            return
        }
        const tile = appResults.itemAt(0)
        if (tile) {
            tile.launch()
            return
        }
        if (actionResults.length > 0) {
            runAction(actionResults[0])
            return
        }
        if (LauncherSearch.files.length > 0) {
            AppLauncher.openFile(LauncherSearch.files[0].path)
            closeRequested()
        }
    }

    // Les fichiers sont cherchés après une courte pause dans la frappe
    Timer {
        id: fileTimer
        interval: 180
        onTriggered: LauncherSearch.searchFiles(launcherRoot.query)
    }

    component SectionTitle: Text {
        color: Theme.mutedTextColor
        font.pixelSize: 12
        font.weight: Font.DemiBold
        leftPadding: 4
        topPadding: 6
        bottomPadding: 2
    }

    component ResultRow: Rectangle {
        id: row

        property string glyph
        property string title
        property string subtitle

        signal activated()

        height: 46
        radius: Theme.radiusMenuItem
        color: rowMouse.containsMouse ? Theme.surfaceColor : "transparent"
        Accessible.role: Accessible.Button
        Accessible.name: title

        NIcon {
            id: rowIcon

            anchors.verticalCenter: parent.verticalCenter
            x: 12
            source: "qrc:/qt/qml/NashiKit/icons/" + row.glyph + ".svg"
            tint: Theme.accentTextColor
            size: 18
        }

        Column {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: rowIcon.right
            anchors.right: parent.right
            anchors.leftMargin: 12
            anchors.rightMargin: 12

            Text {
                width: parent.width
                textFormat: Text.PlainText
                text: row.title
                color: Theme.textColor
                font.pixelSize: 13
                elide: Text.ElideRight
            }
            Text {
                width: parent.width
                visible: text !== ""
                textFormat: Text.PlainText
                text: row.subtitle
                color: Theme.mutedTextColor
                font.pixelSize: 11
                elide: Text.ElideMiddle
            }
        }

        MouseArea {
            id: rowMouse

            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: row.activated()
        }
    }

    // Application visée par le menu du clic droit
    property string menuAppId: ""

    function showMenu(tile: Item, desktopId: string, x: real, y: real) {
        menuAppId = desktopId
        const point = tile.mapToItem(launcherRoot, x, y)
        appMenu.pinned = FavoritesManager.isFavorite(desktopId)
        appMenu.popup(launcherRoot, point.x, point.y)
    }

    Connections {
        target: AppListModel

        function onDataChanged() {
            launcherRoot.recentApps = AppListModel.recentApplications()
        }

        function onModelReset() {
            launcherRoot.sections = AppListModel.sections()
            launcherRoot.recentApps = AppListModel.recentApplications()
        }
    }

    width: 560
    implicitHeight: column.implicitHeight + 44

    radius: 32
    color: Theme.panelColor

    border.color: Theme.borderColor
    border.width: 1

    // Halo d'accent en haut du panneau : la signature Nashi
    Rectangle {
        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            margins: 1
        }
        height: 170
        radius: launcherRoot.radius - 1

        gradient: Gradient {
            GradientStop { position: 0; color: Theme.withAlpha(Theme.accentColor, Theme.darkMode ? 0.16 : 0.30) }
            GradientStop { position: 1; color: Theme.withAlpha(Theme.accentColor, 0) }
        }
    }

    // Remet la recherche à zéro et donne le focus au champ
    function prepare() {
        appMenu.close()
        recentApps = AppListModel.recentApplications()
        sections = AppListModel.sections()
        browser.contentY = 0
        searchInput.text = ""
        LauncherSearch.searchFiles("")
        results.contentY = 0
        searchInput.forceActiveFocus()
    }

    // Les clics dans le panneau ne le ferment pas
    MouseArea {
        anchors.fill: parent
    }

    ColumnLayout {
        id: column

        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            margins: 22
        }

        spacing: 0

        // ========================================================
        // Recherche
        // ========================================================

        NTextField {
            id: searchInput

            Layout.fillWidth: true
            implicitHeight: 50
            leftPadding: 46
            font.pixelSize: 14
            placeholderText: qsTr("Rechercher une app, un fichier, un calcul…")
            selectByMouse: true

            NIcon {
                anchors.verticalCenter: parent.verticalCenter
                x: 16
                source: "qrc:/qt/qml/NashiKit/icons/action-search.svg"
                tint: searchInput.activeFocus ? Theme.accentTextColor : Theme.mutedTextColor
                size: 18
            }

            onTextChanged: {
                const typed = text.trim() !== ""
                if (typed)
                    AppFilterModel.searchText = text
                launcherRoot.listApps = typed
                launcherRoot.pendingAction = ""
                launcherRoot.copied = false
                fileTimer.restart()
            }

            // Entrée : le premier résultat (calcul, app, action, fichier)
            Keys.onReturnPressed: launcherRoot.activateFirst()
            Keys.onEnterPressed: launcherRoot.activateFirst()
            Keys.onEscapePressed: launcherRoot.closeRequested()
        }

        // ========================================================
        // « Applications »
        // ========================================================

        RowLayout {
            id: heading
            Layout.fillWidth: true
            Layout.topMargin: 18
            Layout.bottomMargin: 12
            spacing: 8

            Rectangle {
                width: 8
                height: 8
                radius: 4
                color: Theme.accentColor
            }

            Text {
                Layout.fillWidth: true

                text: launcherRoot.searching ? qsTr("Résultats") : "Applications"
                color: Theme.textColor
                font.pixelSize: 17
                font.weight: Font.Bold
            }

            Rectangle {
                visible: !launcherRoot.searching
                implicitWidth: countLabel.implicitWidth + 20
                implicitHeight: 22
                radius: 11
                color: Theme.accentSoftColor

                Text {
                    id: countLabel

                    anchors.centerIn: parent
                    text: qsTr("%n app(s)", "", launcherRoot.sections.reduce((n, s) => n + s.apps.length, 0))
                    color: Theme.accentTextColor
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                }
            }
        }

        Flow {
            id: recent

            Layout.fillWidth: true
            Layout.bottomMargin: visible ? 10 : 0
            visible: !launcherRoot.searching && launcherRoot.recentApps.length > 0
            spacing: 6

            Repeater {
                model: launcherRoot.recentApps

                delegate: ShellButton {
                    required property var modelData

                    implicitHeight: 28
                    implicitWidth: Math.min(140, implicitContentWidth + 28)
                    text: modelData.name
                    Accessible.description: qsTr("Application récente")

                    contentItem: Text {
                        text: modelData.name
                        color: Theme.textColor
                        font.pixelSize: 11
                        elide: Text.ElideRight
                        leftPadding: 18
                        rightPadding: 8
                        verticalAlignment: Text.AlignVCenter

                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            x: 6
                            width: 6
                            height: 6
                            radius: 3
                            color: Theme.accentColor
                        }
                    }

                    onClicked: {
                        AppLauncher.launch(modelData.desktopId)
                        launcherRoot.closeRequested()
                    }
                }
            }
        }

        // ========================================================
        // Tuiles (maquette : .tiles, minmax(105px, 1fr))
        // ========================================================

        Item {
            id: apps

            readonly property int columns: Math.max(1, Math.floor((width + 10) / 115))
            readonly property real cellWidth: width / columns
            readonly property int cellHeight: 100
            readonly property real availableHeight: Math.max(38, launcherRoot.maximumHeight
                - searchInput.height - heading.height - footer.height
                - (recent.visible ? recent.height + 10 : 0) - 70)

            Layout.fillWidth: true
            // Hauteur stable pendant la recherche, quatre rangées et demie au plus
            Layout.preferredHeight: Math.min(450, availableHeight)

            // Toutes les applications, par catégorie
            Flickable {
                id: browser

                anchors.fill: parent
                visible: !launcherRoot.searching
                contentWidth: width
                contentHeight: sectionColumn.implicitHeight
                clip: true
                boundsBehavior: Flickable.StopAtBounds

                ScrollBar.vertical: NScrollBar {
                    width: 6
                }

                Column {
                    id: sectionColumn

                    width: browser.width

                    Repeater {
                        model: launcherRoot.sections

                        delegate: Column {
                            id: section

                            required property var modelData

                            width: sectionColumn.width

                            Text {
                                text: section.modelData.name
                                color: Theme.mutedTextColor
                                font.pixelSize: 12
                                font.weight: Font.DemiBold
                                leftPadding: 4
                                topPadding: 4
                                bottomPadding: 8
                            }

                            Grid {
                                columns: apps.columns

                                Repeater {
                                    model: section.modelData.apps

                                    delegate: AppTile {
                                        id: sectionTile

                                        required property var modelData

                                        desktopId: modelData.desktopId
                                        appName: modelData.name
                                        appIcon: modelData.icon
                                        width: apps.cellWidth
                                        height: apps.cellHeight

                                        onLaunched: launcherRoot.closeRequested()
                                        onMenuRequested: (x, y) => launcherRoot.showMenu(sectionTile, desktopId, x, y)
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Résultats de la recherche : calcul, applications, actions, fichiers
            Flickable {
                id: results

                anchors.fill: parent
                visible: launcherRoot.searching
                contentWidth: width
                contentHeight: resultColumn.implicitHeight
                clip: true
                boundsBehavior: Flickable.StopAtBounds

                ScrollBar.vertical: NScrollBar {
                    width: 6
                }

                Column {
                    id: resultColumn

                    width: results.width
                    spacing: 6

                    // Calcul (« 12*3 », « sqrt(2) »…) : clic ou Entrée pour copier
                    Rectangle {
                        width: parent.width - 10
                        height: 64
                        visible: launcherRoot.calculation !== ""
                        radius: Theme.radiusMedium
                        color: calcMouse.containsMouse ? Theme.surfaceHoverColor : Theme.surfaceColor
                        border.width: 1
                        border.color: Theme.accentColor

                        Column {
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.leftMargin: 18
                            anchors.rightMargin: 18
                            spacing: 2

                            Text {
                                width: parent.width
                                text: "= " + launcherRoot.calculation
                                color: Theme.textColor
                                font.pixelSize: 22
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                            }
                            Text {
                                text: launcherRoot.copied ? qsTr("Copié dans le presse-papiers") : qsTr("Entrée pour copier le résultat")
                                color: Theme.mutedTextColor
                                font.pixelSize: 11
                            }
                        }

                        MouseArea {
                            id: calcMouse

                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: launcherRoot.copyCalculation()
                        }
                    }

                    SectionTitle {
                        text: qsTr("Applications")
                        visible: appResults.count > 0
                    }

                    Grid {
                        columns: apps.columns

                        Repeater {
                            id: appResults

                            model: launcherRoot.listApps ? AppFilterModel : null

                            delegate: AppTile {
                                id: resultTile

                                width: apps.cellWidth
                                height: apps.cellHeight

                                onLaunched: launcherRoot.closeRequested()
                                onMenuRequested: (x, y) => launcherRoot.showMenu(resultTile, desktopId, x, y)
                            }
                        }
                    }

                    SectionTitle {
                        text: qsTr("Actions")
                        visible: launcherRoot.actionResults.length > 0
                    }

                    Repeater {
                        model: launcherRoot.actionResults

                        delegate: ResultRow {
                            required property var modelData

                            width: resultColumn.width - 10
                            glyph: modelData.glyph
                            title: launcherRoot.pendingAction === modelData.id
                                ? qsTr("%1 : cliquer de nouveau pour confirmer").arg(modelData.title)
                                : modelData.title
                            subtitle: modelData.subtitle
                            onActivated: launcherRoot.runAction(modelData)
                        }
                    }

                    SectionTitle {
                        text: qsTr("Fichiers")
                        visible: LauncherSearch.files.length > 0 || LauncherSearch.searchingFiles
                    }

                    Repeater {
                        model: LauncherSearch.files

                        delegate: ResultRow {
                            required property var modelData

                            width: resultColumn.width - 10
                            glyph: modelData.isDir ? "place-folder" : "file-text"
                            title: modelData.name
                            subtitle: modelData.folder
                            onActivated: {
                                AppLauncher.openFile(modelData.path)
                                launcherRoot.closeRequested()
                            }
                        }
                    }

                    Text {
                        visible: LauncherSearch.searchingFiles && LauncherSearch.files.length === 0
                        leftPadding: 4
                        text: qsTr("Recherche dans vos fichiers…")
                        color: Theme.mutedTextColor
                        font.pixelSize: 12
                    }
                }
            }

            Text {
                anchors.centerIn: parent

                visible: launcherRoot.searching
                    ? appResults.count === 0 && launcherRoot.calculation === ""
                        && launcherRoot.actionResults.length === 0
                        && LauncherSearch.files.length === 0 && !LauncherSearch.searchingFiles
                    : launcherRoot.sections.length === 0

                text: launcherRoot.searching ? qsTr("Aucun résultat") : qsTr("Aucune application")

                color: Theme.mutedTextColor
                font.pixelSize: 14
            }
        }

        // ========================================================
        // Session et Paramètres (maquette : .row)
        // ========================================================

        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: 12
            implicitHeight: 1
            color: Theme.hairlineColor
        }

        RowLayout {
            id: footer
            Layout.fillWidth: true
            Layout.topMargin: 12
            spacing: 10

            // Session locale : pastille d'état et nom
            Rectangle {
                implicitWidth: sessionRow.implicitWidth + 28
                implicitHeight: 36
                radius: 18
                color: Theme.accentSofterColor

                Row {
                    id: sessionRow

                    anchors.centerIn: parent
                    spacing: 8

                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 8
                        height: 8
                        radius: 4
                        color: Theme.accentColor
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("Session locale")
                        color: Theme.textColor
                        font.pixelSize: 13
                    }
                }
            }

            Item { Layout.fillWidth: true }

            PanelButton {
                text: qsTr("Réglages")

                onClicked: {
                    launcherRoot.closeRequested()
                    AppLauncher.openSettings("")
                }
            }
        }
    }

    NMenu {
        id: appMenu

        property bool pinned: false

        NMenuItem {
            text: qsTr("Ouvrir")
            onTriggered: {
                AppLauncher.launch(launcherRoot.menuAppId)
                launcherRoot.closeRequested()
            }
        }

        NMenuItem {
            text: appMenu.pinned ? qsTr("Retirer du dock") : qsTr("Épingler au dock")
            onTriggered: FavoritesManager.toggleFavorite(launcherRoot.menuAppId)
        }
    }
}
