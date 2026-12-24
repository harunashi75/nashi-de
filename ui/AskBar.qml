pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiUI
import NashiKit

// La recherche des actions et les titres des demandes sont dans LineWords
// (src/linewords.cpp) ; les mots-clés, dans les lexiques d'Airi.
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
    // Tab, la ligne vide : le clavier va à ce qui est à l'écran
    signal leaveRequested()
    // Flèche du bas, la ligne vide : aux points des fenêtres
    signal windowsRequested()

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
    // Une fenêtre passe sous la ligne elle-même : elle aussi prend un fond
    property bool backed: false
    // Sinon, et tant qu'elle reste courte, du texte nu au-dessus du trait
    // (maquette). Une longue liste passerait sur l'heure : elle garde le fond
    readonly property bool bare: !overWindows && panel.height <= 240
    property var sections: []
    readonly property bool searching: searchInput.text.trim() !== ""
    // Résultats d'applications branchés seulement pendant une recherche :
    // vider le champ ne recrée pas toute la liste (lag à la réouverture)
    property bool listApps: false
    readonly property bool showAllApps: IntentEngine.listFor(searchInput.text) === "apps"
    readonly property bool panelShown: searching

    readonly property string query: searchInput.text.trim()
    readonly property string calculation: searching && passwordFor === "" ? LauncherSearch.calculate(query) : ""
    // Devant un réglage dans la ligne, seules les pages des Réglages restent
    // (ses lignes remplacent déjà les actions rapides)
    readonly property var actionResults: !searching || forAiri || listRows.length > 0 ? []
        : intent && intent.kind.startsWith("panel.")
            ? actions.find(query).filter(action => action.id.startsWith("settings:"))
            : actions.find(query)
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
        : intent ? (intent.kind === "panel.notifications" ? lists.notificationRows() : []).concat(buildIntentRows())
        : forAiri ? [lists.row("action-run", airiTitle(query), "Airi", () => AiriRemote.ask(query))]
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

    // Notifications non lues (NotificationManager.notifications), données
    // par la fenêtre ; la ligne n'en dépend pas directement
    property var notifications: []

    AskLists {
        id: lists

        query: launcherRoot.query
        notifications: launcherRoot.notifications
        menuPoint: Qt.point(launcherRoot.width / 2, launcherRoot.height)
        onCloseRequested: launcherRoot.closeRequested()
    }
    readonly property alias listRows: lists.rows

    // ============================================================
    // Mot de passe d'un Wi-Fi : la ligne le demande elle-même
    // ============================================================

    property string passwordFor: ""

    function askPassword(ssid) {
        passwordFor = ssid
        searchInput.text = ""
        searchInput.forceActiveFocus()
    }

    AskActions { id: actions }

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
        else if (id === "desktop")
            AppLauncher.showDesktop()
        else
            // Le second « Entrée » a déjà confirmé ce qui devait l'être
            NashiCore.request(action.kind, "", true)
    }

    // Une réponse de Nashi Core : « active » et « swatch » pour les réglages
    function coreRow(answer) {
        return Object.assign(lists.row(answer.glyph, answer.title, answer.subtitle, () => runCoreAnswer(answer), answer.confirm),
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
        lists.closeMenu()
    }

    function focusLine() {
        searchInput.forceActiveFocus()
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
        lists.trayMenu = false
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

        // Une fenêtre claire sous un thème sombre (ou l'inverse) rendrait le
        // texte illisible
        Rectangle {
            anchors { fill: parent; leftMargin: -14; rightMargin: -10; bottomMargin: -6 }
            radius: 12
            color: Calme.paper
            opacity: launcherRoot.backed ? 1 : 0
            visible: opacity > 0
            Behavior on opacity { NumberAnimation { duration: Calme.fast } }
        }

        // Le trait
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 1
            color: searchInput.activeFocus || barHover.hovered ? Calme.soft : Calme.track
            Behavior on color { ColorAnimation { duration: Calme.normal } }
        }

        AiriLight {
            anchors.verticalCenter: parent.verticalCenter
            anchors.verticalCenterOffset: -3 + drift
            x: -2
            line: bar
            bottomOffset: launcherRoot.bottomOffset
            hovered: barHover.hovered
            pointer: barHover.point.position
            awake: launcherRoot.visible
            writing: launcherRoot.searching
            unread: launcherRoot.unread
            pleased: launcherRoot.pleased
            failed: launcherRoot.failed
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
            font { family: Calme.font; pixelSize: Theme.scaled(18); weight: Font.Light }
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

            Keys.onTabPressed: event => {
                event.accepted = text === "" && launcherRoot.passwordFor === ""
                if (event.accepted)
                    launcherRoot.leaveRequested()
            }
            Keys.onUpPressed: launcherRoot.move(-1)
            Keys.onDownPressed: {
                if (text === "" && launcherRoot.passwordFor === "")
                    launcherRoot.windowsRequested()
                else
                    launcherRoot.move(1)
            }
            Keys.onReturnPressed: launcherRoot.activate(launcherRoot.selected)
            Keys.onEnterPressed: launcherRoot.activate(launcherRoot.selected)
            Keys.onEscapePressed: {
                // Un menu d'arrière-plan : on revient à la liste
                if (lists.trayMenu) {
                    lists.closeMenu()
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

                // Une réponse, tenue en vue quand on la choisit
                component ResultRow: AskRow {
                    id: resultRow

                    bare: launcherRoot.bare
                    onCurrentChanged: if (current) launcherRoot.reveal(resultRow)
                }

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
                    font { family: Calme.font; pixelSize: Theme.scaled(16) }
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
                            font { family: Calme.font; pixelSize: Theme.scaled(12); letterSpacing: 2.4 }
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
                    font { family: Calme.font; pixelSize: Theme.scaled(13) }
                }

                Text {
                    visible: launcherRoot.passwordFor !== ""
                    topPadding: 4
                    bottomPadding: 4
                    text: qsTr("Écris le mot de passe, puis Entrée. Échap pour renoncer.")
                    color: Calme.soft
                    font { family: Calme.font; pixelSize: Theme.scaled(14) }
                }

                Text {
                    visible: launcherRoot.resultCount === 0 && !launcherRoot.showAllApps
                        && !LauncherSearch.searchingFiles && launcherRoot.passwordFor === ""
                        && !(AiriRemote.reply !== "" && AiriRemote.asked === launcherRoot.query)
                    topPadding: 6
                    bottomPadding: 6
                    text: qsTr("Je n’ai rien trouvé.")
                    color: Calme.faint
                    font { family: Calme.font; pixelSize: Theme.scaled(14) }
                }
            }
        }
    }
}
