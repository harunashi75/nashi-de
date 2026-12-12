pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import NashiKit
import NashiShot

NWindow {
    id: window

    // 0 : tous les écrans ; 1 : écran actuel ; 2 : fenêtre active ;
    // 3 : fenêtre désignée d'un clic ; 4 : zone
    readonly property int mode: modeBox.currentIndex
    readonly property int regionMode: 4

    // Ligne de commande (voir main.cpp)
    property int startMode: -1
    property int startDelay: 0
    property bool background: false
    property bool backgroundCopy: false
    property bool backgroundNotify: true
    property string backgroundOutput: ""
    property int pendingMode: 0
    property bool waiting: false
    property bool cropping: false
    // La scène Orbite, ou la vue d'origine
    property bool classic: false
    property string status: qsTr("Prêt")
    property bool statusIsError: false
    readonly property bool working: waiting || camera.busy

    function report(message, error) {
        status = message
        statusIsError = error === true
    }

    function sizeText() {
        return shot.imageWidth + " × " + shot.imageHeight + " px"
    }

    // La fenêtre s'efface pour ne pas figurer sur sa propre capture.
    // « delay » en millisecondes.
    function capture(delay) {
        if (working)
            return
        menu.close()
        cropping = false
        pendingMode = mode
        waiting = true
        hide()
        countdown.interval = 400 + (delay !== undefined ? delay : 1000 * [0, 3, 5, 10][delayBox.currentIndex])
        countdown.restart()
    }

    function restore() {
        show()
        raise()
        requestActivate()
    }

    // Sans fenêtre (-b) : copier ou enregistrer, prévenir, puis quitter
    function finishInBackground() {
        if (backgroundCopy) {
            shot.copyAndHold()
            if (backgroundNotify)
                shot.notify(qsTr("Capture copiée"), sizeText())
            return // reste actif tant que l'image est dans le presse-papiers
        }
        let path = backgroundOutput
        const done = path === "" ? (path = shot.save()) !== "" : shot.saveAs(path)
        if (backgroundNotify)
            shot.notify(done ? qsTr("Capture enregistrée") : qsTr("Enregistrement impossible"), path)
        Qt.exit(done ? 0 : 1)
    }

    // Fin de la sélection plein écran ; sans zone, la capture reste entière
    function endSelection(message, cancelled) {
        waiting = false
        if (background) {
            selector.hide()
            if (cancelled)
                Qt.quit()
            else
                finishInBackground()
            return
        }
        restore()
        selector.hide()
        report(message)
    }

    function startCrop() {
        if (shot.empty)
            return
        cropping = true
        report(qsTr("Glissez sur la zone à conserver (Échap pour annuler)"))
    }

    function stopCrop() {
        cropping = false
        report(sizeText())
    }

    function save() {
        if (shot.empty)
            return
        const path = shot.save()
        if (path === "")
            report(qsTr("Enregistrement impossible."), true)
        else
            report(qsTr("Enregistrée : %1").arg(path))
    }

    function copy() {
        if (shot.empty)
            return
        shot.copy()
        report(qsTr("Image copiée"))
    }

    function undo() {
        if (!shot.canUndo)
            return
        shot.undo()
        stopCrop()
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

    title: "Nashi Shot"
    iconSource: "qrc:/nashi/icons/org.nashi.Shot.svg"
    glyphSource: "qrc:/qt/qml/NashiKit/icons/app-shot.svg"
    width: 820
    height: 600
    minimumWidth: 640
    minimumHeight: 400
    visible: false

    Component.onCompleted: {
        if (startMode >= 0) {
            modeBox.currentIndex = startMode
            capture(startDelay)
        } else {
            visible = true
        }
    }

    ShotDocument {
        id: shot

        onClipboardReleased: Qt.quit()
    }

    KWinCapture {
        id: camera

        onCaptured: {
            // Zone : se choisit d'abord sur l'écran figé
            if (window.pendingMode === window.regionMode) {
                frozenArea.reset()
                selector.showFullScreen()
                selector.requestActivate()
                return
            }
            window.waiting = false
            if (window.background) {
                window.finishInBackground()
                return
            }
            window.restore()
            window.report(window.sizeText())
        }
        onCancelled: {
            if (window.background) {
                Qt.quit()
                return
            }
            window.waiting = false
            window.restore()
            window.report(qsTr("Capture annulée"))
        }
        onFailed: message => {
            if (window.background) {
                shot.notify(qsTr("Capture impossible"), message)
                Qt.exit(1)
                return
            }
            window.waiting = false
            window.restore()
            window.report(message, true)
        }
    }

    // Laisse à KWin le temps de retirer la fenêtre, puis le délai choisi
    Timer {
        id: countdown

        onTriggered: camera.capture(
            [KWinCapture.Workspace, KWinCapture.CurrentScreen, KWinCapture.ActiveWindow,
             KWinCapture.Window, KWinCapture.Workspace][window.pendingMode],
            shot, pointerSwitch.checked)
    }

    Shortcut { sequences: [StandardKey.New]; onActivated: window.capture() }
    Shortcut { sequences: [StandardKey.Save]; onActivated: window.save() }
    Shortcut { sequences: [StandardKey.SaveAs]; onActivated: window.askSaveAs() }
    Shortcut { sequences: [StandardKey.Copy]; onActivated: window.copy() }
    Shortcut { sequences: [StandardKey.Undo]; onActivated: window.undo() }
    Shortcut { sequences: [StandardKey.Quit, StandardKey.Close]; onActivated: window.close() }
    Shortcut { sequence: "Escape"; enabled: window.cropping; onActivated: window.stopCrop() }

    // Sélection de la zone, sur la capture affichée en plein écran
    Window {
        id: selector

        transientParent: null
        flags: Qt.Window | Qt.FramelessWindowHint
        color: "black"
        title: qsTr("Choisir une zone — Nashi Shot")
        // Ne jamais refuser la fermeture : cela empêcherait de quitter
        onClosing: if (window.waiting && visible) window.endSelection(qsTr("Sélection annulée : écran entier conservé"), true)

        ShotView {
            id: frozen

            readonly property real factor: shot.empty ? 1
                : Math.min(selector.width / shot.imageWidth, selector.height / shot.imageHeight)

            anchors.centerIn: parent
            width: shot.imageWidth * factor
            height: shot.imageHeight * factor
            image: shot.image

            CropArea {
                id: frozenArea

                document: shot
                factor: frozen.factor
                shade: true
                enabled: selector.visible
                onCropped: window.endSelection(window.sizeText())
            }
        }

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 60
            width: hint.implicitWidth + 32
            height: hint.implicitHeight + 18
            radius: height / 2
            color: "#dd110f19"

            Text {
                id: hint

                anchors.centerIn: parent
                text: qsTr("Glissez pour choisir la zone · Entrée : tout l’écran · Échap : annuler")
                color: "#eeeeee"
                font.pixelSize: Theme.fontBody
            }
        }

        Shortcut {
            sequence: "Escape"
            onActivated: window.endSelection(qsTr("Sélection annulée : écran entier conservé"), true)
        }
        Shortcut {
            sequences: ["Return", "Enter"]
            onActivated: window.endSelection(window.sizeText())
        }
    }

    function askSaveAs() {
        if (shot.empty)
            return
        saveDialog.open()
    }

    NDialog {
        id: saveDialog

        title: qsTr("Enregistrer sous")
        width: Math.min(520, window.width - 40)
        anchors.centerIn: Overlay.overlay
        standardButtons: Dialog.Save | Dialog.Cancel

        onAboutToShow: pathField.text = shot.suggestedPath()
        onAccepted: {
            if (shot.saveAs(pathField.text))
                window.report(qsTr("Enregistrée : %1").arg(pathField.text))
            else
                window.report(qsTr("Enregistrement impossible."), true)
        }

        NTextField {
            id: pathField

            width: parent.width
            Accessible.name: qsTr("Chemin du fichier")
            onAccepted: saveDialog.accept()
        }
    }

    headerItems: [
        NViewButton {
            classic: window.classic
            onClicked: window.classic = !window.classic
        },
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu de Nashi Shot")
            onClicked: window.toggleMenu(menuButton)
        }
    ]

    OrbitView {
        anchors.fill: parent
        visible: !window.classic
        document: shot
        busy: window.working
        status: window.status === qsTr("Prêt") ? "" : window.status
        grabbed: window.pendingMode >= 2
        onCaptureRequested: (mode, delay) => {
            modeBox.currentIndex = mode
            window.capture(delay)
        }
        onSaveRequested: window.save()
        onSaveAsRequested: window.askSaveAs()
        onCopyRequested: window.copy()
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

            NMenuItem {
                Layout.fillWidth: true
                text: qsTr("Nouvelle capture")
                onClicked: window.capture()
            }
            NMenuItem {
                Layout.fillWidth: true
                enabled: !shot.empty
                text: qsTr("Enregistrer PNG")
                onClicked: { menu.close(); window.save() }
            }
            NMenuItem {
                Layout.fillWidth: true
                enabled: !shot.empty
                text: qsTr("Enregistrer sous…")
                onClicked: { menu.close(); window.askSaveAs() }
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
        visible: window.classic

        RowLayout {
            Layout.fillWidth: true
            spacing: 7

            NButton {
                primary: true
                text: qsTr("Nouvelle capture")
                enabled: !window.working
                onClicked: window.capture()
            }
            NComboBox {
                id: modeBox

                Layout.preferredWidth: 160
                model: [qsTr("Tous les écrans"), qsTr("Écran actuel"), qsTr("Fenêtre active"), qsTr("Fenêtre (clic)"), qsTr("Zone")]
                Accessible.name: qsTr("Que capturer")
            }
            NComboBox {
                id: delayBox

                Layout.preferredWidth: 140
                model: [qsTr("Sans délai"), qsTr("%n seconde(s)", "", 3), qsTr("%n seconde(s)", "", 5), qsTr("%n seconde(s)", "", 10)]
                Accessible.name: qsTr("Délai")
            }
            NButton {
                id: pointerSwitch

                property bool checked: false

                primary: checked
                onClicked: checked = !checked
                Accessible.checkable: true
                Accessible.checked: checked
                text: qsTr("Pointeur")
                Accessible.name: qsTr("Inclure le pointeur")
            }
            Item { Layout.fillWidth: true }
            NButton {
                text: qsTr("Enregistrer PNG")
                enabled: !shot.empty
                onClicked: window.save()
            }
        }

        // Scène, sombre dans les deux thèmes
        Rectangle {
            id: stage

            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.radiusLarge
            color: "#12111b"

            Item {
                id: area

                anchors.fill: parent
                anchors.margins: 8

                ShotView {
                    id: preview

                    // Réduit les grandes captures sans agrandir les petites
                    readonly property real factor: shot.empty ? 1 : Math.min(
                        1 / Screen.devicePixelRatio,
                        area.width / shot.imageWidth, area.height / shot.imageHeight)

                    anchors.centerIn: parent
                    width: shot.imageWidth * factor
                    height: shot.imageHeight * factor
                    visible: !shot.empty
                    image: shot.image

                    CropArea {
                        document: shot
                        factor: preview.factor
                        enabled: window.cropping
                        onCropped: window.stopCrop()
                    }
                }
            }

            // Accueil
            Column {
                anchors.centerIn: parent
                width: parent.width - 48
                visible: shot.empty
                spacing: 14

                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    text: qsTr("Capturez votre écran.")
                    color: "#eeeeee"
                    font.pixelSize: Theme.fontTitle
                    font.bold: true
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    text: qsTr("Choisissez l’écran entier, une fenêtre ou une zone.")
                    color: "#eeeeee"
                    font.pixelSize: Theme.fontBody
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 7

            Text {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                text: window.status
                color: window.statusIsError ? Theme.dangerColor : Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }
            NButton {
                text: qsTr("Recadrer")
                primary: window.cropping
                enabled: !shot.empty
                onClicked: window.cropping ? window.stopCrop() : window.startCrop()
            }
            NButton {
                text: qsTr("Annuler")
                enabled: shot.canUndo
                onClicked: window.undo()
            }
            NButton {
                text: qsTr("Copier")
                enabled: !shot.empty
                onClicked: window.copy()
            }
        }
    }
}
