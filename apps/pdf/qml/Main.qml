pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Pdf
import NashiKit
import NashiPdf

NWindow {
    id: window

    required property url initialDocument

    // Les pages en horizon ; faux quand on lit
    property bool horizon: true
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
    // Décoché : glisser fait défiler ; coché : glisser (clic gauche)
    // sélectionne le texte et le clic droit continue de faire défiler
    property bool textSelection: false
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
        passwordDialog.close()
        passwordRefused = false
        locked = false
        fitMode = ""
        searchField.text = ""
        const previous = pdf
        pdf = blankDocument
        if (previous !== blankDocument)
            previous.destroy(1000)
        pdf = documentComponent.createObject(window)
        pdf.source = url
    }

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
    }

    function actualZoom() {
        if (!view || !loaded)
            return
        fitMode = ""
        view.renderScale = actualSize
    }

    // Recherche demandée de l'extérieur (barre « Demande ») : la première
    // occurrence est affichée une fois la recherche faite
    function searchFor(text) {
        horizon = false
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

    function read(page) {
        horizon = false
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
        if (!view || view.selectedText === "")
            return
        clipboardProxy.text = view.selectedText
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

    title: loaded ? fileName + " — Nashi PDF" : "Nashi PDF"
    iconSource: "qrc:/nashi/icons/org.nashi.PDF.svg"
    glyphSource: "qrc:/qt/qml/NashiKit/icons/app-pdf.svg"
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
    Shortcut {
        sequences: [StandardKey.Find]
        enabled: window.loaded
        onActivated: { searchField.forceActiveFocus(); searchField.selectAll() }
    }
    Shortcut { sequences: [StandardKey.FindNext]; onActivated: window.findNext(false) }
    Shortcut { sequences: [StandardKey.FindPrevious]; onActivated: window.findNext(true) }
    Shortcut { sequences: [StandardKey.Copy]; onActivated: window.copySelection() }
    Shortcut { sequences: [StandardKey.ZoomIn, "Ctrl+="]; onActivated: window.zoom(1.2) }
    Shortcut { sequences: [StandardKey.ZoomOut]; onActivated: window.zoom(1 / 1.2) }
    Shortcut { sequence: "Ctrl+0"; onActivated: window.actualZoom() }
    Shortcut { sequence: "F9"; onActivated: window.sidebarOpen = !window.sidebarOpen }
    Shortcut { sequence: "PgDown"; onActivated: window.goToPage(window.view.currentPage + 1) }
    Shortcut { sequence: "PgUp"; onActivated: window.goToPage(window.view.currentPage - 1) }
    Shortcut { sequence: "Ctrl+Home"; onActivated: window.goToPage(0) }
    Shortcut { sequence: "Ctrl+End"; onActivated: window.goToPage(window.pdf.pageCount - 1) }
    Shortcut { sequences: [StandardKey.Back]; onActivated: window.view?.back() }
    Shortcut { sequences: [StandardKey.Forward]; onActivated: window.view?.forward() }

    headerItems: [
        NViewButton {
            visible: window.loaded
            classic: !window.horizon
            onClicked: window.horizon = !window.horizon
        },
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu de Nashi PDF")
            onClicked: window.toggleMenu(menuButton)
        }
    ]

    OrbitView {
        anchors.fill: parent
        visible: window.horizon && window.loaded
        document: window.pdf
        readingPage: window.view ? window.view.currentPage : 0
        onRead: page => window.read(page)
        onSearched: text => window.searchFor(text)
    }

    component MenuEntry: NMenuItem {
        Layout.fillWidth: true
        onClicked: menu.close()
    }

    // Menu de la maquette : « Ouvrir un PDF », puis la section Document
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
            border.color: Theme.withAlpha(Theme.textColor, 0.12)
        }

        contentItem: ColumnLayout {
            spacing: 4

            NButton {
                Layout.fillWidth: true
                primary: true
                text: qsTr("+ Ouvrir un PDF")
                onClicked: { menu.close(); fileDialog.open() }
            }

            Text {
                Layout.topMargin: 6
                leftPadding: 8
                text: qsTr("DOCUMENT")
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontCaption
            }

            Text {
                Layout.fillWidth: true
                leftPadding: 8
                rightPadding: 8
                textFormat: Text.PlainText
                wrapMode: Text.WrapAnywhere
                text: window.loaded
                    ? window.fileName + "\n" + qsTr("%n page(s)", "", window.pdf.pageCount)
                    : qsTr("Aucun fichier")
                color: Theme.textColor
                font.pixelSize: Theme.fontSmall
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
                    // Le clic inverse la coche : rétablir la liaison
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
                text: qsTr("Sélection de texte")
                checkable: true
                checked: window.textSelection
                onClicked: {
                    window.textSelection = !window.textSelection
                    checked = Qt.binding(() => window.textSelection)
                }
            }
            MenuEntry {
                enabled: window.loaded && !!window.view && window.view.selectedText !== ""
                text: qsTr("Copier la sélection")
                onClicked: window.copySelection()
            }
        }
    }

    ColumnLayout {
        anchors {
            fill: parent
            leftMargin: 10
            rightMargin: 10
            bottomMargin: 10
        }
        spacing: 8
        // Gardée en place sous l'horizon : la vue de Qt a besoin de sa taille
        opacity: window.horizon && window.loaded ? 0 : 1
        enabled: opacity > 0

        // Barre d'outils du document
        RowLayout {
            Layout.fillWidth: true
            visible: window.loaded
            spacing: 6

            NButton {
                text: "☰"
                primary: window.sidebarOpen
                Accessible.name: qsTr("Panneau des pages (F9)")
                onClicked: window.sidebarOpen = !window.sidebarOpen
            }

            NTextField {
                id: pageField

                function reset() {
                    text = Qt.binding(() => window.view ? String(window.view.currentPage + 1) : "1")
                }

                Layout.preferredWidth: 58
                horizontalAlignment: TextInput.AlignHCenter
                inputMethodHints: Qt.ImhDigitsOnly
                validator: IntValidator { bottom: 1; top: Math.max(1, window.pdf.pageCount) }
                Accessible.name: qsTr("Page courante")
                Component.onCompleted: reset()
                onAccepted: window.goToPage(Number(text) - 1)
                onEditingFinished: { reset(); focus = false }
            }

            Text {
                text: "/ " + window.pdf.pageCount
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }

            Item { Layout.fillWidth: true }

            NTextField {
                id: searchField

                Layout.fillWidth: true
                Layout.maximumWidth: 220
                placeholderText: qsTr("Rechercher")
                Accessible.name: qsTr("Rechercher dans le document")
                onAccepted: window.findNext(false)
                Keys.onEscapePressed: { text = ""; focus = false }
            }

            Text {
                visible: searchField.text !== ""
                text: !window.view || window.view.searchModel.count === 0 ? "0"
                    : (window.view.searchModel.currentResult + 1) + " / " + window.view.searchModel.count
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }

            NButton {
                visible: searchField.text !== ""
                text: "↑"
                Accessible.name: qsTr("Résultat précédent")
                onClicked: window.findNext(true)
            }
            NButton {
                visible: searchField.text !== ""
                text: "↓"
                Accessible.name: qsTr("Résultat suivant")
                onClicked: window.findNext(false)
            }

            Item { Layout.fillWidth: true }

            NButton {
                text: qsTr("Sélection")
                primary: window.textSelection
                Accessible.name: qsTr("Sélection de texte")
                onClicked: window.textSelection = !window.textSelection
            }

            NButton {
                text: "−"
                Accessible.name: qsTr("Réduire le zoom")
                onClicked: window.zoom(1 / 1.2)
            }
            Text {
                Layout.preferredWidth: 42
                horizontalAlignment: Text.AlignHCenter
                text: window.view ? qsTr("%1 %").arg(Math.round(window.view.renderScale / window.actualSize * 100)) : ""
                color: Theme.textColor
                font.pixelSize: Theme.fontSmall
            }
            NButton {
                text: "+"
                Accessible.name: qsTr("Agrandir le zoom")
                onClicked: window.zoom(1.2)
            }
            NButton {
                text: qsTr("Imprimer")
                onClicked: printDialog.open()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: window.loaded
            spacing: 8

            PdfSidebar {
                Layout.preferredWidth: 180
                Layout.fillHeight: true
                visible: window.sidebarOpen
                document: window.pdf
                currentPage: window.view ? window.view.currentPage : 0
                onPageRequested: page => window.goToPage(page)
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: Theme.radiusMedium
                color: Theme.veilColor
                clip: true

                // La vue est recréée à chaque document : PdfMultiPageView
                // garde sinon la mise en page du précédent
                Loader {
                    id: viewLoader

                    anchors.fill: parent
                    anchors.margins: 6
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
                            if (active)
                                start = Qt.point(window.table.contentX, window.table.contentY)
                            else if (window.table)
                                window.table.returnToBounds()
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

                    HoverHandler {
                        cursorShape: window.textSelection ? Qt.IBeamCursor
                            : Qt.OpenHandCursor
                    }

                    sourceComponent: PdfMultiPageView {
                        document: window.pdf
                        searchString: searchField.text
                        onWidthChanged: Qt.callLater(window.applyFit)
                        onHeightChanged: Qt.callLater(window.applyFit)
                        // Un document s'ouvre en taille réelle
                        Component.onCompleted: Qt.callLater(window.actualZoom)
                    }
                }
            }
        }

        Text {
            Layout.fillWidth: true
            visible: window.notice !== ""
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            text: window.notice
            color: window.noticeIsError ? Theme.dangerColor : Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }

        // Accueil (maquette : titre « Lecteur PDF » et bandeau)
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 12
            visible: !window.loaded
            spacing: 16

            Text {
                text: qsTr("Lecteur PDF")
                color: Theme.textColor
                font.pixelSize: Theme.fontTitle
                font.bold: true
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: hero.implicitHeight + 56
                radius: Theme.radiusLarge
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0; color: "#514269" }
                    GradientStop { position: 1; color: "#34476d" }
                }

                Column {
                    id: hero

                    anchors {
                        left: parent.left
                        right: parent.right
                        verticalCenter: parent.verticalCenter
                        margins: 28
                    }
                    spacing: 12

                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: window.locked && !window.loaded ? qsTr("Ce document est protégé.")
                            : window.failed ? qsTr("Impossible d’ouvrir ce document.")
                            : qsTr("Vos documents, en toute simplicité.")
                        color: "white"
                        font.pixelSize: 19
                        font.bold: true
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        textFormat: Text.PlainText
                        text: window.failed ? window.fileName
                            : qsTr("Ouvrez un PDF local pour commencer, ou déposez-le ici.")
                        color: "#dddddd"
                        font.pixelSize: Theme.fontBody
                    }
                    NButton {
                        text: qsTr("Choisir un fichier")
                        onClicked: fileDialog.open()
                    }
                }
            }

            Item { Layout.fillHeight: true }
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
