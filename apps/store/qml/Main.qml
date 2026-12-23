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
    readonly property bool browsing: page === "discover" && filter === "" && !set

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
        return app.size !== "" ? qsTr("%1 · %2").arg(app.sourceLabel).arg(app.size) : app.sourceLabel
    }

    function verbsOf(app) {
        const verbs = [{ label: qsTr("voir"), act: "see" }]
        if (!app.installed)
            verbs.push({ label: qsTr("installe"), act: "install" })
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
        if (what === "see")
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

                    header: Column {
                        width: list.width
                        spacing: 0

                        // Les catégories, en mots
                        Flow {
                            width: parent.width
                            visible: window.browsing
                            spacing: 18
                            bottomPadding: 22

                            Repeater {
                                model: window.store.categories()

                                delegate: AbstractButton {
                                    id: chip

                                    required property string modelData
                                    readonly property bool current: window.category === modelData

                                    padding: 0
                                    focusPolicy: Qt.NoFocus
                                    onClicked: {
                                        window.category = modelData
                                        list.positionViewAtBeginning()
                                    }
                                    contentItem: Text {
                                        text: window.store.categoryLabel(chip.modelData)
                                        color: chip.current || chip.hovered ? Theme.textColor : Theme.mutedTextColor
                                        font.pixelSize: Theme.fontSmall + 2
                                    }
                                    background: Rectangle {
                                        y: parent.height + 2
                                        height: 1
                                        width: parent.width
                                        color: chip.current ? Theme.lineColor : "transparent"
                                    }
                                }
                            }
                        }

                        // « À essayer · Krita, dessin. »
                        Row {
                            id: hint

                            readonly property var pick: window.store.revision >= 0 ? window.store.pick() : ({})

                            visible: window.browsing && window.category === "all" && pick.id !== undefined
                            bottomPadding: 6
                            spacing: 0

                            Text {
                                text: qsTr("À essayer · ")
                                color: Theme.mutedTextColor
                                font.pixelSize: 17
                                font.weight: Font.Light
                            }
                            Text {
                                textFormat: Text.PlainText
                                text: hint.pick.name ?? ""
                                color: Theme.textColor
                                font.pixelSize: 17
                                font.weight: Font.Light

                                HoverHandler { cursorShape: Qt.PointingHandCursor }
                                TapHandler { onTapped: window.open(hint.pick.id) }
                                Rectangle {
                                    y: parent.height
                                    width: parent.width
                                    height: 1
                                    color: Theme.lineColor
                                }
                            }
                            Text {
                                textFormat: Text.PlainText
                                text: hint.pick.kind ? qsTr(", %1.").arg(hint.pick.kind) : "."
                                color: Theme.mutedTextColor
                                font.pixelSize: 17
                                font.weight: Font.Light
                            }
                        }

                        Label_ {
                            visible: window.browsing && window.category === "all"
                            text: qsTr("les ensembles")
                        }
                        Repeater {
                            model: window.browsing && window.category === "all" && window.store.revision >= 0 ? window.store.sets() : []

                            delegate: StoreRow {
                                required property var modelData

                                width: list.width
                                large: true
                                name: modelData.name
                                kind: modelData.missing > 0 ? qsTr("%n à installer", "", modelData.missing) : qsTr("tout est là")
                                info: modelData.apps
                                verbs: modelData.missing > 0
                                    ? [{ label: qsTr("installe l’ensemble"), act: "install" }, { label: qsTr("voir"), act: "see" }]
                                    : [{ label: qsTr("voir"), act: "see" }]
                                onOpened: window.set = modelData
                                onVerb: what => {
                                    if (what === "install")
                                        window.store.installSet(modelData.id)
                                    else
                                        window.set = modelData
                                }
                            }
                        }

                        Label_ {
                            visible: window.browsing && window.category === "all"
                            text: qsTr("tous les logiciels")
                        }
                        Label_ {
                            visible: !!window.set
                            text: window.set ? qsTr("l’ensemble %1").arg(window.set.name) : ""
                            topPadding: 0
                        }

                        // Les mises à jour : tout d'un mot
                        Row {
                            visible: window.page === "updates" && window.rows.length > 0
                            bottomPadding: 8

                            Text {
                                text: qsTr("%n logiciel(s) · ", "", window.rows.length)
                                color: Theme.mutedTextColor
                                font.pixelSize: 17
                                font.weight: Font.Light
                            }
                            Text {
                                text: qsTr("tout mettre à jour")
                                color: Theme.textColor
                                font.pixelSize: 17
                                font.weight: Font.Light

                                HoverHandler { cursorShape: Qt.PointingHandCursor }
                                TapHandler { onTapped: window.store.updateAll() }
                                Rectangle {
                                    y: parent.height
                                    width: parent.width
                                    height: 1
                                    color: Theme.lineColor
                                }
                            }
                        }

                        Text {
                            visible: window.store.ready && window.rows.length === 0
                            topPadding: 14
                            text: window.page === "updates" ? (window.store.checking ? qsTr("je regarde…") : qsTr("tout est à jour"))
                                : window.page === "installed" ? qsTr("rien d’installé ici")
                                : qsTr("rien pour « %1 » · essaie « navigateur », « dessin », « jeux »").arg(window.filter)
                            color: Theme.subtleTextColor
                            font.pixelSize: Theme.fontBody
                        }
                    }

                    delegate: StoreRow {
                        id: appRow

                        required property var modelData

                        width: list.width
                        name: modelData.name
                        kind: modelData.kind
                        info: window.infoOf(modelData)
                        accentInfo: modelData.update && !modelData.busy
                        busy: modelData.busy
                        progress: modelData.progress
                        verbs: window.verbsOf(modelData)
                        onOpened: window.open(modelData.id)
                        onVerb: what => window.act(modelData.id, what)
                    }

                    footer: Column {
                        width: list.width

                        // Le système : Nashi OS, par pacman, dans un terminal
                        Label_ {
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
                Flickable {
                    id: sheetView

                    width: Math.min(parent.width, 700)
                    height: parent.height
                    visible: window.sheetShown
                    clip: true
                    contentHeight: sheetColumn.implicitHeight + 30
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: NScrollBar {}

                    Column {
                        id: sheetColumn

                        readonly property var app: window.sheet
                        readonly property var other: {
                            const sources = app.sources ?? []
                            return sources.find(s => s.id !== app.source)
                        }
                        readonly property var paragraphs: (app.paragraphs ?? []).filter(p => !p.startsWith("· "))
                        readonly property var features: (app.paragraphs ?? []).filter(p => p.startsWith("· ")).map(p => p.slice(2))

                        width: sheetView.width - 20
                        spacing: 0

                        Text {
                            width: parent.width
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            text: [sheetColumn.app.kind, sheetColumn.app.categoryLabel].filter(x => !!x).join(" · ")
                            color: Theme.mutedTextColor
                            font.pixelSize: Theme.fontBody + 1
                        }
                        Text {
                            width: parent.width
                            topPadding: 2
                            bottomPadding: 24
                            textFormat: Text.PlainText
                            wrapMode: Text.Wrap
                            text: [sheetColumn.app.sourceLabel,
                                   sheetColumn.app.version ? qsTr("version %1").arg(sheetColumn.app.version) : "",
                                   sheetColumn.app.size, sheetColumn.app.license,
                                   sheetColumn.app.verified && sheetColumn.app.source === "flathub" ? qsTr("éditeur vérifié") : ""]
                                .filter(x => !!x).join(" · ")
                            color: Theme.subtleTextColor
                            font.pixelSize: Theme.fontSmall + 1
                        }

                        // Les verbes de la fiche, ou la jauge
                        Row {
                            visible: !sheetColumn.app.busy
                            spacing: 22
                            bottomPadding: 8

                            Repeater {
                                model: sheetColumn.app.busy ? [] : window.verbsOf(sheetColumn.app).filter(v => v.act !== "see")

                                delegate: AbstractButton {
                                    id: sheetVerb

                                    required property var modelData
                                    required property int index

                                    padding: 0
                                    focusPolicy: Qt.NoFocus
                                    Accessible.name: modelData.label
                                    onClicked: window.act(sheetColumn.app.id, modelData.act)

                                    contentItem: Text {
                                        text: sheetVerb.modelData.label
                                        color: sheetVerb.index === 0 || sheetVerb.hovered ? Theme.textColor : Theme.mutedTextColor
                                        font.pixelSize: Theme.fontBody + 2
                                    }
                                    background: Rectangle {
                                        y: parent.height + 3
                                        height: 1
                                        width: parent.width
                                        color: sheetVerb.index === 0 ? Theme.accentColor : Theme.lineColor
                                    }
                                }
                            }
                            Text {
                                visible: !!sheetColumn.app.installed
                                topPadding: 3
                                text: qsTr("installé")
                                color: Theme.subtleTextColor
                                font.pixelSize: Theme.fontSmall + 1
                            }
                        }
                        Column {
                            visible: !!sheetColumn.app.busy
                            spacing: 8
                            bottomPadding: 8

                            Text {
                                text: sheetColumn.app.busy ? window.infoOf(sheetColumn.app) : ""
                                color: Theme.mutedTextColor
                                font.pixelSize: Theme.fontSmall + 1
                            }
                            Rectangle {
                                width: 380
                                height: 1
                                color: Theme.lineColor

                                Rectangle {
                                    height: 1
                                    width: sheetColumn.app.progress >= 0 ? parent.width * sheetColumn.app.progress : parent.width * 0.18
                                    color: Theme.accentColor

                                    Behavior on width {
                                        NumberAnimation { duration: Theme.motionNormal }
                                    }
                                }
                            }
                        }

                        // L'autre source, pour qui la préfère
                        Row {
                            visible: !!sheetColumn.other && !sheetColumn.app.installed && !sheetColumn.app.busy
                            topPadding: 6
                            spacing: 14

                            Text {
                                textFormat: Text.PlainText
                                text: sheetColumn.other
                                    ? [qsTr("Aussi sur %1").arg(sheetColumn.other.label), sheetColumn.other.version, sheetColumn.other.size]
                                        .filter(x => !!x).join(" · ")
                                    : ""
                                color: Theme.subtleTextColor
                                font.pixelSize: Theme.fontSmall + 1
                            }
                            Text {
                                text: sheetColumn.other ? qsTr("installe depuis %1").arg(sheetColumn.other.label) : ""
                                color: otherHover.hovered ? Theme.textColor : Theme.mutedTextColor
                                font.pixelSize: Theme.fontSmall + 1

                                HoverHandler {
                                    id: otherHover
                                    cursorShape: Qt.PointingHandCursor
                                }
                                TapHandler {
                                    onTapped: window.act(sheetColumn.app.id, "install", sheetColumn.other.id)
                                }
                            }
                        }

                        Item { width: 1; height: 26 }

                        // L'AUR : qui l'a écrit, et la recette à lire avant
                        Text {
                            visible: !!sheetColumn.app.notes
                            width: parent.width
                            bottomPadding: 6
                            textFormat: Text.PlainText
                            text: sheetColumn.app.notes ?? ""
                            color: Theme.subtleTextColor
                            font.pixelSize: Theme.fontSmall + 1
                        }
                        Row {
                            visible: !!sheetColumn.app.aur
                            width: parent.width
                            spacing: 8
                            bottomPadding: 18

                            Text {
                                width: Math.min(implicitWidth, parent.width - recipeVerb.width - 8)
                                textFormat: Text.PlainText
                                wrapMode: Text.Wrap
                                text: sheetColumn.app.warning ?? ""
                                color: Theme.warmColor
                                font.pixelSize: 15
                                font.weight: Font.Light
                            }
                            AbstractButton {
                                id: recipeVerb

                                padding: 0
                                focusPolicy: Qt.NoFocus
                                Accessible.name: recipeLabel.text
                                onClicked: {
                                    window.recipeShown = !window.recipeShown
                                    if (window.recipeShown)
                                        window.store.readRecipe(sheetColumn.app.id)
                                }

                                contentItem: Text {
                                    id: recipeLabel

                                    text: window.recipeShown ? qsTr("cache la recette") : qsTr("lis la recette")
                                    color: Theme.warmColor
                                    font.pixelSize: 15
                                    font.weight: Font.Light
                                }
                                background: Rectangle {
                                    y: parent.height + 2
                                    height: 1
                                    width: parent.width
                                    color: Theme.warmColor
                                    opacity: recipeVerb.hovered ? 0.9 : 0.4
                                }
                            }
                        }
                        // La recette a changé depuis la dernière fois : à lire
                        // avant de mettre à jour
                        Column {
                            id: review

                            visible: !!sheetColumn.app.review
                            width: parent.width
                            spacing: 10
                            bottomPadding: 26

                            Text {
                                width: parent.width
                                textFormat: Text.PlainText
                                wrapMode: Text.Wrap
                                text: sheetColumn.app.recipeKnown
                                    ? qsTr("Sa recette a changé depuis la dernière fois. Voici ce qui change ; rien ne se construit sans ton oui.")
                                    : qsTr("Je n’ai encore jamais construit cette recette. La voici en entier ; rien ne se construit sans ton oui.")
                                color: Theme.textColor
                                lineHeight: 1.35
                                font.pixelSize: 15
                                font.weight: Font.Light
                            }
                            Repeater {
                                model: sheetColumn.app.recipeChanges ?? []

                                delegate: Column {
                                    id: changedFile

                                    required property var modelData

                                    width: review.width
                                    topPadding: 8
                                    spacing: 6

                                    Text {
                                        width: parent.width
                                        textFormat: Text.PlainText
                                        wrapMode: Text.WrapAnywhere
                                        text: [changedFile.modelData.name, changedFile.modelData.note].filter(x => !!x).join(" · ")
                                        color: Theme.mutedTextColor
                                        font.pixelSize: Theme.fontSmall + 1
                                    }
                                    Repeater {
                                        model: changedFile.modelData.blocks

                                        delegate: Text {
                                            required property var modelData

                                            x: 16
                                            width: changedFile.width - 16
                                            textFormat: Text.PlainText
                                            wrapMode: Text.WrapAnywhere
                                            text: modelData.text
                                            color: modelData.kind === "added" ? Theme.accentColor
                                                : modelData.kind === "removed" ? Theme.dangerColor
                                                : modelData.kind === "new" ? Theme.mutedTextColor : Theme.subtleTextColor
                                            lineHeight: 1.35
                                            font.family: "monospace"
                                            font.pixelSize: 13
                                        }
                                    }
                                }
                            }
                            AbstractButton {
                                id: acceptVerb

                                padding: 0
                                topPadding: 10
                                focusPolicy: Qt.NoFocus
                                Accessible.name: acceptLabel.text
                                onClicked: window.store.acceptRecipe(sheetColumn.app.id)

                                contentItem: Text {
                                    id: acceptLabel

                                    text: qsTr("j’ai lu, mets à jour")
                                    color: Theme.textColor
                                    font.pixelSize: Theme.fontBody + 2
                                }
                                background: Rectangle {
                                    y: parent.height + 3
                                    height: 1
                                    width: parent.width
                                    color: Theme.accentColor
                                    opacity: acceptVerb.hovered ? 1 : 0.6
                                }
                            }
                        }
                        Item {
                            visible: !!sheetColumn.app.aur && window.recipeShown
                            width: parent.width
                            height: recipeText.implicitHeight + 8 + 18

                            Rectangle {
                                width: 1
                                height: parent.height - 18
                                color: Theme.lineColor
                            }
                            Text {
                                id: recipeText

                                x: 16
                                y: 4
                                width: parent.width - 16
                                textFormat: Text.PlainText
                                wrapMode: Text.WrapAnywhere
                                text: sheetColumn.app.recipeRead ? sheetColumn.app.recipe : qsTr("je lis la recette…")
                                color: Theme.mutedTextColor
                                lineHeight: 1.35
                                font.family: "monospace"
                                font.pixelSize: 13
                            }
                        }

                        Repeater {
                            model: sheetColumn.paragraphs

                            delegate: Text {
                                required property string modelData

                                width: sheetColumn.width
                                bottomPadding: 16
                                textFormat: Text.PlainText
                                wrapMode: Text.Wrap
                                text: modelData
                                color: Theme.textColor
                                opacity: 0.9
                                lineHeight: 1.45
                                font.pixelSize: 16
                                font.weight: Font.Light
                            }
                        }

                        Label_ {
                            visible: (sheetColumn.app.permissions ?? []).length > 0
                            text: qsTr("ce qu’il peut toucher")
                        }
                        Repeater {
                            model: sheetColumn.app.permissions ?? []

                            delegate: Item {
                                id: permission

                                required property var modelData

                                width: sheetColumn.width
                                height: 40

                                Text {
                                    anchors.left: parent.left
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: permission.modelData.what
                                    color: Theme.mutedTextColor
                                    font.pixelSize: Theme.fontBody + 1
                                }
                                Text {
                                    anchors.right: parent.right
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: permission.modelData.reach
                                    color: permission.modelData.wide ? Theme.warmColor
                                        : permission.modelData.none ? Theme.subtleTextColor : Theme.textColor
                                    font.pixelSize: Theme.fontBody + 1
                                }
                                Rectangle {
                                    anchors.bottom: parent.bottom
                                    width: parent.width
                                    height: 1
                                    color: Theme.lineColor
                                }
                            }
                        }

                        Label_ {
                            visible: sheetColumn.features.length > 0
                            text: qsTr("ce qu’il sait faire")
                        }
                        Repeater {
                            model: sheetColumn.features

                            delegate: Item {
                                id: feature

                                required property string modelData

                                width: sheetColumn.width
                                height: Math.max(40, featureText.implicitHeight + 18)

                                Text {
                                    id: featureText

                                    anchors.verticalCenter: parent.verticalCenter
                                    width: parent.width
                                    textFormat: Text.PlainText
                                    wrapMode: Text.Wrap
                                    text: feature.modelData
                                    color: Theme.textColor
                                    font.pixelSize: Theme.fontBody + 1
                                }
                                Rectangle {
                                    anchors.bottom: parent.bottom
                                    width: parent.width
                                    height: 1
                                    color: Theme.lineColor
                                }
                            }
                        }

                        Text {
                            visible: !!sheetColumn.app.developer
                            topPadding: 26
                            textFormat: Text.PlainText
                            text: qsTr("par %1").arg(sheetColumn.app.developer ?? "")
                            color: Theme.subtleTextColor
                            font.pixelSize: Theme.fontSmall + 1
                        }
                    }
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
                : qsTr("Flathub d’abord · Arch pour ce qui touche au système · l’AUR signalé")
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

    // Un intertitre, petit, en capitales espacées
    component Label_: Text {
        width: parent ? parent.width : 0
        topPadding: 30
        bottomPadding: 6
        font.pixelSize: 10
        font.letterSpacing: 2.4
        font.capitalization: Font.AllUppercase
        color: Theme.subtleTextColor
    }
}
