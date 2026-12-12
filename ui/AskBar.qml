pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiUI
import NashiKit

// La barre « Demande » de la maquette Nashi Vision : la barre en pilule en
// bas, les réponses au-dessus, que l'on parcourt aux flèches. « apps » y
// montre toutes les applications par catégorie (clic droit : ouvrir,
// épingler). Le dock a son propre lanceur (Launcher.qml).
Item {
    id: launcherRoot

    signal closeRequested()
    // La barre a été touchée : la fenêtre doit lui donner le clavier
    signal activationRequested()
    // Des fenêtres occupent l'écran et rien n'est demandé (maquette :
    // body.inspace) : barre étroite et basse
    property bool compact: false
    // Suggestions au-dessus de la barre, sur l'accueil seulement
    property bool chipsAllowed: true
    readonly property bool chipsShown: chipsAllowed && !compact && !searching
    readonly property bool menuOpen: appMenu.visible
    readonly property alias barItem: bar
    // Les durées de la maquette, nulles si les animations sont coupées
    readonly property bool animated: Theme.motionNormal > 0
    readonly property var maquetteCurve: [0.2, 0.8, 0.2, 1, 1, 1]
    property int maximumHeight: 560
    property var recentApps: []
    property var sections: []
    readonly property bool searching: searchInput.text.trim() !== ""
    // Résultats d'applications branchés seulement pendant une recherche :
    // vider le champ ne recrée pas toute la liste (lag à la réouverture)
    property bool listApps: false
    // La barre seule reste à l'écran tant qu'on n'a rien demandé ; toutes
    // les applications s'ouvrent en écrivant « apps », comme dans la maquette
    readonly property bool showAllApps: /^(apps|applications|toutes les apps|tout|menu|lanceur|launcher|all apps)$/.test(simplify(searchInput.text.trim()))
    readonly property bool panelShown: searching

    readonly property string query: searchInput.text.trim()
    readonly property string calculation: searching ? LauncherSearch.calculate(query) : ""
    // Ce qu'Airi comprend remplace les actions trouvées par mots-clés
    readonly property var actionResults: searching && !forAiri ? matchActions(query) : []
    // Action à confirmer d'un second clic (déconnexion, extinction…)
    property string pendingAction: ""
    property bool copied: false
    // Demande comprise (« volume 30 », « cpu », « page 3 »…), ou null
    readonly property var intent: searching ? IntentEngine.parse(query) : null
    // Ses réponses, une ligne chacune : glyph, title, subtitle, run(), confirm
    // Ce que la barre ne sait pas faire elle-même mais qu'Airi comprend,
    // ou la réponse à une question d'Airi
    readonly property bool forAiri: searching && intent === null && calculation === "" && (AiriRemote.awaiting || IntentEngine.understands(query))
    readonly property var intentRows: intent ? buildIntentRows()
        : forAiri ? [row("action-run", airiTitle(query), "Airi", () => AiriRemote.ask(query))] : []
    // « extrais icones » cherche « icones » dans les fichiers
    readonly property string fileQuery: intent && intent.kind === "extract" ? intent.value : query
    // Pour « extrais », les archives sont dans les réponses, pas dans la liste
    readonly property var fileResults: intent && intent.kind === "extract" ? [] : LauncherSearch.files

    // Réponse choisie au clavier, dans l'ordre affiché : demande, calcul,
    // applications, actions, fichiers
    property int selected: 0
    readonly property int intentCount: intentRows.length
    readonly property int topCount: intentCount + (calculation !== "" ? 1 : 0)
    readonly property int appCount: searching ? appResults.count : 0
    readonly property var spaceResults: searching ? matchSpaces(query) : []
    readonly property int spaceCount: spaceResults.length
    readonly property int resultCount: topCount + appCount + spaceCount
        + actionResults.length + fileResults.length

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
        { id: "desktop", title: qsTr("Afficher le bureau"), subtitle: qsTr("Fenêtres"), glyph: "settings-desktop", keywords: "afficher bureau desktop masquer fenetres", available: true },
        { id: "pulse", title: qsTr("Ouvrir Pulse"), subtitle: qsTr("Réglages rapides"), glyph: "shell-settings", keywords: "pulse reglages rapides wifi bluetooth volume", available: true },
        { id: "nightlight", title: qsTr("Lumière nuit"), subtitle: qsTr("Affichage"), glyph: "shell-moon", keywords: "lumiere nuit veilleuse night light", available: NightLightSettings.available },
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

    // Ce qu'Entrée va faire, dit avec les mots de la barre
    function airiTitle(text) {
        const titles = IntentEngine.requests(text).map(request => describe(request.kind, request.value))
        return titles.length > 0 && titles.every(title => title !== "") ? titles.join(" · ") : text
    }

    // Vide : la phrase tapée est plus claire (conversation, commande)
    function describe(kind, value) {
        const titles = {
            "app.open": qsTr("Ouvrir %1"), "app.close": qsTr("Fermer %1"), "file.open": qsTr("Ouvrir le fichier %1"),
            "files.find": qsTr("Chercher « %1 »"), "volume": qsTr("Volume à %1 %"),
            "brightness": qsTr("Luminosité à %1 %"), "space.goto": qsTr("Aller à l’espace %1"),
            "spatial.focus": qsTr("Agrandir %1"), "spatial.dormant": qsTr("Réduire %1"),
            "spatial.restore": qsTr("Ramener %1"), "spatial.larger": qsTr("Donner plus de place à %1"),
            "spatial.smaller": qsTr("Donner moins de place à %1"), "spatial.left": qsTr("%1 à gauche"),
            "spatial.right": qsTr("%1 à droite"), "spatial.hibernate": qsTr("Mettre %1 en hibernation")
        }
        if (titles[kind] !== undefined)
            return titles[kind].arg(value)
        const fixed = {
            "folder.open": qsTr("Ouvrir le dossier"), "volume.up": qsTr("Monter le volume"),
            "volume.down": qsTr("Baisser le volume"), "mute.on": qsTr("Couper le son"),
            "mute.off": qsTr("Remettre le son"), "brightness.up": qsTr("Augmenter la luminosité"),
            "brightness.down": qsTr("Baisser la luminosité"), "wifi.on": qsTr("Activer le Wi-Fi"),
            "wifi.off": qsTr("Désactiver le Wi-Fi"), "bluetooth.on": qsTr("Activer le Bluetooth"),
            "bluetooth.off": qsTr("Désactiver le Bluetooth"), "theme.dark": qsTr("Passer en mode sombre"),
            "theme.light": qsTr("Passer en mode clair"), "dnd.on": qsTr("Activer le mode calme"),
            "dnd.off": qsTr("Désactiver le mode calme"), "session.lock": qsTr("Verrouiller l’écran"),
            "session.suspend": qsTr("Mettre en veille"), "session.reboot": qsTr("Redémarrer"),
            "session.poweroff": qsTr("Éteindre"), "workspace.prepare": qsTr("Préparer mon espace de travail"),
            "reminder": qsTr("Créer un rappel"), "reminder.list": qsTr("Voir mes rappels"),
            "reminder.cancel": qsTr("Annuler le rappel"),
            "spatial.coexist": qsTr("Afficher les applications ensemble"),
            "spatial.lock": qsTr("Verrouiller la disposition"),
            "spatial.unlock": qsTr("Déverrouiller la disposition")
        }
        return fixed[kind] ?? ""
    }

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

    // Espaces dont le nom commence par un mot tapé, ou tous avec « espace »
    function matchSpaces(text) {
        const words = simplify(text).split(/\s+/).filter(word => word.length > 0)
        if (words.length === 0 || WorkspaceControl.count < 2)
            return []
        const all = ["espace", "espaces", "space", "spaces", "bureau"].includes(words[0]) && words.length === 1
        const found = []
        WorkspaceControl.names.forEach((name, index) => {
            const parts = simplify(name).split(/[\s’'-]+/)
            if (all || words.every(word => parts.some(part => part.startsWith(word))))
                found.push({ index: index, name: name, desktop: WorkspaceControl.desktopIds[index] })
        })
        return found.slice(0, 5)
    }

    function windowsIn(desktop) {
        return TaskManager.windows.filter(window =>
            !window.desktops.length || window.desktops.includes(desktop)).length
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
        else if (id === "bluetooth")
            BluetoothControl.toggleBluetooth()
        else if (id === "desktop")
            AppLauncher.showDesktop()
        else if (id === "overview")
            AppLauncher.toggleOverview()
        else if (id === "pulse")
            pulseRequested()
        else if (id === "nightlight")
            NightLightSettings.setNow(!NightLightSettings.active)
    }

    function row(glyph, title, subtitle, run, confirm) {
        return { glyph: glyph, title: title, subtitle: subtitle, run: run, confirm: confirm === true }
    }

    // Archives parmi les fichiers trouvés (« extrais icones »)
    function isArchive(name) {
        return /\.(zip|tar|tar\.(gz|xz|bz2|zst)|tgz|txz|tbz2|7z|rar|gz|xz|bz2|zst)$/i.test(name)
    }

    // Les réponses de la demande comprise : une ligne pour une valeur à
    // régler, plusieurs pour un agenda ou une liste de réseaux
    function buildIntentRows() {
        const demand = qsTr("Demande")
        const done = () => closeRequested()
        const value = intent.value
        switch (intent.kind) {
        case "newspace":
            return [row("action-run", value !== "" ? qsTr("Créer l’espace « %1 »").arg(value)
                                                  : qsTr("Créer un espace"), demand,
                        () => { NashiCore.request("newspace", String(value)); done() })]
        case "volume":
            return [row("action-run", qsTr("Mettre le volume à %1 %").arg(value), demand, () => {
                NashiCore.request("volume", String(value))
                done()
            })]
        case "brightness":
            return [row("action-run", qsTr("Mettre la luminosité à %1 %").arg(value), demand,
                        () => { NashiCore.request("brightness", String(value)); done() })]
        case "accent":
            return [row("action-run", qsTr("Changer l’accent : %1").arg(Theme.accentNames[value]), demand,
                        () => { NashiCore.request("accent", String(value)); done() })]
        case "time": {
            const now = new Date()
            return [row("app-calendar", qsTr("Il est %1").arg(Qt.formatTime(now, "HH:mm")),
                        now.toLocaleDateString(Qt.locale(), qsTr("dddd d MMMM")), done)]
        }
        case "agenda": {
            const open = () => { AppLauncher.launch("org.nashi.Calendar"); done() }
            const events = HomeInfo.todayEvents.slice(0, 5)
            if (events.length === 0)
                return [row("app-calendar", qsTr("Rien de prévu aujourd’hui"), qsTr("Agenda"), open)]
            return events.map(event => row("app-calendar", event.title,
                event.time !== "" ? qsTr("Aujourd’hui · %1").arg(event.time)
                                  : qsTr("Aujourd’hui · toute la journée"), open))
        }
        case "system": {
            if (BusyProcess.name === "")
                return [row("app-monitor", qsTr("Mesure en cours…"), qsTr("Système"), done)]
            const rows = [row("app-monitor",
                qsTr("%1 utilise le plus : %2 %").arg(BusyProcess.name).arg(Math.round(BusyProcess.cpu)),
                qsTr("Ouvrir le Moniteur"), () => { AppLauncher.launch("org.nashi.Monitor"); done() })]
            if (BusyProcess.canTerminate)
                rows.push(row("action-warning", qsTr("Terminer %1").arg(BusyProcess.name), qsTr("Système"),
                              () => { BusyProcess.terminate(); done() }, true))
            return rows
        }
        case "wifi": {
            if (!NetworkControl.wifiAvailable)
                return [row("shell-offline", qsTr("Pas de Wi-Fi sur cet ordinateur"), qsTr("Réseau"), done)]
            const rows = [row(NetworkControl.wifiEnabled ? "shell-wifi" : "shell-offline",
                NetworkControl.wifiEnabled ? qsTr("Désactiver le Wi-Fi") : qsTr("Activer le Wi-Fi"),
                qsTr("Réseau"), () => { NetworkControl.toggleWifi(); done() })]
            if (NetworkControl.wifiEnabled) {
                WifiNetworks.networks.slice(0, 5).forEach(network => rows.push(row(
                    "shell-wifi", network.ssid,
                    network.active ? qsTr("Connecté")
                        : network.known || !network.secured ? qsTr("Se connecter")
                        : qsTr("Mot de passe requis"),
                    () => {
                        if (network.active) {
                            done()
                        } else if (network.known || !network.secured) {
                            WifiNetworks.connectTo(network.ssid)
                            done()
                        } else {
                            // Le mot de passe se tape dans Pulse
                            pulseRequested()
                        }
                    })))
            }
            return rows
        }
        case "playpause": {
            const player = MediaControl.player
            if (!player.name)
                return [row("app-media", qsTr("Aucun lecteur en cours"), qsTr("Lecture"), done)]
            return [row("app-media", player.playing ? qsTr("Mettre en pause") : qsTr("Reprendre la lecture"),
                        player.title || player.name, () => { MediaControl.playPause(); done() })]
        }
        case "cinema":
        case "subtitles": {
            const player = MediaControl.player
            const cinema = intent.kind === "cinema"
            if (player.name !== "nashi_media")
                return [row("app-media", qsTr("Aucune vidéo ouverte dans Nashi Media"), qsTr("Vidéo"), done)]
            return [row("app-media", cinema ? qsTr("Regarder en plein écran") : qsTr("Changer les sous-titres"),
                        player.title || qsTr("Vidéo"), () => {
                if (cinema)
                    MediaControl.toggleCinema()
                else
                    MediaControl.cycleSubtitles()
                done()
            })]
        }
        case "pdfpage":
        case "pdfsearch": {
            if (AppRemote.pdfName === "")
                return [row("app-pdf", qsTr("Aucun PDF ouvert"), qsTr("PDF"), done)]
            if (intent.kind === "pdfpage") {
                const page = AppRemote.pdfPages > 0 ? Math.max(1, Math.min(AppRemote.pdfPages, value)) : value
                return [row("app-pdf", qsTr("Aller à la page %1 de %2").arg(page).arg(AppRemote.pdfName),
                            qsTr("PDF"), () => { AppRemote.pdfGoToPage(page); done() })]
            }
            return [row("app-pdf", qsTr("Chercher « %1 » dans %2").arg(value).arg(AppRemote.pdfName),
                        qsTr("PDF"), () => { AppRemote.pdfSearch(value); done() })]
        }
        case "capture": {
            const choices = [
                { mode: "screen", title: qsTr("Capturer l’écran maintenant") },
                { mode: "region", title: qsTr("Capturer une zone") },
                { mode: "window", title: qsTr("Capturer une fenêtre") }
            ]
            choices.sort((a, b) => (b.mode === value) - (a.mode === value))
            return choices.map(choice => row("app-shot", choice.title, qsTr("Capture"),
                () => { done(); AppLauncher.capture(choice.mode) }))
        }
        case "extract": {
            const archives = LauncherSearch.files.filter(file => !file.isDir && isArchive(file.name)).slice(0, 4)
            if (archives.length === 0)
                return [row("file-archive", LauncherSearch.searchingFiles
                                ? qsTr("Recherche de l’archive…")
                                : qsTr("Aucune archive nommée « %1 »").arg(value), qsTr("Archive"), done)]
            return archives.map(file => row("file-archive", qsTr("Extraire %1 ici").arg(file.name),
                file.folder, () => { AppLauncher.extractArchive(file.path); done() }))
        }
        }
        return []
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
        if (intent.kind === "pdfpage" || intent.kind === "pdfsearch")
            AppRemote.refreshPdf()
        else if (intent.kind === "wifi")
            WifiNetworks.scan()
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

    // Mesure du processeur seulement pendant la réponse « cpu »
    Binding {
        target: BusyProcess
        property: "active"
        value: launcherRoot.visible && launcherRoot.intent !== null && launcherRoot.intent.kind === "system"
    }

    function copyCalculation() {
        // Copie sans espaces de milliers, avec la virgule décimale
        AppLauncher.copyText(calculation.replace(/[\s\u00a0\u202f]/g, ""))
        copied = true
    }

    function activate(index) {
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
        if (at < spaceCount) {
            WorkspaceControl.activate(spaceResults[at].index)
            closeRequested()
            return
        }
        at -= spaceCount
        if (at < actionResults.length) {
            runAction(actionResults[at])
            return
        }
        at -= actionResults.length
        if (at < fileResults.length) {
            AppLauncher.openFile(fileResults[at].path)
            closeRequested()
        }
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

    component SectionTitle: Text {
        color: Theme.mutedTextColor
        font.pixelSize: 12
        font.weight: Font.DemiBold
        leftPadding: 4
        topPadding: 6
        bottomPadding: 2
    }

    // Une réponse : icône, titre, détail à droite
    component ResultRow: Rectangle {
        id: row

        property string glyph
        property string iconName
        property string title
        property string subtitle
        property bool current: false

        signal activated()
        signal menuRequested(real x, real y)

        height: 52
        radius: 16
        color: current ? Theme.surfaceHoverColor
            : rowMouse.containsMouse ? Theme.surfaceColor : "transparent"
        Accessible.role: Accessible.Button
        Accessible.name: title
        Accessible.focused: current
        Accessible.onPressAction: row.activated()

        onCurrentChanged: if (current) launcherRoot.reveal(row)

        NIcon {
            id: rowIcon

            readonly property bool path: row.iconName.startsWith("/")

            anchors.verticalCenter: parent.verticalCenter
            x: 16
            name: row.iconName !== "" && !path ? row.iconName : ""
            source: row.iconName === "" ? "qrc:/qt/qml/NashiKit/icons/" + row.glyph + ".svg"
                : path ? "file://" + row.iconName : ""
            tint: row.iconName === "" || glyph !== "" ? Theme.accentTextColor : "transparent"
            size: row.iconName === "" ? 20 : 28
            width: 28
        }
        Text {
            anchors {
                left: rowIcon.right
                right: detail.left
                leftMargin: 14
                rightMargin: 12
                verticalCenter: parent.verticalCenter
            }
            textFormat: Text.PlainText
            elide: Text.ElideRight
            text: row.title
            color: Theme.textColor
            font { family: "Ubuntu"; pixelSize: 16 }
        }
        Text {
            id: detail
            anchors { right: parent.right; rightMargin: 16; verticalCenter: parent.verticalCenter }
            width: Math.min(implicitWidth, row.width * 0.4)
            textFormat: Text.PlainText
            elide: Text.ElideMiddle
            text: row.subtitle
            color: Theme.mutedTextColor
            font { family: "Ubuntu"; pixelSize: 13 }
        }

        MouseArea {
            id: rowMouse

            anchors.fill: parent
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            cursorShape: Qt.PointingHandCursor
            onClicked: event => {
                if (event.button === Qt.RightButton)
                    row.menuRequested(event.x, event.y)
                else
                    row.activated()
            }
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

    width: 760
    implicitHeight: bar.height + (panelShown ? panel.height + 14 : 0)
        + (chipsShown ? 36 + 14 : 0)

    signal pulseRequested()

    // La barre reste en place ; le panneau des réponses monte au-dessus.
    // Il disparaît d'un coup, comme dans la maquette.
    property real shown: 0
    onPanelShownChanged: {
        rise.stop()
        if (panelShown && animated)
            rise.start()
        else
            shown = panelShown ? 1 : 0
    }
    NumberAnimation {
        id: rise
        target: launcherRoot
        property: "shown"
        from: 0
        to: 1
        duration: 350
        easing.type: Easing.BezierSpline
        easing.bezierCurve: launcherRoot.maquetteCurve
    }

    // Plus rien de demandé
    function reset() {
        appMenu.close()
        searchInput.text = ""
        pendingAction = ""
    }

    // Remet la recherche à zéro, ou la remplit, et donne le focus au champ
    function type(text) {
        searchInput.insert(searchInput.length, text)
    }

    function prepare(text) {
        appMenu.close()
        AiriRemote.clear()
        NightLightSettings.refresh()
        recentApps = AppListModel.recentApplications()
        sections = AppListModel.sections()
        browser.contentY = 0
        searchInput.text = ""
        searchInput.text = text ?? ""
        LauncherSearch.searchFiles(launcherRoot.fileQuery)
        selected = 0
        results.contentY = 0
        searchInput.forceActiveFocus()
    }

    // ============================================================
    // La barre
    // ============================================================

    // Suggestions
    Row {
        anchors { horizontalCenter: parent.horizontalCenter; bottom: bar.top; bottomMargin: 14 }
        spacing: 8
        visible: opacity > 0
        opacity: launcherRoot.chipsShown ? 1 : 0
        Behavior on opacity {
            NumberAnimation { duration: Theme.motionFast }
        }

        Repeater {
            model: [qsTr("photos"), qsTr("volume 30"),
                NightLightSettings.available ? qsTr("lumière nuit") : "",
                qsTr("verrouiller"), "12*8"].filter(chip => chip !== "")

            PanelButton {
                required property string modelData

                implicitHeight: 36
                text: modelData
                enabled: launcherRoot.chipsShown
                onClicked: {
                    launcherRoot.activationRequested()
                    launcherRoot.prepare(modelData)
                }
            }
        }
    }

    Rectangle {
        id: bar

        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom }
        width: launcherRoot.compact ? Math.min(460, parent.width) : parent.width
        height: launcherRoot.compact ? 52 : 64
        radius: height / 2
        color: Theme.basePanelColor
        border.color: Theme.withAlpha(Theme.accentColor,
            searchInput.activeFocus ? 0.55 : barHover.hovered ? 0.45 : 0.2)

        // Maquette : transition de largeur .4s, de hauteur .3s
        Behavior on width {
            enabled: launcherRoot.animated
            NumberAnimation {
                duration: 400
                easing.type: Easing.BezierSpline
                easing.bezierCurve: launcherRoot.maquetteCurve
            }
        }
        Behavior on height {
            enabled: launcherRoot.animated
            NumberAnimation { duration: 300; easing.type: Easing.InOutQuad }
        }
        Behavior on border.color {
            ColorAnimation { duration: Theme.motionNormal }
        }

        HoverHandler {
            id: barHover
            cursorShape: Qt.IBeamCursor
        }
        // Vu aussi quand le clic tombe sur le champ
        TapHandler {
            onPressedChanged: {
                if (pressed) {
                    launcherRoot.activationRequested()
                    searchInput.forceActiveFocus()
                }
            }
        }

        Rectangle {
            id: dot
            anchors.verticalCenter: parent.verticalCenter
            x: 26
            width: 8
            height: 8
            radius: 4
            color: Theme.accentColor
        }

        TextInput {
            id: searchInput

            anchors {
                left: dot.right
                right: clearButton.left
                leftMargin: 14
                rightMargin: 10
                verticalCenter: parent.verticalCenter
            }
            clip: true
            // La barre a le focus d'emblée : taper suffit
            focus: true
            selectByMouse: true
            color: Theme.textColor
            selectionColor: Theme.accentColor
            selectedTextColor: Theme.inkColor
            font { family: "Ubuntu"; pixelSize: 19; weight: Font.Light }
            Accessible.role: Accessible.EditableText
            Accessible.name: qsTr("Que veux-tu faire ?")

            Text {
                anchors.fill: parent
                visible: searchInput.text === ""
                elide: Text.ElideRight
                text: WorkspaceControl.count > 1
                    ? qsTr("%1 · demande quelque chose").arg(WorkspaceControl.currentName)
                    : qsTr("Demande. Nashi s’occupe du reste.")
                color: Theme.subtleTextColor
                font: searchInput.font
            }

            onTextChanged: {
                const typed = text.trim() !== ""
                if (typed)
                    AppFilterModel.searchText = text
                launcherRoot.listApps = typed
                launcherRoot.pendingAction = ""
                launcherRoot.copied = false
                launcherRoot.selected = 0
                results.contentY = 0
                fileTimer.restart()
            }

            Keys.onUpPressed: launcherRoot.move(-1)
            Keys.onDownPressed: launcherRoot.move(1)
            Keys.onReturnPressed: launcherRoot.activate(launcherRoot.selected)
            Keys.onEnterPressed: launcherRoot.activate(launcherRoot.selected)
            Keys.onEscapePressed: launcherRoot.closeRequested()
        }

        PanelButton {
            id: clearButton

            anchors { right: parent.right; rightMargin: 10; verticalCenter: parent.verticalCenter }
            visible: searchInput.text !== ""
            width: visible ? 44 : 0
            height: 44
            text: "✕"
            Accessible.name: qsTr("Effacer")
            onClicked: {
                searchInput.text = ""
                searchInput.forceActiveFocus()
            }
        }
    }

    // ============================================================
    // Les réponses
    // ============================================================

    Rectangle {
        id: panel

        anchors { left: parent.left; right: parent.right; bottom: bar.top; bottomMargin: 14 }
        height: column.implicitHeight + 32
        visible: launcherRoot.panelShown
        opacity: launcherRoot.shown
        transform: Translate { y: (1 - launcherRoot.shown) * 14 }
        radius: 28
        color: Theme.basePanelColor
        border.color: Theme.borderColor

        // Les clics dans le panneau ne le ferment pas
        MouseArea {
            anchors.fill: parent
        }
    }

    ColumnLayout {
        id: column

        anchors {
            left: panel.left
            right: panel.right
            top: panel.top
            margins: 16
        }

        spacing: 0
        visible: launcherRoot.panelShown
        opacity: launcherRoot.shown
        transform: Translate { y: (1 - launcherRoot.shown) * 14 }

        RowLayout {
            id: heading
            Layout.fillWidth: true
            Layout.leftMargin: 6
            Layout.bottomMargin: 10
            spacing: 10

            Text {
                Layout.fillWidth: true
                text: !launcherRoot.showAllApps ? qsTr("RÉPONSES")
                    : qsTr("TOUTES LES APPS") + " · "
                        + launcherRoot.sections.reduce((n, section) => n + section.apps.length, 0)
                color: Theme.subtleTextColor
                font { family: "Ubuntu"; pixelSize: 12; letterSpacing: 2.4 }
            }
            PanelButton {
                implicitHeight: 32
                text: qsTr("Réglages")
                onClicked: {
                    launcherRoot.closeRequested()
                    AppLauncher.openSettings("")
                }
            }
        }

        Flow {
            id: recent

            Layout.fillWidth: true
            Layout.bottomMargin: visible ? 10 : 0
            visible: launcherRoot.showAllApps && launcherRoot.recentApps.length > 0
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
                - bar.height - heading.height - keys.height
                - (recent.visible ? recent.height + 10 : 0) - 70)

            Layout.fillWidth: true
            // En recherche, le panneau suit ses réponses (maquette)
            Layout.preferredHeight: Math.min(450, availableHeight, launcherRoot.showAllApps
                ? 450 : Math.max(52, resultColumn.implicitHeight))

            // Toutes les applications, par catégorie
            Flickable {
                id: browser

                anchors.fill: parent
                visible: launcherRoot.showAllApps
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
                        // Les tuiles ne sont créées que si « apps » est demandé :
                        // sinon elles retardent la première ouverture de la barre
                        model: launcherRoot.showAllApps ? launcherRoot.sections : []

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
                visible: launcherRoot.searching && !launcherRoot.showAllApps
                contentWidth: width
                contentHeight: resultColumn.implicitHeight
                clip: true
                boundsBehavior: Flickable.StopAtBounds

                ScrollBar.vertical: NScrollBar {
                    width: 6
                }

                Column {
                    id: resultColumn

                    width: results.width - 10
                    spacing: 2

                    Repeater {
                        model: launcherRoot.intentRows

                        delegate: ResultRow {
                            required property var modelData
                            required property int index

                            width: resultColumn.width
                            glyph: modelData.glyph
                            title: launcherRoot.pendingAction === "intent:" + index
                                ? qsTr("%1 : valider de nouveau pour confirmer").arg(modelData.title)
                                : modelData.title
                            subtitle: modelData.subtitle
                            current: launcherRoot.selected === index
                            onActivated: launcherRoot.runIntentRow(index)
                        }
                    }

                    Text {
                        width: resultColumn.width
                        visible: AiriRemote.reply !== ""
                            && (AiriRemote.asked === launcherRoot.query || AiriRemote.awaiting)
                        leftPadding: 16
                        rightPadding: 16
                        topPadding: 8
                        bottomPadding: 8
                        textFormat: Text.PlainText
                        wrapMode: Text.Wrap
                        text: AiriRemote.reply
                        color: Theme.textColor
                        font { family: "Ubuntu"; pixelSize: 15 }
                    }

                    // Calcul (« 12*3 », « sqrt(2) »…) : clic ou Entrée pour copier
                    ResultRow {
                        visible: launcherRoot.calculation !== ""
                        width: parent.width
                        glyph: "app-calculator"
                        title: "= " + launcherRoot.calculation
                        subtitle: launcherRoot.copied ? qsTr("Copié dans le presse-papiers")
                                                      : qsTr("Entrée pour copier le résultat")
                        current: visible && launcherRoot.selected === launcherRoot.intentCount
                        onActivated: launcherRoot.copyCalculation()
                    }

                    Repeater {
                        id: appResults

                        model: launcherRoot.listApps ? AppFilterModel : null

                        delegate: ResultRow {
                            id: appRow

                            required property string desktopId
                            required property string appName
                            required property string appIcon
                            required property int index

                            function launch() {
                                AppLauncher.launch(desktopId)
                                launcherRoot.closeRequested()
                            }

                            width: resultColumn.width
                            iconName: appIcon
                            title: appName
                            subtitle: qsTr("Application")
                            current: launcherRoot.selected === launcherRoot.topCount + index
                            onActivated: launch()
                            onMenuRequested: (x, y) => launcherRoot.showMenu(appRow, desktopId, x, y)
                        }
                    }

                    Repeater {
                        model: launcherRoot.spaceResults

                        delegate: ResultRow {
                            required property var modelData
                            required property int index

                            width: resultColumn.width
                            glyph: "shell-overview"
                            title: modelData.name
                            subtitle: (modelData.index === WorkspaceControl.currentIndex
                                ? qsTr("Espace actuel") : qsTr("Espace"))
                                + " · " + qsTr("%n fenêtre(s)", "", launcherRoot.windowsIn(modelData.desktop))
                            current: launcherRoot.selected
                                === launcherRoot.topCount + launcherRoot.appCount + index
                            onActivated: {
                                WorkspaceControl.activate(modelData.index)
                                launcherRoot.closeRequested()
                            }
                        }
                    }

                    Repeater {
                        model: launcherRoot.actionResults

                        delegate: ResultRow {
                            required property var modelData
                            required property int index

                            width: resultColumn.width
                            glyph: modelData.glyph
                            title: launcherRoot.pendingAction === modelData.id
                                ? qsTr("%1 : valider de nouveau pour confirmer").arg(modelData.title)
                                : modelData.title
                            subtitle: modelData.subtitle
                            current: launcherRoot.selected
                                === launcherRoot.topCount + launcherRoot.appCount
                                + launcherRoot.spaceCount + index
                            onActivated: launcherRoot.runAction(modelData)
                        }
                    }

                    Repeater {
                        model: launcherRoot.fileResults

                        delegate: ResultRow {
                            required property var modelData
                            required property int index

                            width: resultColumn.width
                            glyph: modelData.isDir ? "place-folder" : "file-text"
                            title: modelData.name
                            subtitle: modelData.folder
                            current: launcherRoot.selected === launcherRoot.topCount
                                + launcherRoot.appCount + launcherRoot.spaceCount
                                + launcherRoot.actionResults.length + index
                            onActivated: {
                                AppLauncher.openFile(modelData.path)
                                launcherRoot.closeRequested()
                            }
                        }
                    }

                    Text {
                        visible: LauncherSearch.searchingFiles && launcherRoot.fileResults.length === 0
                            && launcherRoot.intent === null
                        leftPadding: 16
                        topPadding: 6
                        text: qsTr("Recherche dans tes fichiers…")
                        color: Theme.mutedTextColor
                        font.pixelSize: 12
                    }
                }
            }

            Text {
                anchors.centerIn: parent

                visible: !launcherRoot.showAllApps
                    ? launcherRoot.resultCount === 0 && !LauncherSearch.searchingFiles
                    : launcherRoot.sections.length === 0

                text: !launcherRoot.showAllApps ? qsTr("Aucun résultat") : qsTr("Aucune application")

                color: Theme.mutedTextColor
                font.pixelSize: 14
            }
        }

        Text {
            id: keys

            Layout.topMargin: 10
            Layout.leftMargin: 6
            text: !launcherRoot.showAllApps ? qsTr("↑ ↓ choisir · Entrée exécuter · Échap fermer")
                                            : qsTr("Écris ce que tu cherches · Échap fermer")
            color: Theme.subtleTextColor
            font { family: "Ubuntu"; pixelSize: 12 }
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
