pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import NashiKit
import NashiReader

NWindow {
    id: window

    required property var initialImages
    readonly property var openItems: hasImage ? [source] : []

    property var images: []
    property int current: -1
    readonly property bool hasImage: current >= 0 && current < images.length
    readonly property url source: hasImage ? images[current] : ""
    readonly property string fileName: hasImage ? nameOf(source) : ""
    // 0 : ajusté à la fenêtre ; sinon, 1 = un pixel d'image par pixel d'écran
    property real zoomFactor: 0
    property int angle: 0
    property string notice: ""

    readonly property var photo: photoLoader.item
    readonly property bool ready: !!photo && photo.status === Image.Ready
    readonly property bool turned: angle % 180 !== 0
    readonly property real naturalWidth: ready ? photo.implicitWidth / Screen.devicePixelRatio : 0
    readonly property real naturalHeight: ready ? photo.implicitHeight / Screen.devicePixelRatio : 0
    // Ajuster réduit les grandes images sans agrandir les petites
    readonly property real fitScale: !ready ? 1 : Math.min(1,
        view.width / (turned ? naturalHeight : naturalWidth),
        view.height / (turned ? naturalWidth : naturalHeight))
    readonly property real shownScale: zoomFactor > 0 ? zoomFactor : fitScale

    function nameOf(url) {
        return decodeURIComponent(url.toString().split("/").pop())
    }

    function open(urls) {
        // Pages et films : chacun dans sa propre surface
        const others = ReaderFiles.others(urls, "image")
        if (others.length > 0) {
            ReaderFiles.route(others)
            const kept = others.map(url => url.toString())
            urls = Array.from(urls).filter(url => !kept.includes(url.toString()))
        }
        if (urls.length === 0)
            return
        const album = folders.album(urls)
        if (album.length === 0) {
            notice = qsTr("Aucune image à ouvrir ici.")
            return
        }
        notice = ""
        const wanted = urls[0].toString()
        const index = Array.from(album).findIndex(url => url.toString() === wanted)
        current = -1
        images = album
        show(Math.max(0, index))
    }

    // La liste boucle aux deux bouts
    function show(index) {
        if (images.length === 0)
            return
        reset()
        verbs.hide()
        current = (index + images.length) % images.length
        corner.flash()
    }

    function step(offset) {
        if (hasImage)
            show(current + offset)
    }

    function reset() {
        zoomFactor = 0
        angle = 0
    }

    function turn() {
        if (hasImage)
            angle = (angle + 90) % 360
    }

    // Les verbes de l'image
    function act(word) {
        if (word === qsTr("pivote"))
            turn()
        else if (word === qsTr("taille réelle"))
            zoomTo(1)
        else if (word === qsTr("ajuste"))
            zoomFactor = 0
        else if (word === qsTr("plein écran") || word === qsTr("quitte le plein écran"))
            toggleFullScreen()
    }

    // Le point « anchor » de la scène reste sous le curseur
    function zoomTo(scale, anchor) {
        if (!ready)
            return
        const point = anchor ?? Qt.point(view.width / 2, view.height / 2)
        const x = (view.contentX + point.x - view.contentWidth / 2) / shownScale
        const y = (view.contentY + point.y - view.contentHeight / 2) / shownScale
        // Une image minuscule ou immense garde son échelle ajustée accessible
        zoomFactor = Math.max(Math.min(0.1, fitScale), Math.min(8, scale))
        view.contentX = Math.max(0, Math.min(view.contentWidth - view.width,
            view.contentWidth / 2 + x * zoomFactor - point.x))
        view.contentY = Math.max(0, Math.min(view.contentHeight - view.height,
            view.contentHeight / 2 + y * zoomFactor - point.y))
    }

    function toggleFullScreen() {
        if (visibility === Window.FullScreen)
            showNormal()
        else
            showFullScreen()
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

    title: hasImage ? qsTr("%1 — Lecteur").arg(fileName) : qsTr("Lecteur")
    iconSource: "qrc:/nashi/icons/org.nashi.Reader.svg"
    width: 920
    height: 720
    minimumWidth: 520
    minimumHeight: 420
    visible: true

    Component.onCompleted: open(initialImages)

    PhotoFolder { id: folders }

    PhotoOpenDialog {
        id: fileDialog

        anchors.centerIn: Overlay.overlay
        width: Math.min(640, window.width - 40)
        height: Math.min(500, window.height - 40)
        onFileChosen: file => window.open([file])
    }

    Shortcut { sequences: [StandardKey.Open]; onActivated: fileDialog.open() }
    Shortcut { sequences: [StandardKey.Quit, StandardKey.Close]; onActivated: window.close() }
    Shortcut { sequence: "Left"; enabled: !fileDialog.visible; onActivated: window.step(-1) }
    Shortcut { sequence: "Right"; enabled: !fileDialog.visible; onActivated: window.step(1) }
    Shortcut { sequence: "Home"; enabled: !fileDialog.visible; onActivated: window.show(0) }
    Shortcut { sequence: "End"; enabled: !fileDialog.visible; onActivated: window.show(window.images.length - 1) }
    Shortcut { sequences: [StandardKey.ZoomIn, "Ctrl+="]; onActivated: window.zoomTo(window.shownScale * 1.25) }
    Shortcut { sequences: [StandardKey.ZoomOut]; onActivated: window.zoomTo(window.shownScale / 1.25) }
    Shortcut { sequence: "Ctrl+0"; onActivated: window.zoomFactor = 0 }
    Shortcut { sequence: "Ctrl+1"; onActivated: window.zoomTo(1) }
    Shortcut { sequence: "Ctrl+R"; onActivated: window.turn() }
    Shortcut { sequence: "F11"; onActivated: window.toggleFullScreen() }
    Shortcut {
        sequence: "Escape"
        enabled: !fileDialog.visible && !menu.visible && !verbs.shown && window.visibility === Window.FullScreen
        onActivated: window.showNormal()
    }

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

            MenuEntry {
                text: qsTr("Ouvrir des images")
                onClicked: fileDialog.open()
            }
            MenuEntry {
                enabled: window.hasImage
                text: qsTr("Réinitialiser la vue")
                onClicked: window.reset()
            }
            MenuEntry {
                enabled: window.hasImage
                text: window.fullScreen ? qsTr("Quitter le plein écran") : qsTr("Plein écran")
                onClicked: window.toggleFullScreen()
            }
        }
    }

    readonly property bool fullScreen: visibility === Window.FullScreen

    // Précédente et suivante : un trait pâle sur chaque bord, au survol
    component Edge: AbstractButton {
        id: edge

        property string glyph

        width: 56
        height: parent.height * 0.6
        anchors.verticalCenter: parent.verticalCenter
        visible: window.images.length > 1
        opacity: surfaceHover.hovered ? 1 : 0
        focusPolicy: Qt.NoFocus

        Behavior on opacity {
            NumberAnimation { duration: Theme.motionSlow }
        }

        contentItem: Text {
            text: edge.glyph
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            color: edge.hovered ? Theme.textColor : Theme.subtleTextColor
            font.pixelSize: Theme.scaled(22)
            font.weight: Font.Light
        }
        background: null
    }

    // ============================================================
    // L'image, seule sur le papier
    // ============================================================

    Item {
        id: surface

        anchors.fill: parent

        HoverHandler { id: surfaceHover }

        Flickable {
            id: view

            anchors.fill: parent
            anchors.margins: window.fullScreen ? 0 : 24
            anchors.topMargin: window.fullScreen ? 0 : 8
            visible: window.hasImage
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            contentWidth: Math.max(width,
                (window.turned ? window.naturalHeight : window.naturalWidth) * window.shownScale)
            contentHeight: Math.max(height,
                (window.turned ? window.naturalWidth : window.naturalHeight) * window.shownScale)
            onMovementStarted: verbs.hide()

            Item {
                width: view.contentWidth
                height: view.contentHeight

                Loader {
                    id: photoLoader

                    anchors.centerIn: parent
                    width: window.naturalWidth * window.shownScale
                    height: window.naturalHeight * window.shownScale
                    rotation: window.angle
                    active: window.hasImage
                    sourceComponent: /\.gif$/i.test(window.source.toString()) ? animated : still

                    Behavior on rotation {
                        RotationAnimation { duration: Theme.motionSlow; direction: RotationAnimation.Clockwise }
                    }
                }

                WheelHandler {
                    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                    onWheel: event => {
                        verbs.hide()
                        window.zoomTo(window.shownScale * Math.pow(1.25, event.angleDelta.y / 120),
                            Qt.point(point.position.x - view.contentX, point.position.y - view.contentY))
                    }
                }

                // Un clic : les verbes de l'image ; double-clic : taille
                // réelle, puis retour à l'ajustement
                TapHandler {
                    onSingleTapped: eventPoint => {
                        if (verbs.shown) {
                            verbs.hide()
                            return
                        }
                        if (!window.ready)
                            return
                        const at = view.contentItem.mapToItem(surface, eventPoint.position.x, eventPoint.position.y)
                        verbs.showAt(at.x - 60, at.y + 14)
                    }
                    onDoubleTapped: eventPoint => {
                        verbs.hide()
                        if (window.zoomFactor > 0)
                            window.zoomFactor = 0
                        else
                            window.zoomTo(1, Qt.point(eventPoint.position.x - view.contentX,
                                eventPoint.position.y - view.contentY))
                    }
                }
            }
        }

        Component {
            id: still

            Image {
                source: window.source
                asynchronous: true
                // Orientation EXIF des appareils photo
                autoTransform: true
                mipmap: true
            }
        }

        Component {
            id: animated

            AnimatedImage {
                source: window.source
            }
        }

        Edge {
            anchors.left: parent.left
            glyph: "‹"
            Accessible.name: qsTr("Image précédente")
            onClicked: window.step(-1)
        }
        Edge {
            anchors.right: parent.right
            glyph: "›"
            Accessible.name: qsTr("Image suivante")
            onClicked: window.step(1)
        }

        NVerbs {
            id: verbs

            words: [qsTr("pivote"),
                window.zoomFactor > 0 ? qsTr("ajuste") : qsTr("taille réelle"),
                window.fullScreen ? qsTr("quitte le plein écran") : qsTr("plein écran")]
            onChosen: word => window.act(word)
        }

        Text {
            anchors.centerIn: parent
            visible: window.hasImage && !!window.photo && window.photo.status === Image.Error
            text: qsTr("Impossible d’afficher cette image.")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontBody
        }

        // Rien à montrer : une phrase, et « ouvrir… »
        Column {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: -20
            width: parent.width - 80
            visible: !window.hasImage
            spacing: 18

            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                text: window.notice !== "" ? window.notice : qsTr("Ouvre ou dépose tes images ici.")
                color: Theme.textColor
                font.pixelSize: Theme.scaled(22)
                font.weight: Font.Light
            }
            NButton {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("ouvrir…")
                onClicked: fileDialog.open()
            }
        }

        // Où l'on en est, au survol : « 12 / 48 · Kyoto, mars · ← → »
        NCorner {
            id: corner

            anchors {
                right: parent.right
                bottom: parent.bottom
                rightMargin: 24
                bottomMargin: 16
            }
            width: Math.min(implicitWidth, surface.width - 48)
            hovered: surfaceHover.hovered && window.hasImage && !verbs.shown
            text: {
                if (!window.hasImage)
                    return ""
                let words = (window.current + 1) + " / " + window.images.length
                    + " · " + window.fileName.replace(/\.[^.]+$/, "")
                if (window.ready && window.zoomFactor > 0)
                    words += " · " + Math.round(window.shownScale * 100) + " %"
                if (window.images.length > 1)
                    words += " · ← →"
                return words
            }
        }
    }

    DropArea {
        anchors.fill: parent
        keys: ["text/uri-list"]
        onDropped: drop => {
            if (drop.urls.length > 0) {
                window.open(Array.from(drop.urls))
                drop.accept()
            }
        }
    }
}
