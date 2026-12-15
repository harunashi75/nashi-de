import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import QtQuick.Effects
import QtWebEngine
import NashiKit

// Une page Web, en Calme : ni onglets ni barre d'outils. En haut, au centre,
// une ligne pâle « site · titre » ; on la touche (ou Ctrl+L) et elle devient
// l'adresse, qu'on remplace. Le clic droit donne le nom de la chose touchée
// (ce lien, cette phrase, cette image) puis ses verbes. Le reste dort sous
// « menu ».
NWindow {
    id: page

    property string pageId: ""
    // PageManager, qui ouvre les fenêtres que la page demande
    property QtObject manager
    // Le profil partagé de Nashi Web (main.cpp), gardé sur disque
    property WebEngineProfile profile
    property url startUrl
    // Le défilement : lu par PageManager, retrouvé à la reprise d'une activité
    readonly property int scrollY: Math.round(view.scrollPosition.y)
    property int restoreScroll: 0

    readonly property url url: view.url
    readonly property bool loading: view.loading
    readonly property alias webView: view

    // L'adresse est en train d'être tapée
    property bool editing: false
    property bool finding: false

    function goBack() { view.goBack() }
    function goForward() { view.goForward() }
    function reloadPage() { view.reload() }

    function siteName() {
        if (!page.manager || view.url.toString() === "")
            return ""
        return page.manager.hostName(view.url)
    }

    function editAddress() {
        finding = false
        editing = true
    }

    function go(text) {
        editing = false
        if (text.trim() === "" || !page.manager)
            return
        view.url = page.manager.addressFor(text)
        view.forceActiveFocus()
    }

    function copyText(text) {
        clipboard.text = text
        clipboard.selectAll()
        clipboard.copy()
    }

    function zoom(factor) {
        view.zoomFactor = factor === 1 ? 1 : Math.max(0.25, Math.min(5, view.zoomFactor * factor))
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

    width: 1100
    height: 720
    title: view.title !== "" ? view.title : view.url.toString()
    chrome: visibility !== Window.FullScreen

    // ============================================================
    // L'adresse, à la place du titre
    // ============================================================

    titleComponent: Component {
        Item {
            id: address

            // Au repos : « site · titre », pâle. Touchée : l'adresse entière,
            // soulignée, qu'on remplace.
            Text {
                anchors.centerIn: parent
                width: Math.min(implicitWidth, parent.width)
                visible: !page.editing
                textFormat: Text.StyledText
                elide: Text.ElideRight
                color: page.active ? Theme.mutedTextColor : Theme.subtleTextColor
                font.pixelSize: 13
                text: {
                    const site = page.siteName()
                    const name = view.title !== "" && view.title !== view.url.toString() ? view.title : ""
                    const esc = s => s.replace(/&/g, "&amp;").replace(/</g, "&lt;")
                    if (site === "")
                        return esc(name !== "" ? name : qsTr("Web"))
                    return name !== ""
                        ? "<span style='color:" + Theme.textColor + "'>" + esc(site) + "</span> · " + esc(name)
                        : "<span style='color:" + Theme.textColor + "'>" + esc(site) + "</span>"
                }

                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Adresse : %1").arg(view.url.toString())

                TapHandler {
                    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad | PointerDevice.TouchScreen
                    onTapped: page.editAddress()
                }
                HoverHandler { cursorShape: Qt.IBeamCursor }
            }

            TextInput {
                id: input

                anchors.centerIn: parent
                width: Math.min(520, parent.width * 0.6)
                visible: page.editing
                horizontalAlignment: TextInput.AlignHCenter
                clip: true
                color: Theme.textColor
                selectionColor: Theme.withAlpha(Theme.accentColor, 0.35)
                selectedTextColor: Theme.textColor
                font.pixelSize: 13
                selectByMouse: true
                Accessible.name: qsTr("Adresse ou recherche")

                onVisibleChanged: {
                    if (visible) {
                        text = view.url.toString()
                        selectAll()
                        forceActiveFocus()
                    }
                }
                onAccepted: page.go(text)
                onActiveFocusChanged: if (!activeFocus) page.editing = false
                Keys.onEscapePressed: {
                    page.editing = false
                    view.forceActiveFocus()
                }
            }

            Rectangle {
                anchors { left: input.left; right: input.right; top: input.bottom; topMargin: 4 }
                height: 1
                visible: input.visible
                color: Theme.withAlpha(Theme.textColor, 0.25)
            }
        }
    }

    headerItems: [
        // Un téléchargement en cours : un mot pâle, qui s'efface à la fin
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: page.manager && page.manager.downloading > 1
                ? qsTr("%n téléchargements", "", page.manager.downloading)
                : qsTr("téléchargement")
            color: Theme.subtleTextColor
            font.pixelSize: Theme.fontSmall
            opacity: page.manager && page.manager.downloading > 0 ? 1 : 0
            visible: opacity > 0
            Behavior on opacity { NumberAnimation { duration: Theme.motionSlow } }
        },
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu de la page")
            onClicked: page.toggleMenu(menuButton)
        }
    ]

    // ============================================================
    // Raccourcis
    // ============================================================

    Shortcut { sequences: ["Ctrl+L", "F6", "Alt+D"]; onActivated: page.editAddress() }
    Shortcut { sequences: [StandardKey.Back]; onActivated: view.goBack() }
    Shortcut { sequences: [StandardKey.Forward]; onActivated: view.goForward() }
    Shortcut { sequences: [StandardKey.Refresh, "Ctrl+R"]; onActivated: view.reload() }
    Shortcut { sequences: [StandardKey.Find]; onActivated: { page.editing = false; page.finding = true } }
    Shortcut { sequences: [StandardKey.ZoomIn, "Ctrl+="]; onActivated: page.zoom(1.1) }
    Shortcut { sequences: [StandardKey.ZoomOut]; onActivated: page.zoom(1 / 1.1) }
    Shortcut { sequence: "Ctrl+0"; onActivated: page.zoom(1) }
    Shortcut { sequences: [StandardKey.Close]; onActivated: page.close() }

    // Copier un texte qui n'est pas dans la page (l'adresse)
    TextInput {
        id: clipboard
        visible: false
    }

    // ============================================================
    // La page
    // ============================================================

    WebEngineView {
        id: view

        anchors.fill: parent
        // Avant l'adresse : la page doit se charger dans ce profil
        profile: page.profile
        settings.fullScreenSupportEnabled: true
        settings.javascriptCanOpenWindows: false

        // Les coins du bas suivent ceux de la fenêtre (arrondis sauf en plein
        // écran ou maximisée)
        layer.enabled: page.cornerRadius > 0 && GraphicsInfo.api !== GraphicsInfo.Software
        layer.effect: MultiEffect {
            maskEnabled: true
            maskSource: cornerMask
            maskThresholdMin: 0.5
            maskSpreadAtMin: 1.0
        }

        onFullScreenRequested: request => {
            request.accept()
            page.visibility = request.toggleOn ? Window.FullScreen : Window.Windowed
        }
        // Rien n'est accordé sans demander : micro, caméra, position,
        // notifications restent refusés tant qu'aucune interface ne les propose
        onFeaturePermissionRequested: (securityOrigin, feature) =>
            grantFeaturePermission(securityOrigin, feature, false)
        // Un lien ou une connexion qui veut sa fenêtre : une nouvelle page, que
        // la demande remplit elle-même pour garder le lien avec celle-ci
        // (window.opener, indispensable aux connexions « avec Google »)
        onNewWindowRequested: request => {
            const popup = page.manager
                ? page.manager.openPopup(request.requestedGeometry,
                                         request.destination === WebEngineNewWindowRequest.InNewBackgroundTab)
                : null
            if (popup)
                request.openIn(popup.webView)
            else
                view.url = request.requestedUrl
        }
        // window.close() d'une fenêtre de connexion, une fois terminée
        onWindowCloseRequested: page.close()

        // Le clic droit : le nom de ce qu'on touche, puis ses verbes
        onContextMenuRequested: request => {
            request.accepted = true
            thingMenu.show(request)
        }

        // La page grandit parfois après son chargement : quelques essais, et
        // on arrête dès que la main reprend le défilement
        onLoadingChanged: info => {
            if (page.restoreScroll <= 0 || info.status !== WebEngineView.LoadSucceededStatus)
                return
            const target = page.restoreScroll
            page.restoreScroll = 0
            runJavaScript("(function(y){let n=0,stop=false;"
                + "for(const e of ['wheel','keydown','mousedown','touchstart'])"
                + "addEventListener(e,()=>{stop=true},{once:true,passive:true});"
                + "const go=()=>{if(stop)return;scrollTo(scrollX,y);"
                + "if(Math.abs(scrollY-y)>2&&++n<20)setTimeout(go,250)};go()})(" + target + ")")
        }

        onFindTextFinished: result => {
            findLine.matches = result.numberOfMatches
            findLine.current = result.activeMatch
        }

        // Une page ouverte par une autre ne charge rien d'elle-même : la
        // demande la remplit (onNewWindowRequested)
        Component.onCompleted: {
            if (page.startUrl.toString() !== "")
                url = page.startUrl
        }
    }

    Rectangle {
        id: cornerMask

        anchors.fill: parent
        layer.enabled: true
        visible: false
        color: "transparent"

        // Le haut reste droit, sous la barre ; le bas suit la fenêtre
        Rectangle {
            anchors.fill: parent
            radius: page.cornerRadius
        }
        Rectangle {
            anchors { left: parent.left; right: parent.right; top: parent.top }
            height: Math.min(parent.height, page.cornerRadius)
        }
    }

    // Le chargement : un trait fin, couleur de l'accent, sous la barre
    Rectangle {
        anchors { left: parent.left; top: parent.top }
        width: parent.width * view.loadProgress / 100
        height: 1
        color: Theme.accentColor
        opacity: view.loading ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: Theme.motionNormal } }
        Behavior on width {
            enabled: !Theme.reduceMotion
            NumberAnimation { duration: Theme.motionFast }
        }
    }

    // ============================================================
    // Chercher dans la page : une ligne en bas, au centre
    // ============================================================

    Rectangle {
        id: findLine

        property int matches: 0
        property int current: 0

        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 18 }
        width: Math.min(420, parent.width - 40)
        height: 38
        radius: Theme.radiusMenu
        color: Theme.panelColor
        border.color: Theme.lineColor
        visible: page.finding

        onVisibleChanged: {
            if (visible) {
                findInput.selectAll()
                findInput.forceActiveFocus()
            } else {
                view.findText("")
                matches = 0
                view.forceActiveFocus()
            }
        }

        function next(backward) {
            view.findText(findInput.text, backward ? WebEngineView.FindBackward : 0)
        }

        RowLayout {
            anchors { fill: parent; leftMargin: 14; rightMargin: 14 }
            spacing: 14

            TextInput {
                id: findInput

                Layout.fillWidth: true
                clip: true
                color: Theme.textColor
                selectionColor: Theme.withAlpha(Theme.accentColor, 0.35)
                font.pixelSize: 13
                Accessible.name: qsTr("Chercher dans la page")

                onTextChanged: view.findText(text)
                Keys.onReturnPressed: event => findLine.next(event.modifiers & Qt.ShiftModifier)
                Keys.onEnterPressed: event => findLine.next(event.modifiers & Qt.ShiftModifier)
                Keys.onEscapePressed: page.finding = false

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: findInput.text === ""
                    text: qsTr("cherche dans la page")
                    color: Theme.subtleTextColor
                    font.pixelSize: 13
                }
            }

            Text {
                visible: findInput.text !== ""
                text: findLine.matches > 0
                    ? qsTr("%1 sur %2").arg(findLine.current).arg(findLine.matches)
                    : qsTr("rien")
                color: Theme.subtleTextColor
                font.pixelSize: Theme.fontSmall
            }

            NWindowButton {
                text: qsTr("fermer")
                onClicked: page.finding = false
            }
        }
    }

    // ============================================================
    // Menu de la page
    // ============================================================

    component MenuEntry: NMenuItem {
        Layout.fillWidth: true
        onClicked: menu.close()
    }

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
                text: page.siteName() !== "" ? page.siteName() : qsTr("cette page")
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }

            MenuEntry {
                text: qsTr("Précédente")
                enabled: view.canGoBack
                onClicked: view.goBack()
            }
            MenuEntry {
                text: qsTr("Suivante")
                enabled: view.canGoForward
                onClicked: view.goForward()
            }
            MenuEntry {
                text: view.loading ? qsTr("Arrêter") : qsTr("Actualiser")
                onClicked: view.loading ? view.stop() : view.reload()
            }
            MenuEntry {
                text: qsTr("Aller à…")
                onClicked: page.editAddress()
            }
            MenuEntry {
                text: qsTr("Copier l’adresse")
                enabled: view.url.toString() !== ""
                onClicked: page.copyText(view.url.toString())
            }
            MenuEntry {
                text: qsTr("Chercher dans la page")
                onClicked: page.finding = true
            }
            MenuEntry {
                text: view.zoomFactor === 1
                    ? qsTr("Agrandir le texte")
                    : qsTr("Taille normale (%1 %)").arg(Math.round(view.zoomFactor * 100))
                onClicked: view.zoomFactor === 1 ? page.zoom(1.1) : page.zoom(1)
            }
            MenuEntry {
                text: qsTr("Plein écran")
                checkable: true
                checked: page.visibility === Window.FullScreen
                onClicked: {
                    page.visibility = page.visibility === Window.FullScreen ? Window.Windowed : Window.FullScreen
                    checked = Qt.binding(() => page.visibility === Window.FullScreen)
                }
            }
        }
    }

    // ============================================================
    // Le clic droit : ce lien, cette phrase, cette image, cette page
    // ============================================================

    Popup {
        id: thingMenu

        property string heading: ""
        property var words: []
        property url link
        property url media
        property string selection: ""

        function show(request) {
            link = request.linkUrl
            media = request.mediaUrl
            selection = request.selectedText
            const w = []
            if (request.isContentEditable) {
                heading = qsTr("ce champ")
                if (selection !== "")
                    w.push(qsTr("coupe"), qsTr("copie"))
                w.push(qsTr("colle"), qsTr("sélectionne tout"))
            } else if (link.toString() !== "") {
                heading = request.linkText !== "" ? request.linkText : qsTr("ce lien")
                w.push(qsTr("ouvre"), qsTr("ouvre à côté"), qsTr("copie le lien"))
                if (request.mediaType === ContextMenuRequest.MediaTypeImage)
                    w.push(qsTr("copie l’image"), qsTr("enregistre l’image"))
            } else if (request.mediaType === ContextMenuRequest.MediaTypeImage) {
                heading = qsTr("cette image")
                w.push(qsTr("copie l’image"), qsTr("enregistre l’image"), qsTr("ouvre à côté"))
            } else if (selection !== "") {
                heading = "« " + (selection.length > 40 ? selection.slice(0, 40) + "…" : selection) + " »"
                w.push(qsTr("copie"), qsTr("cherche"))
            } else {
                heading = page.siteName() !== "" ? page.siteName() : qsTr("cette page")
                if (view.canGoBack)
                    w.push(qsTr("précédente"))
                if (view.canGoForward)
                    w.push(qsTr("suivante"))
                w.push(qsTr("actualise"), qsTr("copie l’adresse"), qsTr("cherche dans la page"))
            }
            words = w
            x = Math.min(request.position.x, page.contentItem.width - width - 8)
            y = Math.min(request.position.y + page.headerHeight, page.contentItem.height - implicitHeight - 8)
            open()
        }

        function act(word) {
            close()
            const opened = u => page.manager ? page.manager.Open(u.toString()) : ""
            switch (word) {
            case qsTr("ouvre"): view.url = link; break
            case qsTr("ouvre à côté"): opened(link.toString() !== "" ? link : media); break
            case qsTr("copie le lien"): page.copyText(link.toString()); break
            case qsTr("copie l’image"): view.triggerWebAction(WebEngineView.CopyImageToClipboard); break
            case qsTr("enregistre l’image"): view.triggerWebAction(WebEngineView.DownloadImageToDisk); break
            case qsTr("coupe"): view.triggerWebAction(WebEngineView.Cut); break
            case qsTr("copie"): view.triggerWebAction(WebEngineView.Copy); break
            case qsTr("colle"): view.triggerWebAction(WebEngineView.Paste); break
            case qsTr("sélectionne tout"): view.triggerWebAction(WebEngineView.SelectAll); break
            case qsTr("cherche"): if (page.manager) page.manager.Search(selection); break
            case qsTr("précédente"): view.goBack(); break
            case qsTr("suivante"): view.goForward(); break
            case qsTr("actualise"): view.reload(); break
            case qsTr("copie l’adresse"): page.copyText(view.url.toString()); break
            case qsTr("cherche dans la page"): page.finding = true; break
            }
        }

        parent: page.contentItem
        width: 220
        padding: 8
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        background: Rectangle {
            radius: Theme.radiusMenu
            color: Theme.panelColor
            border.color: Theme.lineColor
        }

        contentItem: Column {
            spacing: 0

            Text {
                width: parent.width
                leftPadding: 8
                rightPadding: 8
                bottomPadding: 6
                textFormat: Text.PlainText
                elide: Text.ElideRight
                text: thingMenu.heading
                color: Theme.subtleTextColor
                font.pixelSize: Theme.fontSmall
            }

            Repeater {
                model: thingMenu.words

                delegate: NMenuItem {
                    required property string modelData

                    width: parent.width
                    text: modelData
                    onClicked: thingMenu.act(modelData)
                }
            }
        }
    }
}
