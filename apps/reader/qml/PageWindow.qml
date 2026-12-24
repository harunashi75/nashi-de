pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Pdf
import NashiKit
import NashiReader

NWindow {
    id: window

    required property url initialDocument
    readonly property var openItems: pdf && pdf.source.toString() !== "" ? [pdf.source] : []

    property PdfDocument pdf: blankDocument
    readonly property bool loaded: window.pdf.status === PdfDocument.Ready
    readonly property bool failed: window.pdf.status === PdfDocument.Error
    property bool locked: false
    readonly property var view: viewLoader.item
    readonly property string fileName: decodeURIComponent(window.pdf.source.toString().split("/").pop())
    // « width » et « page » suivent la taille de la fenêtre ; « » : zoom libre
    property string fitMode: ""
    property bool sidebarOpen: false
    property bool passwordRefused: false
    // Coché (par défaut) : glisser sélectionne le texte, et la phrase
    // choisie reçoit ses verbes ; le clic droit et la molette font défiler.
    // Décoché : glisser (clic gauche) fait défiler.
    property bool textSelection: true
    property bool searchOpen: false
    // La table interne de PdfMultiPageView, que Qt n'expose pas
    readonly property Flickable table: view ? Array.from(view.children).find(
        child => child.columnWidthProvider !== undefined) ?? null : null
    // Page pas plus large que la vue : aucun défilement horizontal
    readonly property bool fitsWidth: {
        if (!table || !loaded)
            return false
        const turned = view.pageRotation % 180 !== 0
        return (turned ? window.pdf.maxPageHeight : window.pdf.maxPageWidth) * view.renderScale <= view.width
    }
    property string notice: ""
    property bool noticeIsError: false
    onFitsWidthChanged: Qt.callLater(lockHorizontal)

    function lockHorizontal() {
        if (!table || !fitsWidth)
            return
        const centered = table.originX + Math.max(0, table.contentWidth - table.width) / 2
        if (Math.abs(table.contentX - centered) > 0.5)
            table.contentX = centered
    }

    Binding {
        when: window.table !== null
        target: window.table
        property: "flickableDirection"
        value: window.fitsWidth ? Flickable.VerticalFlick : Flickable.HorizontalAndVerticalFlick
    }
    Binding {
        when: window.table !== null
        target: window.table
        // La souris passe par notre geste ; molette et tactile restent
        property: "acceptedButtons"
        value: Qt.NoButton
    }
    // Les sauts de page et la recherche déplacent aussi la vue de côté
    Connections {
        target: window.table
        function onContentXChanged() { Qt.callLater(window.lockHorizontal) }
        function onContentWidthChanged() { Qt.callLater(window.lockHorizontal) }
        function onWidthChanged() { Qt.callLater(window.lockHorizontal) }
    }

    Timer {
        id: dismissNotice
        interval: 6000
        onTriggered: window.notice = ""
    }
    // 100 % : un point PDF (1/72 de pouce) sur 96/72 pixel logique
    readonly property real actualSize: 96 / 72

    function open(url) {
        if (url.toString() === "")
            return
        // Une image ou un film : dans sa propre surface
        if (ReaderFiles.others([url], "page").length > 0) {
            ReaderFiles.route([url])
            return
        }
        rememberPage()
        restored = false
        passwordDialog.close()
        passwordRefused = false
        locked = false
        fitMode = ""
        searchField.text = ""
        searchOpen = false
        verbs.hide()
        const previous = pdf
        pdf = blankDocument
        if (previous !== blankDocument)
            previous.destroy(1000)
        pdf = documentComponent.createObject(window)
        pdf.source = url
    }

    // La page où l'on en était : gardée seulement une fois retrouvée, sinon
    // l'ouverture à la page 1 l'effacerait
    property bool restored: false

    function rememberPage() {
        if (restored && loaded && view)
            Positions.setPage(pdf.source, view.currentPage)
    }

    Timer {
        id: resumePage
        interval: 250
        onTriggered: {
            if (!window.view)
                return
            const page = Positions.page(window.pdf.source)
            if (page > 0)
                window.goToPage(page)
            window.restored = true
        }
    }

    Timer {
        id: savePage
        interval: 800
        onTriggered: window.rememberPage()
    }

    onClosing: rememberPage()

    function applyFit() {
        if (!view || !loaded || fitMode === "")
            return
        const width = view.width - 28
        if (fitMode === "width") {
            view.scaleToWidth(width, view.height)
            return
        }
        // scaleToPage de Qt se trompe sur une page pivotée
        const page = pdf.pagePointSize(0)
        const turned = view.pageRotation % 180 !== 0
        view.renderScale = Math.min(width / (turned ? page.height : page.width),
            (view.height - 12) / (turned ? page.width : page.height))
    }

    function rotate() {
        view.pageRotation = (view.pageRotation + 90) % 360
        Qt.callLater(() => {
            applyFit()
            Qt.callLater(relayout)
        })
    }

    // La vue de Qt calcule sa largeur avant d'avoir la nouvelle échelle
    // ou rotation : refaire la mise en page ensuite
    function relayout() {
        if (!table)
            return
        table.forceLayout()
        lockHorizontal()
    }

    Connections {
        target: window.view
        function onRenderScaleChanged() { Qt.callLater(window.relayout) }
    }

    function setFit(mode) {
        fitMode = mode
        applyFit()
    }

    function zoom(factor) {
        if (!view || !loaded)
            return
        fitMode = ""
        view.renderScale = Math.max(0.2, Math.min(8, view.renderScale * factor))
        corner.flash()
    }

    function actualZoom() {
        if (!view || !loaded)
            return
        fitMode = ""
        view.renderScale = actualSize
    }

    function openSearch() {
        if (!loaded)
            return
        searchOpen = true
        searchField.forceActiveFocus()
        searchField.selectAll()
    }

    function closeSearch() {
        searchField.text = ""
        searchOpen = false
    }

    // Les verbes de la phrase choisie
    readonly property int shownPage: view ? view.currentPage + 1 : 1

    function act(word) {
        const text = view ? view.selectedText.trim() : ""
        if (text === "")
            return
        if (word === qsTr("copie")) {
            copySelection()
            say(qsTr("Copié."))
        } else if (word === qsTr("cite")) {
            copyText(qsTr("« %1 » (%2, p. %3)").arg(text.replace(/\s+/g, " "))
                .arg(fileName.replace(/\.pdf$/i, "")).arg(shownPage))
            say(qsTr("Citation copiée : %1, p. %2.").arg(fileName.replace(/\.pdf$/i, "")).arg(shownPage))
        } else if (word === qsTr("cherche")) {
            searchOpen = true
            searchFor(text.replace(/\s+/g, " ").slice(0, 80))
        }
    }

    function say(text) {
        notice = text
        noticeIsError = false
        dismissNotice.restart()
    }

    // Recherche demandée de l'extérieur (barre « Demande ») : la première
    // occurrence est affichée une fois la recherche faite
    function searchFor(text) {
        searchOpen = true
        searchField.text = text
        firstResult.restart()
    }

    Timer {
        id: firstResult
        interval: 400
        onTriggered: {
            if (!window.view || window.view.searchModel.count === 0)
                return
            const result = window.view.searchModel.resultAtIndex(0)
            if (result)
                window.view.goToLocation(result.page, result.location, window.view.renderScale)
            else
                window.findNext(false)
        }
    }

    PdfRemote {
        fileName: window.loaded ? window.fileName : ""
        pageCount: window.loaded ? window.pdf.pageCount : 0
        currentPage: window.loaded && window.view ? window.view.currentPage + 1 : 0
        onGoToPageRequested: page => {
            window.goToPage(page - 1)
            window.requestActivate()
        }
        onSearchRequested: text => {
            window.searchFor(text)
            window.requestActivate()
        }
    }

    // Le contrôle éphémère du bureau (« page ») : où l'on en est dans le
    // document, et la page d'avant ou d'après
    AppControls {
        name: "page"
        title: qsTr("Page")
        active: window.active
        parts: window.loaded && window.view && window.pdf.pageCount > 1 ? [
            {
                type: "level",
                id: "position",
                label: qsTr("Page"),
                value: Math.round(100 * window.view.currentPage / (window.pdf.pageCount - 1)),
                text: qsTr("%1 sur %2").arg(window.view.currentPage + 1).arg(window.pdf.pageCount),
                set: "page"
            },
            {
                type: "info",
                id: "turn",
                label: qsTr("tourner"),
                text: window.fileName,
                actions: [
                    { label: qsTr("précédente"), kind: "turn", value: "-1" },
                    { label: qsTr("suivante"), kind: "turn", value: "1" }
                ]
            }
        ] : []
        onActivated: (kind, value) => {
            const last = window.pdf.pageCount - 1
            if (kind === "page")
                window.goToPage(Math.round(last * Number(value) / 100))
            else if (kind === "turn")
                window.goToPage(Math.max(0, Math.min(last, window.view.currentPage + Number(value))))
        }
    }

    function read(page) {
        Qt.callLater(goToPage, page)
    }

    function goToPage(page) {
        if (view && loaded)
            // Avec le zoom actuel : goToPage reprendrait celui, périmé,
            // de l'historique de navigation de Qt
            view.goToLocation(Math.max(0, Math.min(window.pdf.pageCount - 1, page)),
                Qt.point(-1, -1), view.renderScale)
    }

    // copySelectionToClipboard() de Qt ne regarde que la page au centre
    // de la vue : copier le texte retenu, quelle que soit sa page
    function copySelection() {
        if (view && view.selectedText !== "")
            copyText(view.selectedText)
    }

    function copyText(text) {
        clipboardProxy.text = text
        clipboardProxy.selectAll()
        clipboardProxy.copy()
        clipboardProxy.clear()
    }

    // Sous Wayland, Qt peut présenter la souris comme un pavé tactile.
    // La sélection de PdfMultiPageView n'accepte que souris et stylet :
    // l'ouvrir aussi au pavé tactile, page par page
    function acceptTouchPad() {
        if (!table)
            return
        const mouseOnly = PointerDevice.Mouse | PointerDevice.Stylus
        for (const page of table.contentItem.children) {
            // Les gestionnaires sont dans la feuille, enfant de la case
            for (const paper of page.children) {
                for (const handler of paper.resources) {
                    if (handler.acceptedDevices === mouseOnly)
                        handler.acceptedDevices = mouseOnly | PointerDevice.TouchPad
                }
            }
        }
    }

    onTableChanged: Qt.callLater(acceptTouchPad)

    // Les pages sont créées au fil du défilement
    Connections {
        target: window.table?.contentItem ?? null
        function onChildrenChanged() { Qt.callLater(window.acceptTouchPad) }
    }

    function findNext(backwards) {
        if (!view || view.searchModel.count === 0)
            return
        if (backwards)
            view.searchBack()
        else
            view.searchForward()
    }

    function toggleMenu(button) {
        if (menu.visible) {
            menu.close()
            return
        }
        menu.parent = button
        menu.x = button.width - menu.width
        menu.y = button.height + 8
        menu.open()
    }

    title: loaded ? qsTr("%1 — Lecteur").arg(fileName) : qsTr("Lecteur")
    iconSource: "qrc:/nashi/icons/org.nashi.Reader.svg"
    width: 920
    height: 720
    minimumWidth: 620
    minimumHeight: 420
    visible: true

    // La sélection de texte de la vue PDF suit la couleur de surbrillance
    palette.highlight: Theme.accentColor

    Component.onCompleted: open(initialDocument)

    // Un objet document par ouverture : aucun état (mot de passe, erreur)
    // ne passe d'un fichier à l'autre, et rouvrir relit le fichier
    PdfDocument { id: blankDocument }

    Component {
        id: documentComponent

        PdfDocument {
            id: opened

            onPasswordRequired: {
                window.locked = true
                window.passwordRefused = password !== ""
                passwordField.text = ""
                // Après la fermeture éventuelle de la saisie précédente
                Qt.callLater(passwordDialog.open)
            }
            onStatusChanged: if (opened.status === PdfDocument.Ready) Qt.callLater(window.applyFit)
        }
    }

    // Seul accès au presse-papiers depuis QML
    TextEdit {
        id: clipboardProxy
        visible: false
        textFormat: TextEdit.PlainText
    }

    PdfOpenDialog {
        id: fileDialog

        anchors.centerIn: Overlay.overlay
        width: Math.min(640, window.width - 40)
        height: Math.min(500, window.height - 40)
        onFileChosen: file => window.open(file)
    }

    PdfPrintDialog {
        id: printDialog

        anchors.centerIn: Overlay.overlay
        width: 360
        file: window.pdf.source
        locked: window.locked
        onReported: (success, message) => {
            window.notice = message
            window.noticeIsError = !success
            dismissNotice.restart()
        }
    }

    NDialog {
        id: passwordDialog

        anchors.centerIn: Overlay.overlay
        width: 360
        modal: true
        title: qsTr("Document protégé")
        standardButtons: Dialog.Ok | Dialog.Cancel
        onOpened: passwordField.forceActiveFocus()
        // Changer le mot de passe fait relire le document par Qt
        onAccepted: window.pdf.password = passwordField.text

        contentItem: ColumnLayout {
            spacing: 8

            Text {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: window.passwordRefused ? qsTr("Mot de passe incorrect.") : qsTr("Saisissez le mot de passe du document.")
                color: window.passwordRefused ? Theme.dangerColor : Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }

            NTextField {
                id: passwordField

                Layout.fillWidth: true
                echoMode: TextInput.Password
                Accessible.name: qsTr("Mot de passe")
                onAccepted: passwordDialog.accept()
            }
        }
    }

    Shortcut { sequences: [StandardKey.Open]; onActivated: fileDialog.open() }
    Shortcut { sequences: [StandardKey.Print]; enabled: window.loaded; onActivated: printDialog.open() }
    Shortcut { sequences: [StandardKey.Quit, StandardKey.Close]; onActivated: window.close() }
    Shortcut { sequences: [StandardKey.Find]; enabled: window.loaded; onActivated: window.openSearch() }
    Shortcut { sequences: [StandardKey.FindNext]; onActivated: window.findNext(false) }
    Shortcut { sequences: [StandardKey.FindPrevious]; onActivated: window.findNext(true) }
    Shortcut { sequences: [StandardKey.Copy]; onActivated: window.copySelection() }
    Shortcut { sequences: [StandardKey.ZoomIn, "Ctrl+="]; onActivated: window.zoom(1.2) }
    Shortcut { sequences: [StandardKey.ZoomOut]; onActivated: window.zoom(1 / 1.2) }
    Shortcut { sequence: "Ctrl+0"; onActivated: window.actualZoom() }
    Shortcut { sequence: "F9"; onActivated: window.sidebarOpen = !window.sidebarOpen }
    Shortcut { sequence: "PgDown"; onActivated: { window.goToPage(window.view.currentPage + 1); corner.flash() } }
    Shortcut { sequence: "PgUp"; onActivated: { window.goToPage(window.view.currentPage - 1); corner.flash() } }
    Shortcut { sequence: "Ctrl+Home"; onActivated: window.goToPage(0) }
    Shortcut { sequence: "Ctrl+End"; onActivated: window.goToPage(window.pdf.pageCount - 1) }
    Shortcut { sequences: [StandardKey.Back]; onActivated: window.view?.back() }
    Shortcut { sequences: [StandardKey.Forward]; onActivated: window.view?.forward() }

    headerItems: [
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu du Lecteur")
            onClicked: window.toggleMenu(menuButton)
        }
    ]

    component MenuEntry: NMenuItem {
        Layout.fillWidth: true
        onClicked: menu.close()
    }

    // Ce qui ne sert pas à chaque page : des mots, rangés sous « menu »
    Popup {
        id: menu

        width: WindowMetrics.MenuWidth + 20
        margins: 8
        padding: 10
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        background: Rectangle {
            radius: Theme.radiusMenu
            color: Theme.panelColor
            border.color: Theme.lineColor
        }

        contentItem: ColumnLayout {
            spacing: 2

            Text {
                Layout.fillWidth: true
                Layout.bottomMargin: 6
                leftPadding: 8
                rightPadding: 8
                textFormat: Text.PlainText
                elide: Text.ElideMiddle
                text: window.loaded
                    ? window.fileName + " · " + qsTr("%n page(s)", "", window.pdf.pageCount)
                    : qsTr("Aucun fichier")
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }

            MenuEntry {
                text: qsTr("Ouvrir…")
                onClicked: fileDialog.open()
            }
            MenuEntry {
                enabled: window.loaded
                text: qsTr("Chercher")
                onClicked: window.openSearch()
            }
            MenuEntry {
                enabled: window.loaded
                text: qsTr("Les pages")
                checkable: true
                checked: window.sidebarOpen
                onClicked: {
                    window.sidebarOpen = !window.sidebarOpen
                    checked = Qt.binding(() => window.sidebarOpen)
                }
            }
            MenuEntry {
                enabled: window.loaded
                text: qsTr("Ajuster à la largeur")
                checkable: true
                checked: window.fitMode === "width"
                onClicked: {
                    window.setFit("width")
                    // Le clic inverse la coche : rétablir la liaison
                    checked = Qt.binding(() => window.fitMode === "width")
                }
            }
            MenuEntry {
                enabled: window.loaded
                text: qsTr("Page entière")
                checkable: true
                checked: window.fitMode === "page"
                onClicked: {
                    window.setFit("page")
                    checked = Qt.binding(() => window.fitMode === "page")
                }
            }
            MenuEntry {
                enabled: window.loaded
                text: qsTr("Taille réelle")
                onClicked: window.actualZoom()
            }
            MenuEntry {
                enabled: window.loaded
                text: qsTr("Pivoter d’un quart de tour")
                onClicked: window.rotate()
            }
            MenuEntry {
                enabled: window.loaded
                text: qsTr("Glisser sélectionne le texte")
                checkable: true
                checked: window.textSelection
                onClicked: {
                    window.textSelection = !window.textSelection
                    checked = Qt.binding(() => window.textSelection)
                }
            }
            MenuEntry {
                enabled: window.loaded
                text: qsTr("Imprimer…")
                onClicked: printDialog.open()
            }
        }
    }

    // ============================================================
    // La page, seule sur le papier
    // ============================================================

    Item {
        id: surface

        anchors.fill: parent
        visible: window.loaded

        HoverHandler { id: surfaceHover }

        RowLayout {
            anchors.fill: parent
            spacing: 0

            PdfSidebar {
                Layout.preferredWidth: 180
                Layout.fillHeight: true
                Layout.margins: 10
                visible: window.sidebarOpen
                document: window.pdf
                currentPage: window.view ? window.view.currentPage : 0
                onPageRequested: page => window.goToPage(page)
            }

            // La vue est recréée à chaque document : PdfMultiPageView
            // garde sinon la mise en page du précédent
            Loader {
                id: viewLoader

                Layout.fillWidth: true
                Layout.fillHeight: true
                active: window.loaded

                // Glisser fait défiler, y compris sur la page, où la
                // sélection de Qt capterait sinon le geste. Les clics
                // (liens) passent toujours.
                DragHandler {
                    property point start

                    enabled: window.table !== null
                    target: null
                    acceptedButtons: window.textSelection ? Qt.RightButton
                        : Qt.LeftButton | Qt.RightButton
                    acceptedDevices: PointerDevice.Mouse | PointerDevice.Stylus
                        | PointerDevice.TouchPad
                    grabPermissions: PointerHandler.CanTakeOverFromAnything
                    onActiveChanged: {
                        if (active) {
                            verbs.hide()
                            start = Qt.point(window.table.contentX, window.table.contentY)
                        } else if (window.table) {
                            window.table.returnToBounds()
                        }
                    }
                    onActiveTranslationChanged: {
                        if (!active)
                            return
                        const table = window.table
                        const maxY = table.originY + Math.max(0, table.contentHeight - table.height)
                        table.contentY = Math.max(table.originY,
                            Math.min(maxY, start.y - activeTranslation.y))
                        if (!window.fitsWidth) {
                            const maxX = table.originX + Math.max(0, table.contentWidth - table.width)
                            table.contentX = Math.max(table.originX,
                                Math.min(maxX, start.x - activeTranslation.x))
                        }
                    }
                }

                // Où est le pointeur : les verbes se posent là où la
                // sélection s'achève
                PointHandler {
                    id: pointer

                    property point last

                    acceptedButtons: Qt.LeftButton
                    acceptedDevices: PointerDevice.Mouse | PointerDevice.Stylus
                        | PointerDevice.TouchPad
                    onPointChanged: if (active) last = point.position
                    onActiveChanged: {
                        if (active)
                            verbs.hide()
                        else
                            settle.restart()
                    }
                }

                HoverHandler {
                    cursorShape: window.textSelection ? Qt.IBeamCursor
                        : Qt.OpenHandCursor
                }

                sourceComponent: PdfMultiPageView {
                    document: window.pdf
                    searchString: searchField.text
                    onWidthChanged: Qt.callLater(window.applyFit)
                    onHeightChanged: Qt.callLater(window.applyFit)
                    onCurrentPageChanged: {
                        verbs.hide()
                        savePage.restart()
                    }
                    // Un document s'ouvre en taille réelle
                    Component.onCompleted: {
                        Qt.callLater(window.actualZoom)
                        resumePage.restart()
                    }
                }
            }
        }

        // La sélection achevée reçoit ses verbes, près d'elle
        Timer {
            id: settle

            interval: 120
            onTriggered: {
                if (!window.view || window.view.selectedText.trim() === "") {
                    verbs.hide()
                    return
                }
                const at = viewLoader.mapToItem(surface, pointer.last.x, pointer.last.y)
                verbs.showAt(at.x - 40, at.y + 18)
            }
        }

        NVerbs {
            id: verbs

            words: [qsTr("copie"), qsTr("cite"), qsTr("cherche")]
            onChosen: word => window.act(word)
        }

        // La recherche n'existe que demandée (Ctrl+F) : un trait, en haut
        Row {
            anchors {
                top: parent.top
                topMargin: 10
                horizontalCenter: parent.horizontalCenter
            }
            spacing: 14
            opacity: window.searchOpen ? 1 : 0
            visible: opacity > 0

            Behavior on opacity {
                NumberAnimation { duration: Theme.motionNormal }
            }

            NTextField {
                id: searchField

                width: 260
                placeholderText: qsTr("cherche dans le document")
                Accessible.name: qsTr("Rechercher dans le document")
                onAccepted: window.findNext(false)
                Keys.onEscapePressed: window.closeSearch()
                Keys.onUpPressed: window.findNext(true)
                Keys.onDownPressed: window.findNext(false)
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                visible: searchField.text !== ""
                text: !window.view || window.view.searchModel.count === 0 ? qsTr("rien")
                    : qsTr("%1 sur %2 · ↑ ↓").arg(window.view.searchModel.currentResult + 1)
                        .arg(window.view.searchModel.count)
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }
        }

        // Où l'on en est, au survol
        NCorner {
            id: corner

            anchors {
                right: parent.right
                bottom: parent.bottom
                rightMargin: 24
                bottomMargin: 16
            }
            width: Math.min(implicitWidth, surface.width - 48)
            hovered: surfaceHover.hovered && !verbs.shown
            text: {
                if (!window.view)
                    return ""
                const count = window.pdf.pageCount
                let words = window.shownPage + " / " + count
                const zoom = Math.round(window.view.renderScale / window.actualSize * 100)
                if (zoom !== 100)
                    words += " · " + zoom + " %"
                if (count > 1)
                    words += " · " + qsTr("défile, ou dis « page %1 »").arg(Math.ceil(count / 2))
                return words
            }
        }

        // Ce que le Lecteur vient de faire (copié, imprimé…)
        Text {
            anchors {
                left: parent.left
                bottom: parent.bottom
                leftMargin: 24
                bottomMargin: 16
            }
            width: Math.min(implicitWidth, surface.width / 2)
            opacity: window.notice !== "" ? 1 : 0
            visible: opacity > 0
            textFormat: Text.PlainText
            elide: Text.ElideRight
            text: window.notice
            color: window.noticeIsError ? Theme.dangerColor : Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall

            Behavior on opacity {
                NumberAnimation { duration: Theme.motionNormal }
            }
        }
    }

    // Rien à lire : une phrase, et « ouvrir… »
    Column {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: -20
        width: parent.width - 80
        visible: !window.loaded && (window.failed || window.locked)
        spacing: 18

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: window.locked ? qsTr("Ce document est protégé.")
                : qsTr("Le Lecteur n’arrive pas à ouvrir ce document.")
            color: Theme.textColor
            font.pixelSize: Theme.scaled(22)
            font.weight: Font.Light
        }
        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WrapAnywhere
            textFormat: Text.PlainText
            text: window.fileName
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontBody
        }
        NButton {
            anchors.horizontalCenter: parent.horizontalCenter
            text: window.locked ? qsTr("mot de passe…") : qsTr("ouvrir…")
            onClicked: window.locked ? passwordDialog.open() : fileDialog.open()
        }
    }

    DropArea {
        anchors.fill: parent
        keys: ["text/uri-list"]
        onDropped: drop => {
            if (drop.urls.length > 0) {
                window.open(drop.urls[0])
                drop.accept()
            }
        }
    }
}
