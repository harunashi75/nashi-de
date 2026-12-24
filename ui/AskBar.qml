pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Shapes
import NashiUI
import NashiKit

// Ce qui ne dépend pas du bureau (listes, mots-clés, titres des demandes)
// est dans LineWords (src/linewords.cpp).
//
// Calme, la ligne d'intention : la seule chose toujours à l'écran. Un trait
// fin, la lumière d'Airi, et ce qu'on écrit. Les réponses montent au-dessus
// en simples lignes de texte, que l'on parcourt aux flèches. Nashi Core
// compose les réponses des demandes comprises ; la ligne trouve aussi les
// applications, les réglages, les fichiers et les calculs. « apps » montre
// toutes les applications, « notifications » ce qui attend, « arrière-plan »
// les applications de la zone de notification et leurs menus,
// « presse-papiers » ce qui a été copié.
Item {
    id: launcherRoot

    signal closeRequested()
    // La ligne a été touchée : la fenêtre doit lui donner le clavier
    signal activationRequested()

    // Ce que la fenêtre sait du reste du bureau, pour la lumière d'Airi
    property int unread: 0
    property bool pleased: false
    property bool failed: false
    // L'écart de la ligne au bas de l'écran (le regard d'Airi en a besoin)
    property int bottomOffset: Calme.lineBottom

    readonly property bool menuOpen: false
    readonly property alias barItem: bar
    property int maximumHeight: 560

    Binding {
        target: Calme
        property: "typing"
        value: launcherRoot.searching
    }
    // Des fenêtres sont derrière : la réponse a besoin d'un fond
    property bool overWindows: false
    // Sinon, et tant qu'elle reste courte, du texte nu au-dessus du trait
    // (maquette). Une longue liste passerait sur l'heure : elle garde le fond
    readonly property bool bare: !overWindows && panel.height <= 240
    property var sections: []
    readonly property bool searching: searchInput.text.trim() !== ""
    // Résultats d'applications branchés seulement pendant une recherche :
    // vider le champ ne recrée pas toute la liste (lag à la réouverture)
    property bool listApps: false
    readonly property bool showAllApps: LineWords.listFor(searchInput.text) === "apps"
    readonly property bool panelShown: searching

    readonly property string query: searchInput.text.trim()
    readonly property string calculation: searching && passwordFor === "" ? LauncherSearch.calculate(query) : ""
    // Devant un réglage dans la ligne, seules les pages des Réglages restent
    // (ses lignes remplacent déjà les actions rapides)
    readonly property var actionResults: !searching || forAiri || listRows.length > 0 ? []
        : intent && intent.kind.startsWith("panel.")
            ? LineWords.matchActions(query, systemActions).filter(action => action.id.startsWith("settings:"))
            : LineWords.matchActions(query, systemActions)
    // Action à confirmer d'une seconde validation (déconnexion, extinction…)
    property string pendingAction: ""
    property bool copied: false
    // Demande comprise (« volume 30 », « cpu », « page 3 »…), ou null
    // (« annule » répond non à une question d'Airi, il ne défait rien)
    readonly property var intent: {
        const parsed = searching && passwordFor === "" ? IntentEngine.parse(query) : null
        return parsed && parsed.kind === "undo" && AiriRemote.awaiting ? null : parsed
    }
    // Ce que la ligne ne sait pas faire elle-même mais qu'Airi comprend,
    // ou la réponse à une question d'Airi
    readonly property bool forAiri: searching && passwordFor === "" && listRows.length === 0 && intent === null
        && calculation === "" && (AiriRemote.awaiting || IntentEngine.understands(query))
    // Les réponses du haut, une ligne chacune : glyph, title, subtitle, run(), confirm
    readonly property var intentRows: listRows.length > 0 ? listRows
        : intent ? notificationRows().concat(buildIntentRows())
        : forAiri ? [row("action-run", airiTitle(query), "Airi", () => AiriRemote.ask(query))]
        : searching && calculation === "" && passwordFor === "" ? suggestionRows(false) : []
    // Proposer de chercher sur le web : tout en bas, après les fichiers
    readonly property var offerRows: searching && intent === null && !forAiri && calculation === ""
        && listRows.length === 0 && passwordFor === "" ? suggestionRows(true) : []
    // « extrais icones » cherche « icones » dans les fichiers
    readonly property string fileQuery: intent && intent.kind === "extract" ? intent.value : query
    // Pour « extrais », les archives sont dans les réponses, pas dans la liste
    readonly property var fileResults: !searching || passwordFor !== "" || listRows.length > 0
        || (intent && intent.kind === "extract") ? [] : LauncherSearch.files

    // Réponse choisie au clavier, dans l'ordre affiché : demande, calcul,
    // applications, actions, fichiers
    property int selected: 0
    readonly property int intentCount: intentRows.length
    readonly property int topCount: intentCount + (calculation !== "" ? 1 : 0)
    readonly property int appCount: searching && listRows.length === 0 && passwordFor === "" ? appResults.count : 0
    readonly property int resultCount: topCount + appCount + actionResults.length + fileResults.length + offerRows.length

    // ============================================================
    // Les listes de la ligne : notifications, arrière-plan,
    // presse-papiers, et le menu d'une application en arrière-plan
    // ============================================================

    // Notifications non lues (NotificationManager.notifications), données
    // par la fenêtre ; la ligne n'en dépend pas directement
    property var notifications: []
    // Le menu ouvert d'une application en arrière-plan
    property bool trayMenu: false

    readonly property string listName: {
        if (!searching)
            return ""
        if (trayMenu)
            return "menu"
        const list = LineWords.listFor(query)
        return list === "apps" ? "" : list
    }
    readonly property var listRows: listName === "tray" ? trayRows()
        : listName === "menu" ? menuRows()
        : listName === "clipboard" ? clipboardRows() : []

    function notificationRows() {
        if (!intent || intent.kind !== "panel.notifications")
            return []
        const rows = notifications.slice().reverse().slice(0, 6).map(n => Object.assign(
            row("shell-bell", n.summary || n.appName, n.appName, () => {
                const actions = n.actions ?? []
                if (actions.indexOf("default") % 2 === 0)
                    NotificationManager.invokeAction(n.id, "default")
                else
                    NotificationManager.markAsRead(n.id)
                closeRequested()
            }), { keep: false }))
        if (rows.length > 0)
            rows.push(row("shell-bell-off", qsTr("Tout marquer comme lu"), "", () => {
                NotificationManager.markAllAsRead()
                closeRequested()
            }))
        return rows
    }

    function trayRows() {
        const items = TrayService.items
        if (items.length === 0)
            return [row("shell-settings", qsTr("Rien ne tourne en arrière-plan"), "", () => closeRequested())]
        return items.map(item => Object.assign(row("shell-settings", item.title || item.id,
            item.isMenu ? qsTr("menu") : qsTr("ouvrir"), () => {
                const point = Qt.point(launcherRoot.width / 2, launcherRoot.height)
                if (item.isMenu) {
                    TrayService.openMenu(item.id, point)
                    trayMenu = true
                } else {
                    TrayService.activate(item.id, point)
                    closeRequested()
                }
            }), { extra: qsTr("quitter"), runExtra: () => TrayService.quit(item.id) }))
    }

    // Pas de « Quitter » reconnu : le menu de l'application, à choisir à la main
    Connections {
        target: TrayService

        function onQuitMissing(itemId) {
            if (launcherRoot.listName !== "tray")
                return
            TrayService.openMenu(itemId, Qt.point(launcherRoot.width / 2, launcherRoot.height))
            launcherRoot.trayMenu = true
        }
    }

    function menuRows() {
        const rows = []
        if (TrayService.menuHasParent)
            rows.push(row("action-run", "←  " + qsTr("Retour"), "", () => TrayService.menuBack()))
        TrayService.menu.forEach(entry => {
            if (entry.separator || !entry.enabled || entry.label === "")
                return
            rows.push(Object.assign(row("action-run", entry.label, entry.submenu ? "›" : "", () => {
                TrayService.selectMenuEntry(entry.id, entry.submenu, 0)
                if (!entry.submenu) {
                    trayMenu = false
                    closeRequested()
                }
            }), { active: entry.toggle !== "" && entry.checked }))
        })
        return rows
    }

    function clipboardRows() {
        const entries = ClipboardHistory.entries
        if (entries.length === 0)
            return [row("action-run", qsTr("Rien n’a été copié"), "", () => closeRequested())]
        return entries.slice(0, 8).map(entry => row("action-run", entry.preview, qsTr("recopier"), () => {
            ClipboardHistory.restore(entry.id)
            closeRequested()
        }))
    }

    // ============================================================
    // Mot de passe d'un Wi-Fi : la ligne le demande elle-même
    // ============================================================

    property string passwordFor: ""

    function askPassword(ssid) {
        passwordFor = ssid
        searchInput.text = ""
        searchInput.forceActiveFocus()
    }

    // Actions système et pages des Réglages, trouvées par mots-clés
    readonly property var systemActions: [
        { id: "lock", title: qsTr("Verrouiller l’écran"), subtitle: qsTr("Session"), glyph: "action-lock", keywords: "verrouiller lock ecran", available: PowerControl.canLock },
        { id: "sleep", title: qsTr("Mettre en veille"), subtitle: qsTr("Session"), glyph: "action-suspend", keywords: "veille suspendre sleep suspend", available: PowerControl.canSuspend },
        { id: "hibernate", title: qsTr("Hiberner"), subtitle: qsTr("Session"), glyph: "action-suspend", keywords: "hiberner hibernation hibernate", available: PowerControl.canHibernate },
        { id: "logout", title: qsTr("Se déconnecter"), subtitle: qsTr("Session"), glyph: "action-logout", keywords: "deconnecter deconnexion quitter session logout", available: true, confirm: true },
        { id: "reboot", title: qsTr("Redémarrer"), subtitle: qsTr("Session"), glyph: "action-restart", keywords: "redemarrer reboot restart", available: PowerControl.canReboot, confirm: true },
        { id: "off", title: qsTr("Éteindre"), subtitle: qsTr("Session"), glyph: "shell-power", keywords: "eteindre arreter shutdown poweroff", available: PowerControl.canPowerOff, confirm: true },
        { id: "theme", title: Theme.darkMode ? qsTr("Passer en mode clair") : qsTr("Passer en mode sombre"), subtitle: qsTr("Apparence"), glyph: Theme.darkMode ? "shell-sun" : "shell-moon", keywords: "theme mode sombre clair dark light apparence", available: true },
        { id: "dnd", title: ThemeManager.doNotDisturb ? qsTr("Désactiver le mode calme") : qsTr("Activer le mode calme"), subtitle: qsTr("Notifications"), glyph: "shell-bell-off", keywords: "calme ne pas deranger notifications silence dnd calm", available: true },
        { id: "bluetooth", title: BluetoothControl.bluetoothEnabled ? qsTr("Désactiver le Bluetooth") : qsTr("Activer le Bluetooth"), subtitle: qsTr("Réglages rapides"), glyph: BluetoothControl.bluetoothEnabled ? "shell-bluetooth" : "shell-bluetooth-off", keywords: "bluetooth casque appareils", available: BluetoothControl.bluetoothAvailable },
        { id: "desktop", title: qsTr("Revenir au repos"), subtitle: qsTr("Fenêtres"), glyph: "settings-desktop", keywords: "repos afficher bureau desktop masquer fenetres", available: true },
        { id: "nightlight", title: qsTr("Lumière nuit"), subtitle: qsTr("Affichage"), glyph: "shell-moon", keywords: "lumiere nuit veilleuse night light", available: NightLightSettings.available },
        { id: "tray", title: qsTr("En arrière-plan"), subtitle: qsTr("Applications"), glyph: "shell-settings", keywords: "arriere plan background tray zone notification discord steam", available: true },
        { id: "clipboard", title: qsTr("Presse-papiers"), subtitle: qsTr("Ce qui a été copié"), glyph: "action-run", keywords: "presse papiers clipboard copie copier coller", available: true },
        { id: "settings:appearance", title: qsTr("Apparence"), subtitle: qsTr("Réglages"), glyph: "settings-appearance", keywords: "apparence theme couleurs accent", available: true },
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

    // Ce qu'Entrée va faire, dit avec les mots de la ligne
    function airiTitle(text) {
        const titles = IntentEngine.requests(text).map(request => LineWords.describe(request.kind, request.value))
        return titles.length > 0 && titles.every(title => title !== "") ? titles.join(" · ") : text
    }

    function runAction(action) {
        if (action.confirm && pendingAction !== action.id) {
            pendingAction = action.id
            return
        }
        pendingAction = ""
        const id = action.id
        // Une liste de la ligne : elle remplace le texte
        if (id === "tray" || id === "clipboard") {
            prepare(id === "tray" ? qsTr("arrière-plan") : qsTr("presse-papiers"))
            return
        }
        closeRequested()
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
        else if (id === "bluetooth")
            BluetoothControl.toggleBluetooth()
        else if (id === "desktop")
            AppLauncher.showDesktop()
        else if (id === "nightlight")
            NightLightSettings.setNow(!NightLightSettings.active)
    }

    function row(glyph, title, subtitle, run, confirm) {
        return { glyph: glyph, title: title, subtitle: subtitle, run: run, confirm: confirm === true }
    }

    // Une réponse de Nashi Core : « active » et « swatch » pour les réglages
    function coreRow(answer) {
        return Object.assign(row(answer.glyph, answer.title, answer.subtitle, () => runCoreAnswer(answer), answer.confirm),
            { active: answer.active === true, swatch: answer.swatch ?? "" })
    }

    // Les réponses de la demande comprise : Nashi Core les compose (une ligne
    // pour une valeur à régler, plusieurs pour un agenda ou des réseaux) et
    // exécute celle qu'on choisit
    function buildIntentRows() {
        // Relu quand une donnée de la réponse change
        const revision = NashiCore.revision
        return NashiCore.answers(intent.kind, String(intent.value ?? "")).map(coreRow)
    }

    // Les lignes que Nashi Core propose pour un texte qui n'est pas une demande
    // (« youtube » : ouvrir le site ; en bas : le chercher sur le web)
    function suggestionRows(last) {
        const revision = NashiCore.revision
        return NashiCore.suggestions(query, last).map(coreRow)
    }

    function runCoreAnswer(answer) {
        const ui = answer.ui ?? ""
        // Une autre réponse dans la ligne : la demande remplace le texte
        if (ui.startsWith("ask:")) {
            prepare(ui.slice(4))
            return
        }
        // Un réglage : son contrôle éphémère apparaît au milieu de l'écran
        if (ui.startsWith("control:")) {
            closeRequested()
            NashiCore.showControl(ui.slice(8))
            return
        }
        // Le journal de confiance : son écran s'ouvre
        if (ui.startsWith("journal:")) {
            closeRequested()
            NashiCore.request("journal.show", ui.slice(8))
            return
        }
        // Un Wi-Fi protégé : la ligne demande le mot de passe
        if (ui.startsWith("password:")) {
            askPassword(ui.slice(9))
            return
        }
        // Un réglage change sur place : la ligne reste ouverte
        if (!answer.keep)
            closeRequested()
        if (ui.startsWith("settings:"))
            AppLauncher.openSettings(ui.slice(9))
        else if (answer.kind !== "")
            NashiCore.request(answer.kind, answer.value, answer.confirm)
    }

    function runIntentRow(index) {
        const chosen = intentRows[index]
        if (!chosen)
            return
        if (chosen.confirm && pendingAction !== "intent:" + index) {
            pendingAction = "intent:" + index
            return
        }
        pendingAction = ""
        chosen.run()
    }

    // Ce que la demande doit aller chercher avant de répondre
    onIntentChanged: {
        if (!intent)
            return
        NashiCore.prepare(intent.kind, String(intent.value ?? ""))
    }

    Connections {
        target: AiriRemote

        // Une question : le prochain texte tapé remplace la demande
        function onChanged() {
            if (AiriRemote.awaiting)
                searchInput.selectAll()
        }

        function onOpened() {
            launcherRoot.closeRequested()
        }
    }


    function copyCalculation() {
        // Copie sans espaces de milliers, avec la virgule décimale
        AppLauncher.copyText(calculation.replace(/[\s\u00a0\u202f]/g, ""))
        copied = true
    }

    function activate(index) {
        if (passwordFor !== "") {
            if (query !== "") {
                WifiNetworks.connectTo(passwordFor, searchInput.text)
                passwordFor = ""
                closeRequested()
            }
            return
        }
        if (!searching || showAllApps || index < 0)
            return
        if (index < intentCount) {
            runIntentRow(index)
            return
        }
        if (index < topCount) {
            copyCalculation()
            return
        }
        let at = index - topCount
        if (at < appCount) {
            appResults.itemAt(at).launch()
            return
        }
        at -= appCount
        if (at < actionResults.length) {
            runAction(actionResults[at])
            return
        }
        at -= actionResults.length
        if (at < fileResults.length) {
            AppLauncher.openFile(fileResults[at].path)
            closeRequested()
            return
        }
        at -= fileResults.length
        if (at < offerRows.length)
            offerRows[at].run()
    }

    function move(step) {
        if (resultCount > 0)
            selected = (selected + step + resultCount) % resultCount
        pendingAction = ""
    }

    // Garde la réponse choisie visible
    function reveal(item) {
        const top = item.mapToItem(results.contentItem, 0, 0).y
        if (top < results.contentY)
            results.contentY = top
        else if (top + item.height > results.contentY + results.height)
            results.contentY = top + item.height - results.height
    }

    // Les fichiers sont cherchés après une courte pause dans la frappe
    Timer {
        id: fileTimer
        interval: 180
        onTriggered: LauncherSearch.searchFiles(launcherRoot.fileQuery)
    }

    // Une réponse : du texte, rien d'autre. La ligne choisie est à l'encre,
    // les autres en retrait
    component ResultRow: Item {
        id: row

        property string title
        property string subtitle
        property bool current: false
        // Le choix en cours d'un réglage, et la couleur d'accent montrée
        property bool active: false
        property string swatch
        // Un second mot, cliquable à part : « quitter »
        property string extra

        signal activated()
        signal extraActivated()

        height: 36
        Accessible.role: Accessible.Button
        Accessible.name: title
        Accessible.focused: current
        Accessible.onPressAction: row.activated()

        onCurrentChanged: if (current) launcherRoot.reveal(row)

        Rectangle {
            id: swatchDot
            anchors.verticalCenter: parent.verticalCenter
            x: 2
            visible: row.swatch !== ""
            width: visible ? 9 : 0
            height: 9
            radius: 4.5
            color: Theme.accents[row.swatch] ?? "transparent"
        }
        Text {
            anchors {
                left: swatchDot.right
                right: detail.left
                leftMargin: row.swatch !== "" ? 10 : 0
                rightMargin: 16
                verticalCenter: parent.verticalCenter
            }
            textFormat: Text.PlainText
            elide: Text.ElideRight
            text: row.title
            color: row.current || rowMouse.containsMouse ? Calme.ink : Calme.soft
            font { family: Calme.font; pixelSize: 16 }
            Behavior on color { ColorAnimation { duration: Calme.fast } }
        }
        Text {
            id: detail
            anchors {
                right: extraWord.left
                rightMargin: row.extra !== "" ? 20 : 0
                verticalCenter: parent.verticalCenter
            }
            width: Math.min(implicitWidth, row.width * 0.4)
            textFormat: Text.PlainText
            elide: Text.ElideMiddle
            text: row.active ? "✓  " + row.subtitle : row.subtitle
            // Sans fond, l'Aura est derrière : le gris pâle s'y perdrait
            color: row.active ? Calme.light : launcherRoot.bare ? Calme.soft : Calme.faint
            font { family: Calme.font; pixelSize: 13 }
        }

        MouseArea {
            id: rowMouse

            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: row.activated()
        }

        Text {
            id: extraWord
            anchors { right: parent.right; verticalCenter: parent.verticalCenter }
            width: row.extra !== "" ? implicitWidth : 0
            textFormat: Text.PlainText
            text: row.extra
            color: extraMouse.containsMouse ? Calme.ink : Calme.faint
            font { family: Calme.font; pixelSize: 13 }
            Accessible.role: Accessible.Button
            Accessible.name: row.extra + " " + row.title
            Accessible.onPressAction: row.extraActivated()

            MouseArea {
                id: extraMouse

                anchors { fill: parent; margins: -8 }
                enabled: row.extra !== ""
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: row.extraActivated()
            }
        }
    }

    Connections {
        target: AppListModel

        function onModelReset() {
            launcherRoot.sections = AppListModel.sections()
        }
    }

    width: 640
    implicitHeight: bar.height + (panelShown ? panel.height + 16 : 0)

    // Plus rien de demandé
    function reset() {
        searchInput.text = ""
        pendingAction = ""
        passwordFor = ""
        if (trayMenu) {
            trayMenu = false
            TrayService.closeMenu()
        }
    }

    function type(text) {
        searchInput.insert(searchInput.length, text)
    }

    // Remet la ligne à zéro, ou la remplit, et lui donne le clavier
    function prepare(text) {
        AiriRemote.clear()
        NightLightSettings.refresh()
        sections = AppListModel.sections()
        passwordFor = ""
        trayMenu = false
        searchInput.text = ""
        searchInput.text = text ?? ""
        LauncherSearch.searchFiles(launcherRoot.fileQuery)
        selected = 0
        results.contentY = 0
        searchInput.forceActiveFocus()
    }

    // ============================================================
    // Des exemples, pour découvrir ce qu'on peut demander
    // ============================================================

    // Chacun doit être compris dans les deux langues (tst_intents les relit
    // dans les traductions, grâce à « suggestion »)
    readonly property var examples: [
        qsTr("volume 30", "suggestion"),
        qsTr("note : acheter du café", "suggestion"),
        qsTr("12 × 4,5", "suggestion"),
        qsTr("qu’est-ce que je faisais hier", "suggestion"),
        qsTr("capture", "suggestion"),
        qsTr("ajoute un rendez-vous demain à 14h dentiste", "suggestion"),
        qsTr("la machine", "suggestion"),
        qsTr("presse-papiers", "suggestion"),
        qsTr("passe en mode sombre", "suggestion"),
        qsTr("cherche des recettes sur le web", "suggestion"),
        qsTr("apps", "suggestion")
    ]
    property int example: 0
    // Au repos, ou quand la ligne a le clavier. Pas pendant qu'on travaille
    // dans une autre fenêtre : rien ne doit bouger au coin de l'œil
    readonly property bool hinting: !searching && searchInput.text === "" && passwordFor === ""
        && (searchInput.activeFocus || !overWindows)

    function nextExample() {
        example = (example + 1) % examples.length
    }

    // ============================================================
    // La ligne
    // ============================================================

    Item {
        id: bar

        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom }
        width: Math.min(Calme.lineWidth, parent.width)
        height: 46

        HoverHandler {
            id: barHover
            cursorShape: Qt.IBeamCursor
        }
        TapHandler {
            onPressedChanged: {
                if (pressed) {
                    launcherRoot.activationRequested()
                    searchInput.forceActiveFocus()
                }
            }
        }

        // Le trait
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 1
            color: searchInput.activeFocus || barHover.hovered ? Calme.soft : Calme.line
            Behavior on color { ColorAnimation { duration: Calme.normal } }
        }

        // Airi : une petite lumière à deux yeux (Calme Horizon). Elle flotte,
        // cligne, suit le pointeur et regarde la ligne quand on écrit ; elle
        // grossit à l'écoute, se réchauffe quand quelque chose attend, s'éteint
        // un instant quand une demande échoue
        Item {
            id: airi

            readonly property bool warmNow: launcherRoot.unread > 0
            readonly property color tone: warmNow ? Calme.warm : Calme.light
            // Regard, de -2 à 2 px : le pointeur (sur la ligne, ou sur le fond du
            // bureau), la ligne quand on écrit
            // Le centre d'Airi sur l'écran : la ligne est centrée, à lineBottom du bas
            readonly property point screenCenter: Qt.point(
                (Screen.width - bar.width) / 2 + x + width / 2,
                Screen.height - launcherRoot.bottomOffset - bar.height / 2)
            readonly property real lookX: launcherRoot.searching ? 2
                : barHover.hovered ? clampLook(barHover.point.position.x - (x + width / 2))
                : Calme.pointerKnown ? clampLook(Calme.pointer.x - screenCenter.x) : 0
            readonly property real lookY: launcherRoot.searching ? 1
                : barHover.hovered ? clampLook(barHover.point.position.y - (y + height / 2))
                : Calme.pointerKnown ? clampLook(Calme.pointer.y - screenCenter.y) : 0
            function clampLook(d) { return Math.max(-2, Math.min(2, d / 120)) }
            property bool blinking: false
            // La dérive, de 1 à -2 px et retour en 5,5 s. Un minuteur et non une
            // animation : elle ne finit jamais, et redessinerait la barre à la
            // cadence de l'écran (144 fois par seconde) pour moins de 2 px/s
            property real driftTime: 0
            readonly property real drift: -0.5 + 1.5 * Math.cos(driftTime * 2 * Math.PI / 5500)

            anchors.verticalCenter: parent.verticalCenter
            anchors.verticalCenterOffset: -3 + drift
            x: -2
            width: 20
            height: 20
            scale: launcherRoot.searching ? 1.6 : launcherRoot.pleased ? 1.4 : 1
            opacity: launcherRoot.failed ? 0.15 : 1
            Behavior on scale { NumberAnimation { duration: Calme.normal; easing.type: Easing.OutCubic } }
            Behavior on opacity { NumberAnimation { duration: Calme.normal } }

            Accessible.role: Accessible.Indicator
            Accessible.name: launcherRoot.unread > 0
                ? qsTr("Airi : %n notification(s) en attente", "", launcherRoot.unread) : qsTr("Airi")

            Timer {
                interval: 80
                running: !Theme.reduceMotion && launcherRoot.visible
                repeat: true
                onTriggered: airi.driftTime = (airi.driftTime + interval) % 5500
            }
            Timer {
                interval: 4300
                running: !Theme.reduceMotion && launcherRoot.visible
                repeat: true
                onTriggered: {
                    airi.blinking = true
                    unblink.restart()
                }
            }
            Timer {
                id: unblink
                interval: 140
                onTriggered: airi.blinking = false
            }

            // Le halo : une lueur qui s'estompe (le box-shadow flou de la maquette)
            Shape {
                id: halo

                readonly property real reach: 30
                anchors.centerIn: parent
                width: reach * 2
                height: reach * 2
                preferredRendererType: Shape.CurveRenderer
                z: -1

                ShapePath {
                    strokeWidth: -1
                    fillGradient: RadialGradient {
                        centerX: halo.reach
                        centerY: halo.reach
                        centerRadius: halo.reach
                        focalX: halo.reach
                        focalY: halo.reach
                        GradientStop { position: 0; color: Qt.alpha(airi.tone, airi.warmNow ? 0.7 : 0.55) }
                        GradientStop { position: 0.34; color: Qt.alpha(airi.tone, airi.warmNow ? 0.55 : 0.4) }
                        GradientStop { position: 0.62; color: Qt.alpha(airi.tone, airi.warmNow ? 0.2 : 0.12) }
                        GradientStop { position: 1; color: Qt.alpha(airi.tone, 0) }
                    }
                    PathAngleArc {
                        centerX: halo.reach
                        centerY: halo.reach
                        radiusX: halo.reach
                        radiusY: halo.reach
                        sweepAngle: 360
                    }
                }
            }

            Rectangle {
                anchors.fill: parent
                radius: 10
                gradient: Gradient {
                    GradientStop { position: 0; color: Qt.tint(airi.tone, Qt.rgba(1, 1, 1, 0.85)) }
                    GradientStop { position: 0.5; color: airi.warmNow ? "#f6dcba" : Qt.tint(airi.tone, Qt.rgba(1, 1, 1, 0.4)) }
                    GradientStop { position: 1; color: airi.tone }
                }
            }

            Repeater {
                model: 2

                Rectangle {
                    required property int index

                    x: (index === 0 ? 6 : 11.5) + airi.lookX
                    y: 6 + airi.lookY + (airi.blinking ? 2 : 0)
                    width: 2.5
                    height: airi.blinking ? 1.5 : 6
                    radius: 1.25
                    color: "#1b1630"
                    Behavior on x { NumberAnimation { duration: 250 } }
                    Behavior on y { NumberAnimation { duration: 250 } }
                    Behavior on height { NumberAnimation { duration: 100 } }
                }
            }
        }

        TextInput {
            id: searchInput

            anchors {
                left: parent.left
                right: parent.right
                leftMargin: 28
                rightMargin: 4
                verticalCenter: parent.verticalCenter
            }
            clip: true
            // La ligne a le focus d'emblée : écrire suffit
            focus: true
            selectByMouse: true
            echoMode: launcherRoot.passwordFor !== "" ? TextInput.Password : TextInput.Normal
            color: Calme.ink
            selectionColor: Calme.light
            selectedTextColor: Calme.bg
            font { family: Calme.font; pixelSize: 18; weight: Font.Light }
            Accessible.role: Accessible.EditableText
            Accessible.name: launcherRoot.passwordFor !== ""
                ? qsTr("Mot de passe de « %1 »").arg(launcherRoot.passwordFor) : qsTr("Que veux-tu faire ?")

            Text {
                id: placeholder

                anchors.fill: parent
                visible: launcherRoot.hinting
                    || (launcherRoot.passwordFor !== "" && searchInput.text === "")
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: launcherRoot.passwordFor !== ""
                    ? qsTr("Mot de passe de « %1 »").arg(launcherRoot.passwordFor)
                    : qsTr("« %1 »").arg(launcherRoot.examples[launcherRoot.example])
                color: Calme.faint
                font: searchInput.font

                Timer {
                    interval: 8000
                    repeat: true
                    running: launcherRoot.hinting && launcherRoot.visible
                    onTriggered: change.restart()
                    // Effacée en plein fondu, la suggestion revient entière
                    onRunningChanged: if (!running) {
                        change.stop()
                        placeholder.opacity = 1
                    }
                }
                SequentialAnimation {
                    id: change

                    NumberAnimation { target: placeholder; property: "opacity"; to: 0; duration: Calme.slow }
                    ScriptAction { script: launcherRoot.nextExample() }
                    NumberAnimation { target: placeholder; property: "opacity"; to: 1; duration: Calme.slow }
                }
            }

            onTextChanged: {
                const typed = text.trim() !== ""
                if (typed && launcherRoot.passwordFor === "")
                    AppFilterModel.searchText = text
                launcherRoot.listApps = typed && launcherRoot.passwordFor === ""
                launcherRoot.pendingAction = ""
                launcherRoot.copied = false
                launcherRoot.selected = 0
                results.contentY = 0
                if (launcherRoot.passwordFor === "")
                    fileTimer.restart()
            }

            Keys.onUpPressed: launcherRoot.move(-1)
            Keys.onDownPressed: launcherRoot.move(1)
            Keys.onReturnPressed: launcherRoot.activate(launcherRoot.selected)
            Keys.onEnterPressed: launcherRoot.activate(launcherRoot.selected)
            Keys.onEscapePressed: {
                // Un menu d'arrière-plan : on revient à la liste
                if (launcherRoot.trayMenu) {
                    launcherRoot.trayMenu = false
                    TrayService.closeMenu()
                    return
                }
                launcherRoot.closeRequested()
            }
        }
    }

    // ============================================================
    // Les réponses
    // ============================================================

    Rectangle {
        id: panel

        anchors { left: bar.left; right: bar.right; bottom: bar.top; bottomMargin: launcherRoot.bare ? 4 : 16 }
        height: Math.min(launcherRoot.maximumHeight - bar.height - 16, column.implicitHeight + 28)
        visible: launcherRoot.panelShown
        radius: 12
        color: launcherRoot.bare ? "transparent" : Calme.paper
        Behavior on color { ColorAnimation { duration: Calme.fast } }

        // Les clics dans le panneau ne le ferment pas
        MouseArea {
            anchors.fill: parent
        }

        Flickable {
            id: results

            // Le texte commence où commence la saisie
            anchors { fill: parent; margins: 14; leftMargin: 28; rightMargin: 4 }
            contentWidth: width
            contentHeight: column.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: NScrollBar {
                width: 4
            }

            Column {
                id: column

                width: results.width - 12

                Repeater {
                    model: launcherRoot.showAllApps ? [] : launcherRoot.intentRows

                    delegate: ResultRow {
                        required property var modelData
                        required property int index

                        width: column.width
                        title: launcherRoot.pendingAction === "intent:" + index
                            ? qsTr("%1 : valider de nouveau pour confirmer").arg(modelData.title)
                            : modelData.title
                        subtitle: modelData.subtitle ?? ""
                        active: modelData.active === true
                        swatch: modelData.swatch ?? ""
                        current: launcherRoot.selected === index
                        extra: modelData.extra ?? ""
                        onActivated: launcherRoot.runIntentRow(index)
                        onExtraActivated: modelData.runExtra()
                    }
                }

                Text {
                    width: column.width
                    visible: AiriRemote.reply !== ""
                        && (AiriRemote.asked === launcherRoot.query || AiriRemote.awaiting)
                    topPadding: 8
                    bottomPadding: 8
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                    text: AiriRemote.reply
                    color: Calme.ink
                    font { family: Calme.font; pixelSize: 16 }
                }

                // Calcul (« 12*3 », « sqrt(2) »…) : Entrée pour copier
                ResultRow {
                    visible: launcherRoot.calculation !== "" && !launcherRoot.showAllApps
                    width: column.width
                    title: "= " + launcherRoot.calculation
                    subtitle: launcherRoot.copied ? qsTr("copié") : qsTr("Entrée pour copier")
                    current: visible && launcherRoot.selected === launcherRoot.intentCount
                    onActivated: launcherRoot.copyCalculation()
                }

                Repeater {
                    id: appResults

                    model: launcherRoot.listApps && launcherRoot.listRows.length === 0 && !launcherRoot.showAllApps ? AppFilterModel : null

                    delegate: ResultRow {
                        required property string desktopId
                        required property string appName
                        required property int index

                        function launch() {
                            AppLauncher.launch(desktopId)
                            launcherRoot.closeRequested()
                        }

                        width: column.width
                        title: appName
                        subtitle: qsTr("ouvrir")
                        current: launcherRoot.selected === launcherRoot.topCount + index
                        onActivated: launch()
                    }
                }

                Repeater {
                    model: launcherRoot.showAllApps ? [] : launcherRoot.actionResults

                    delegate: ResultRow {
                        required property var modelData
                        required property int index

                        width: column.width
                        title: launcherRoot.pendingAction === modelData.id
                            ? qsTr("%1 : valider de nouveau pour confirmer").arg(modelData.title)
                            : modelData.title
                        subtitle: modelData.subtitle
                        current: launcherRoot.selected === launcherRoot.topCount + launcherRoot.appCount + index
                        onActivated: launcherRoot.runAction(modelData)
                    }
                }

                Repeater {
                    model: launcherRoot.showAllApps ? [] : launcherRoot.fileResults

                    delegate: ResultRow {
                        required property var modelData
                        required property int index

                        width: column.width
                        title: modelData.name
                        subtitle: modelData.folder
                        current: launcherRoot.selected === launcherRoot.topCount
                            + launcherRoot.appCount + launcherRoot.actionResults.length + index
                        onActivated: {
                            AppLauncher.openFile(modelData.path)
                            launcherRoot.closeRequested()
                        }
                    }
                }

                Repeater {
                    model: launcherRoot.showAllApps ? [] : launcherRoot.offerRows

                    delegate: ResultRow {
                        required property var modelData
                        required property int index

                        width: column.width
                        title: modelData.title
                        subtitle: modelData.subtitle
                        current: launcherRoot.selected === launcherRoot.topCount
                            + launcherRoot.appCount + launcherRoot.actionResults.length
                            + launcherRoot.fileResults.length + index
                        onActivated: modelData.run()
                    }
                }

                // « apps » : toutes les applications, par leur nom
                Repeater {
                    model: launcherRoot.showAllApps ? launcherRoot.sections : []

                    delegate: Column {
                        id: section

                        required property var modelData

                        width: column.width

                        Text {
                            text: section.modelData.name.toUpperCase()
                            color: Calme.faint
                            topPadding: 10
                            bottomPadding: 2
                            font { family: Calme.font; pixelSize: 11; letterSpacing: 2.4 }
                        }

                        Repeater {
                            model: section.modelData.apps

                            delegate: ResultRow {
                                required property var modelData

                                width: section.width
                                title: modelData.name
                                onActivated: {
                                    AppLauncher.launch(modelData.desktopId)
                                    launcherRoot.closeRequested()
                                }
                            }
                        }
                    }
                }

                Text {
                    visible: LauncherSearch.searchingFiles && launcherRoot.fileResults.length === 0
                        && launcherRoot.intent === null && launcherRoot.listRows.length === 0
                        && !launcherRoot.showAllApps
                    topPadding: 6
                    text: qsTr("Je cherche dans tes fichiers…")
                    color: Calme.faint
                    font { family: Calme.font; pixelSize: 13 }
                }

                Text {
                    visible: launcherRoot.passwordFor !== ""
                    topPadding: 4
                    bottomPadding: 4
                    text: qsTr("Écris le mot de passe, puis Entrée. Échap pour renoncer.")
                    color: Calme.soft
                    font { family: Calme.font; pixelSize: 14 }
                }

                Text {
                    visible: launcherRoot.resultCount === 0 && !launcherRoot.showAllApps
                        && !LauncherSearch.searchingFiles && launcherRoot.passwordFor === ""
                        && !(AiriRemote.reply !== "" && AiriRemote.asked === launcherRoot.query)
                    topPadding: 6
                    bottomPadding: 6
                    text: qsTr("Je n’ai rien trouvé.")
                    color: Calme.faint
                    font { family: Calme.font; pixelSize: 14 }
                }
            }
        }
    }
}
