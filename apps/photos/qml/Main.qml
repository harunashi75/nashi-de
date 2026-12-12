pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import NashiKit
import NashiPhotos

NWindow {
    id: window

    required property var initialImages

    // Les souvenirs en spirale ; faux dès qu'on en ouvre un
    property bool spiral: initialImages.length === 0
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
        spiral = false
        reset()
        current = (index + images.length) % images.length
        strip.positionViewAtIndex(current, ListView.Contain)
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

    title: hasImage ? fileName + " — Nashi Photos" : "Nashi Photos"
    iconSource: "qrc:/nashi/icons/org.nashi.Photos.svg"
    glyphSource: "qrc:/qt/qml/NashiKit/icons/app-photos.svg"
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
        enabled: !fileDialog.visible && !menu.visible && window.visibility === Window.FullScreen
        onActivated: window.showNormal()
    }

    headerItems: [
        NViewButton {
            classic: !window.spiral
            onClicked: window.spiral = !window.spiral
        },
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu de Nashi Photos")
            onClicked: window.toggleMenu(menuButton)
        }
    ]

    OrbitView {
        anchors.fill: parent
        visible: window.spiral
        library: folders
        onOpened: url => window.open([url])
        onBrowse: fileDialog.open()
    }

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
            border.color: Theme.withAlpha(Theme.textColor, 0.12)
        }

        contentItem: ColumnLayout {
            spacing: 4

            MenuEntry {
                text: qsTr("Ouvrir des images")
                onClicked: fileDialog.open()
            }
            MenuEntry {
                enabled: window.hasImage
                text: qsTr("Réinitialiser la vue")
                onClicked: window.reset()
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
        spacing: 10
        visible: !window.spiral

        RowLayout {
            Layout.fillWidth: true
            spacing: 7

            NButton {
                primary: true
                text: qsTr("+ Ouvrir")
                onClicked: fileDialog.open()
            }
            Text {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                elide: Text.ElideMiddle
                text: window.hasImage ? window.fileName : "Nashi Photos"
                color: Theme.textColor
                font.pixelSize: Theme.fontBody
            }
            NButton {
                text: "↻"
                enabled: window.hasImage
                Accessible.name: qsTr("Pivoter (Ctrl+R)")
                onClicked: window.turn()
            }
            NButton {
                text: qsTr("Ajuster")
                enabled: window.hasImage
                onClicked: window.reset()
            }
        }

        // Scène, sombre dans les deux thèmes
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.radiusLarge
            color: "#12111b"
            clip: true

            Flickable {
                id: view

                anchors.fill: parent
                anchors.margins: 8
                visible: window.hasImage
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                contentWidth: Math.max(width,
                    (window.turned ? window.naturalHeight : window.naturalWidth) * window.shownScale)
                contentHeight: Math.max(height,
                    (window.turned ? window.naturalWidth : window.naturalHeight) * window.shownScale)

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
                    }

                    WheelHandler {
                        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                        onWheel: event => window.zoomTo(
                            window.shownScale * Math.pow(1.25, event.angleDelta.y / 120),
                            Qt.point(point.position.x - view.contentX, point.position.y - view.contentY))
                    }

                    // Double-clic : taille réelle, puis retour à l'ajustement
                    TapHandler {
                        onDoubleTapped: eventPoint => {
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

            Text {
                anchors.centerIn: parent
                visible: window.hasImage && !!window.photo && window.photo.status === Image.Error
                text: qsTr("Impossible d’afficher cette image.")
                color: "#eeeeee"
                font.pixelSize: Theme.fontBody
            }

            // Accueil
            Column {
                anchors.centerIn: parent
                width: parent.width - 48
                visible: !window.hasImage
                spacing: 14

                NIcon {
                    anchors.horizontalCenter: parent.horizontalCenter
                    source: "qrc:/qt/qml/NashiKit/icons/app-photos.svg"
                    tint: "#c5b5ff"
                    size: 64
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    text: qsTr("Vos images, simplement.")
                    color: "#eeeeee"
                    font.pixelSize: Theme.fontTitle
                    font.bold: true
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    text: window.notice !== "" ? window.notice : qsTr("Ouvrez ou déposez vos photos ici.")
                    color: "#eeeeee"
                    font.pixelSize: Theme.fontBody
                }
                NButton {
                    anchors.horizontalCenter: parent.horizontalCenter
                    primary: true
                    text: qsTr("Choisir des images")
                    onClicked: fileDialog.open()
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 7

            NButton {
                text: "‹"
                enabled: window.images.length > 1
                Accessible.name: qsTr("Image précédente")
                onClicked: window.step(-1)
            }
            NButton {
                text: "›"
                enabled: window.images.length > 1
                Accessible.name: qsTr("Image suivante")
                onClicked: window.step(1)
            }
            Text {
                Layout.fillWidth: true
                elide: Text.ElideRight
                text: !window.hasImage ? qsTr("Aucune image")
                    : (window.current + 1) + " / " + window.images.length
                        + (window.ready ? " · " + window.photo.implicitWidth + " × " + window.photo.implicitHeight : "")
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }
            NButton {
                text: "−"
                enabled: window.ready
                Accessible.name: qsTr("Réduire le zoom")
                onClicked: window.zoomTo(window.shownScale / 1.25)
            }
            Text {
                Layout.preferredWidth: 42
                horizontalAlignment: Text.AlignHCenter
                text: window.ready ? Math.round(window.shownScale * 100) + " %" : "—"
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }
            NButton {
                text: "+"
                enabled: window.ready
                Accessible.name: qsTr("Agrandir le zoom")
                onClicked: window.zoomTo(window.shownScale * 1.25)
            }
        }

        // Bande de miniatures
        ListView {
            id: strip

            Layout.fillWidth: true
            Layout.preferredHeight: 56
            visible: window.images.length > 0
            orientation: ListView.Horizontal
            spacing: 8
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: window.images

            // La molette fait défiler la bande de côté
            WheelHandler {
                acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                onWheel: event => strip.contentX = Math.max(strip.originX, Math.min(
                    strip.originX + Math.max(0, strip.contentWidth - strip.width),
                    strip.contentX - event.angleDelta.y - event.angleDelta.x))
            }

            delegate: AbstractButton {
                id: thumb

                required property int index
                required property url modelData

                width: 73
                height: 56
                padding: 4
                Accessible.name: window.nameOf(modelData)
                onClicked: window.show(index)

                contentItem: Image {
                    source: thumb.modelData
                    sourceSize: Qt.size(130, 96)
                    fillMode: Image.PreserveAspectCrop
                    clip: true
                    asynchronous: true
                    autoTransform: true
                }

                background: Rectangle {
                    radius: Theme.radiusMenuItem
                    color: thumb.hovered ? Theme.veilHoverColor : Theme.veilColor
                    border.width: thumb.index === window.current ? 2 : 0
                    border.color: Theme.accentColor
                }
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
