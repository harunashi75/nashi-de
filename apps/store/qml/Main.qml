pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiStore

// Store (design/calme/logiciels.html) : le Nashi Store de la maquette 1.3.5
// en Calme. Trois pages en mots (à découvrir, installés, mises à jour),
// des rangées, une fiche par logiciel ; taper cherche, sans champ.
NWindow {
    id: window

    required property var store
    required property var service
    property string initialPage: "discover"
    property string initialApp: ""

    property string page: initialPage
    property string category: "all"
    property string filter: ""
    property string sheetId: initialApp
    // Les logiciels d'un ensemble, à la place de la liste
    property var set: null
    // La nouvelle sous la surface : « Krita est là. »
    property string news: ""
    property bool newsBad: false
    property string newsApp: ""
    // La recette (PKGBUILD) d'un logiciel de l'AUR, dépliée dans la fiche
    property bool recipeShown: false

    // Une autre liste se lit depuis le haut ; la même, mise à jour, reste où elle est
    onSetChanged: list.toTop()
    onPageChanged: list.toTop()

    readonly property int listLimit: 300
    readonly property var rows: {
        if (store.revision < 0)
            return []
        if (page === "installed")
            return store.installedApps(filter)
        if (page === "updates")
            return store.updatableApps(filter)
        if (set)
            return store.setApps(set.id)
        return store.discover(category, filter, listLimit)
    }
    readonly property var sheet: sheetId !== "" && store.revision >= 0 ? store.details(sheetId) : ({})
    readonly property bool sheetShown: sheetId !== "" && sheet.id !== undefined

    function show(where, id, query) {
        page = where === "installed" || where === "updates" ? where : "discover"
        sheetId = id ?? ""
        // « lis la recette », depuis la ligne
        recipeShown = where === "recipe"
        if (recipeShown)
            store.readRecipe(sheetId)
        filter = query ?? ""
        set = null
        if (!visible)
            visible = true
        raise()
        requestActivate()
        surface.forceActiveFocus()
    }

    function go(where) {
        page = where
        sheetId = ""
        set = null
        filter = ""
        list.toTop()
    }

    function open(id) {
        sheetId = id
        recipeShown = false
        sheetView.contentY = 0
    }

    function tell(text, bad, id) {
        news = text
        newsBad = bad
        newsApp = id ?? ""
        newsTimer.restart()
    }

    // Flathub : l'éditeur a prouvé que le paquet est le sien, ou pas. L'AUR :
    // personne ne relit
    function trustOf(app) {
        return app.verified ? qsTr("vérifié") : app.unverified ? qsTr("non vérifié")
            : app.aur ? qsTr("à tes risques") : ""
    }

    // Ce qu'on lit à droite d'une rangée
    function infoOf(app) {
        if (app.busy) {
            const what = app.verb === "remove" ? qsTr("retrait") : app.verb === "update" ? qsTr("mise à jour") : qsTr("installation")
            return app.progress >= 0 ? qsTr("%1 · %2 %").arg(what).arg(Math.round(app.progress * 100)) : what + "…"
        }
        if (app.review)
            return qsTr("recette à lire")
        if (app.update)
            return qsTr("mise à jour")
        if (app.installed)
            return qsTr("installé")
        return [app.sourceLabel, trustOf(app), app.size].filter(x => !!x).join(" · ")
    }

    function verbsOf(app) {
        const verbs = [{ label: qsTr("voir"), act: "see" }]
        if (!app.installed)
            // Plusieurs sources, ou l'AUR : la fiche dit d'abord ce qu'on choisit
            verbs.push({ label: qsTr("installe"), act: app.choice || app.aur ? "choose" : "install" })
        else {
            // Une recette à lire : le oui est dans la fiche, sous ce qui change
            if (app.update && !app.review)
                verbs.push({ label: qsTr("mets à jour"), act: "update" })
            verbs.push({ label: qsTr("ouvre"), act: "launch" })
            verbs.push({ label: qsTr("retire"), act: "remove" })
        }
        return verbs
    }

    // Dans les colonnes : le plus utile d'abord, et « voir » seulement s'il y a
    // la place (le nom ouvre déjà la fiche)
    function cardVerbsOf(app) {
        const verbs = verbsOf(app)
        const see = verbs.shift()
        return app.installed ? verbs : verbs.concat([see])
    }

    // Ce qu'on lit sous un nom ; chez les installés, « installé » n'apprend rien
    function cardInfoOf(app) {
        if (page === "installed" && !app.busy && !app.update && !app.review)
            return [app.sourceLabel, app.size].filter(x => !!x).join(" · ")
        return infoOf(app)
    }

    function act(id, what, source) {
        if (what === "see" || what === "choose")
            open(id)
        else if (what === "install")
            store.install(id, source ?? "")
        else if (what === "launch")
            store.launch(id)
        else if (what === "remove")
            store.remove(id)
        else if (what === "update")
            store.update(id)
    }

    title: sheetShown ? qsTr("%1 — Store").arg(sheet.name) : qsTr("Store")
    headerTitle: false
    iconSource: "qrc:/nashi/icons/org.nashi.Store.svg"
    width: 980
    height: 700
    minimumWidth: 520
    minimumHeight: 420

    // La fenêtre se cache : le Store finit ce qui est en cours, puis s'en va
    onClosing: close => {
        close.accepted = false
        window.visible = false
    }

    Component.onCompleted: surface.forceActiveFocus()

    // Ce qui est tapé se cherche aussi dans l'AUR, une fois la frappe posée
    onFilterChanged: {
        list.toTop()
        aurTimer.restart()
    }

    Timer {
        id: aurTimer
        interval: 450
        onTriggered: {
            if (window.page === "discover" && window.filter.length >= 2)
                window.store.searchAur(window.filter)
        }
    }

    Connections {
        target: window.service

        function onShowRequested(where, id, query) {
            window.show(where, id, query)
        }
    }

    Connections {
        target: window.store

        function onDone(id, verb, ok, message) {
            const app = window.store.details(id)
            const name = app.name ?? id
            if (app.review) {
                // Ce qui change est dans la fiche : elle s'ouvre si on ne lit rien d'autre
                if (window.sheetId === "" && window.store.updatableApps("").length === 1)
                    window.open(id)
                if (window.sheetId !== id)
                    window.tell(message, false)
            } else if (!ok)
                window.tell(message !== "" ? qsTr("%1 : %2").arg(name).arg(message) : qsTr("%1 : ça n’a pas marché.").arg(name), true)
            else if (verb === "install")
                window.tell(qsTr("%1 est là.").arg(name), false, id)
            else if (verb === "update")
                window.tell(qsTr("%1 est à jour.").arg(name), false, id)
            else
                window.tell(qsTr("%1 est retiré. Tes fichiers restent.").arg(name), false)
        }
    }

    Timer {
        id: newsTimer
        interval: window.newsBad ? 12000 : 7000
        onTriggered: window.news = ""
    }

    FocusScope {
        id: surface

        anchors.fill: parent
        focus: true

        Keys.onPressed: event => {
            if (event.key === Qt.Key_Escape) {
                if (window.sheetId !== "")
                    window.sheetId = ""
                else if (window.filter !== "")
                    window.filter = ""
                else if (window.set)
                    window.set = null
                else if (window.page !== "discover")
                    window.go("discover")
                event.accepted = true
            } else if (event.key === Qt.Key_Backspace) {
                if (window.filter !== "")
                    window.filter = window.filter.slice(0, -1)
                else if (window.sheetId !== "")
                    window.sheetId = ""
                event.accepted = true
            } else if (event.text.length === 1 && event.text >= " "
                    && !(event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))) {
                // Taper cherche, d'où qu'on soit
                if (window.page === "updates")
                    window.page = "discover"
                window.sheetId = ""
                window.set = null
                window.filter += event.text
                list.toTop()
                event.accepted = true
            }
        }

        TapHandler {
            onTapped: surface.forceActiveFocus()
        }

        ColumnLayout {
            anchors {
                top: parent.top
                bottom: parent.bottom
                horizontalCenter: parent.horizontalCenter
                topMargin: 24
                bottomMargin: 14
            }
            width: window.pageWidth
            spacing: 0

            // Le fil : « Store », ou « Store › Krita »
            Row {
                Layout.fillWidth: true
                Layout.bottomMargin: 4

                Text {
                    id: home

                    textFormat: Text.PlainText
                    text: qsTr("Store")
                    color: !window.sheetShown ? Theme.textColor : homePress.lit ? Theme.mutedTextColor : Theme.subtleTextColor
                    font.pixelSize: Theme.scaled(30)
                    font.weight: Font.Light

                    Behavior on color {
                        ColorAnimation { duration: Theme.motionNormal }
                    }
                    NPress {
                        id: homePress
                        enabled: window.sheetShown
                        onClicked: window.sheetId = ""
                    }
                }
                Text {
                    visible: window.sheetShown
                    anchors.baseline: home.baseline
                    text: "  ›  "
                    color: Theme.subtleTextColor
                    font.pixelSize: Theme.scaled(18)
                }
                Text {
                    visible: window.sheetShown
                    anchors.baseline: home.baseline
                    textFormat: Text.PlainText
                    text: window.sheet.name ?? ""
                    color: Theme.textColor
                    font.pixelSize: Theme.scaled(30)
                    font.weight: Font.Light
                }
            }

            // Les trois pages, en mots ; ce qu'on tape s'écrit à droite
            RowLayout {
                Layout.fillWidth: true
                Layout.bottomMargin: 26
                spacing: 22

                Repeater {
                    model: [
                        { id: "discover", label: qsTr("à découvrir") },
                        { id: "installed", label: window.store.installedCount > 0
                              ? qsTr("installés · %1").arg(window.store.installedCount) : qsTr("installés") },
                        { id: "updates", label: window.store.totalUpdates > 0
                              ? qsTr("mises à jour · %1").arg(window.store.totalUpdates) : qsTr("mises à jour") },
                    ]

                    delegate: AbstractButton {
                        id: tab

                        required property var modelData
                        readonly property bool current: !window.sheetShown && window.page === modelData.id

                        padding: 0
                        focusPolicy: Qt.TabFocus
                        Accessible.name: modelData.label
                        onClicked: window.go(modelData.id)

                        contentItem: Text {
                            text: tab.modelData.label
                            color: tab.current || tab.hovered || tab.visualFocus ? Theme.textColor : Theme.mutedTextColor
                            font.pixelSize: Theme.scaled(15)
                            font.underline: tab.visualFocus
                        }
                        background: Rectangle {
                            y: parent.height + 3
                            height: 1
                            width: parent.width
                            color: tab.current ? Theme.accentColor : "transparent"
                        }
                    }
                }

                Item { Layout.fillWidth: true }

                Text {
                    textFormat: Text.PlainText
                    text: window.filter !== "" ? qsTr("« %1 »").arg(window.filter)
                        : window.sheetShown ? "" : qsTr("tape pour chercher")
                    color: window.filter !== "" ? Theme.accentColor : Theme.subtleTextColor
                    font.pixelSize: Theme.fontBody
                }
            }

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                Text {
                    visible: !window.store.ready
                    text: qsTr("Le catalogue se charge…")
                    color: Theme.subtleTextColor
                    font.pixelSize: Theme.fontBody
                }

                // ---------- Les colonnes ----------
                // Toute la largeur de la fenêtre : la marge ne doit pas être coupée
                NList {
                    id: list

                    readonly property real page: parent.width
                    readonly property real side: (window.width - page) / 2
                    readonly property int gap: 36
                    readonly property int columns: Math.max(1, Math.min(3,
                        Math.floor((page + gap) / (Theme.scaled(210) + gap))))
                    readonly property bool brief: window.page === "installed" && window.filter === ""

                    // Le logiciel mis en avant n'est pas répété dessous
                    function linesOf(apps, columns, told, lead) {
                        if (told)
                            return []
                        const kept = lead ? apps.filter(app => app.id !== lead) : apps
                        const lines = []
                        for (let i = 0; i < kept.length; i += columns)
                            lines.push(kept.slice(i, i + columns))
                        return lines
                    }

                    x: -side
                    width: window.width
                    height: parent.height
                    visible: window.store.ready && !window.sheetShown
                    clip: true
                    rows: linesOf(window.rows, columns, headerItem?.told ?? false, headerItem?.leading ?? "")
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: NScrollBar {}

                    header: Item {
                        readonly property bool told: head.told
                        readonly property string leading: head.leading

                        width: list.width
                        height: head.height

                        ListHeader {
                            id: head

                            x: list.side
                            width: list.page
                            columns: list.columns
                            gap: list.gap
                            host: window
                            store: window.store
                            page: window.page
                            category: window.category
                            filter: window.filter
                            set: window.set
                            apps: window.rows
                            onCategoryChosen: category => {
                                window.category = category
                                list.toTop()
                            }
                            onOpened: id => window.open(id)
                            onSetOpened: set => window.set = set
                            onUpdateFailed: window.tell(qsTr("Impossible de lancer la mise à jour."), true)
                        }
                    }

                    delegate: Item {
                        id: line

                        required property var modelData

                        width: list.width
                        height: cards.height + 28

                        Row {
                            id: cards

                            x: list.side
                            spacing: list.gap

                            Repeater {
                                model: line.modelData

                                delegate: StoreCard {
                                    required property var modelData

                                    width: (list.page - (list.columns - 1) * list.gap) / list.columns
                                    brief: list.brief
                                    name: modelData.name
                                    sentence: modelData.summary || modelData.kind
                                    info: window.cardInfoOf(modelData)
                                    accentInfo: modelData.update && !modelData.busy
                                    warnInfo: !modelData.installed && !modelData.busy && (modelData.unverified || modelData.aur)
                                    busy: modelData.busy
                                    progress: modelData.progress
                                    verbs: window.cardVerbsOf(modelData)
                                    onOpened: window.open(modelData.id)
                                    onVerb: what => window.act(modelData.id, what)
                                }
                            }
                        }
                    }

                    footer: Column {
                        x: list.side
                        width: list.page

                        Text {
                            visible: window.page === "discover" && window.rows.length >= window.listLimit
                            topPadding: 14
                            text: qsTr("et bien d’autres · tape un nom pour les trouver")
                            color: Theme.subtleTextColor
                            font.pixelSize: Theme.fontSmall
                        }
                        Item { width: 1; height: 24 }
                    }
                }

                // ---------- La fiche ----------
                AppSheet {
                    id: sheetView

                    width: parent.width
                    height: parent.height
                    visible: window.sheetShown
                    app: window.sheet
                    verbs: window.verbsOf(app)
                    info: window.infoOf(app)
                    recipeShown: window.recipeShown
                    onActed: (what, source) => window.act(app.id, what, source)
                    onRecipeToggled: {
                        window.recipeShown = !window.recipeShown
                        if (window.recipeShown)
                            window.store.readRecipe(app.id)
                    }
                    onRecipeAccepted: window.store.acceptRecipe(app.id)
                }
            }

            // La nouvelle, sous la surface
            Row {
                Layout.fillWidth: true
                Layout.topMargin: 8
                Layout.preferredHeight: 20
                spacing: 14
                opacity: window.news !== "" ? 1 : 0

                Behavior on opacity {
                    NumberAnimation { duration: Theme.motionNormal }
                }

                Text {
                    textFormat: Text.PlainText
                    text: window.news
                    color: window.newsBad ? Theme.dangerColor : Theme.textColor
                    font.pixelSize: Theme.fontBody
                }
                Text {
                    visible: window.newsApp !== ""
                    text: qsTr("ouvre")
                    color: openPress.lit ? Theme.textColor : Theme.mutedTextColor
                    font.pixelSize: Theme.fontBody

                    NPress {
                        id: openPress
                        onClicked: {
                            window.store.launch(window.newsApp)
                            window.news = ""
                        }
                    }
                }
            }
        }

        // Au survol, d'où viennent les logiciels
        Text {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 18
            opacity: cornerHover.hovered ? 1 : 0
            text: window.sheetShown ? qsTr("Échap revient")
                : qsTr("Flathub si l’éditeur est vérifié · sinon Arch officiel · l’AUR signalé")
            color: Theme.subtleTextColor
            font.pixelSize: Theme.fontSmall

            Behavior on opacity {
                NumberAnimation { duration: Theme.motionNormal }
            }
        }
        HoverHandler {
            id: cornerHover
        }
    }

}
