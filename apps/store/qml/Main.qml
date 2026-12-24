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
        list.positionViewAtBeginning()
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
    onFilterChanged: aurTimer.restart()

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
                list.positionViewAtBeginning()
                event.accepted = true
            }
        }

        TapHandler {
            onTapped: surface.forceActiveFocus()
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.leftMargin: window.width < 700 ? 28 : 56
            anchors.rightMargin: window.width < 700 ? 28 : 56
            anchors.topMargin: 24
            anchors.bottomMargin: 14
            spacing: 0

            // Le fil : « Store », ou « Store › Krita »
            Row {
                Layout.fillWidth: true
                Layout.bottomMargin: 4

                Text {
                    id: home

                    textFormat: Text.PlainText
                    text: qsTr("Store")
                    color: !window.sheetShown ? Theme.textColor : homeHover.hovered ? Theme.mutedTextColor : Theme.subtleTextColor
                    font.pixelSize: 30
                    font.weight: Font.Light

                    Behavior on color {
                        ColorAnimation { duration: Theme.motionNormal }
                    }
                    HoverHandler {
                        id: homeHover
                        enabled: window.sheetShown
                        cursorShape: Qt.PointingHandCursor
                    }
                    TapHandler {
                        enabled: window.sheetShown
                        onTapped: window.sheetId = ""
                    }
                }
                Text {
                    visible: window.sheetShown
                    anchors.baseline: home.baseline
                    text: "  ›  "
                    color: Theme.subtleTextColor
                    font.pixelSize: 18
                }
                Text {
                    visible: window.sheetShown
                    anchors.baseline: home.baseline
                    textFormat: Text.PlainText
                    text: window.sheet.name ?? ""
                    color: Theme.textColor
                    font.pixelSize: 30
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
                        { id: "updates", label: window.store.updateCount > 0
                              ? qsTr("mises à jour · %1").arg(window.store.updateCount) : qsTr("mises à jour") },
                    ]

                    delegate: AbstractButton {
                        id: tab

                        required property var modelData
                        readonly property bool current: !window.sheetShown && window.page === modelData.id

                        padding: 0
                        focusPolicy: Qt.NoFocus
                        Accessible.name: modelData.label
                        onClicked: window.go(modelData.id)

                        contentItem: Text {
                            text: tab.modelData.label
                            color: tab.current || tab.hovered ? Theme.textColor : Theme.mutedTextColor
                            font.pixelSize: Theme.fontBody + 1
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

                // ---------- La liste ----------
                ListView {
                    id: list

                    width: Math.min(parent.width, 800)
                    height: parent.height
                    visible: window.store.ready && !window.sheetShown
                    clip: true
                    model: window.rows
                    boundsBehavior: Flickable.StopAtBounds
                    reuseItems: true
                    ScrollBar.vertical: NScrollBar {}

                    header: ListHeader {
                        width: list.width
                        store: window.store
                        page: window.page
                        category: window.category
                        filter: window.filter
                        set: window.set
                        count: window.rows.length
                        onCategoryChosen: category => {
                            window.category = category
                            list.positionViewAtBeginning()
                        }
                        onOpened: id => window.open(id)
                        onSetOpened: set => window.set = set
                    }

                    delegate: StoreRow {
                        id: appRow

                        required property var modelData

                        width: list.width
                        name: modelData.name
                        kind: modelData.kind
                        info: window.infoOf(modelData)
                        accentInfo: modelData.update && !modelData.busy
                        warnInfo: !modelData.installed && !modelData.busy && (modelData.unverified || modelData.aur)
                        busy: modelData.busy
                        progress: modelData.progress
                        verbs: window.verbsOf(modelData)
                        onOpened: window.open(modelData.id)
                        onVerb: what => window.act(modelData.id, what)
                    }

                    footer: Column {
                        width: list.width

                        // Le système : Nashi OS, par pacman, dans un terminal
                        StoreHeading {
                            visible: window.page === "updates"
                            text: qsTr("le système")
                        }
                        StoreRow {
                            visible: window.page === "updates"
                            width: list.width
                            name: qsTr("Nashi OS")
                            kind: window.store.systemUpdates > 0 ? qsTr("%n paquet(s) d’Arch", "", window.store.systemUpdates)
                                : window.store.systemUpdates === 0 ? qsTr("à jour") : ""
                            info: window.store.systemUpdates > 0 ? qsTr("dans un terminal") : ""
                            verbs: window.store.systemUpdates > 0 ? [{ label: qsTr("mets à jour"), act: "system" }] : []
                            onVerb: window.store.updateSystem()
                        }
                        Text {
                            visible: window.page === "discover" && window.rows.length >= window.listLimit
                            topPadding: 14
                            text: qsTr("et bien d’autres · tape un nom pour les trouver")
                            color: Theme.subtleTextColor
                            font.pixelSize: Theme.fontSmall + 1
                        }
                        Item { width: 1; height: 24 }
                    }
                }

                // ---------- La fiche ----------
                AppSheet {
                    id: sheetView

                    width: Math.min(parent.width, 700)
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
                    color: openHover.hovered ? Theme.textColor : Theme.mutedTextColor
                    font.pixelSize: Theme.fontBody

                    HoverHandler {
                        id: openHover
                        cursorShape: Qt.PointingHandCursor
                    }
                    TapHandler {
                        onTapped: {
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
