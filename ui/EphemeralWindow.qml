import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Calme, interface éphémère : le contrôle utile, au milieu de l'écran, le
// temps d'en avoir besoin, puis il s'efface seul. Rien n'y est dessiné à la
// main : chaque capacité de Nashi Core déclare ce qu'elle sait régler
// (src/core/controls.h) et ce fichier en dessine les formes — un niveau, un
// interrupteur, un choix, une liste, un texte avec des actions. Chaque geste
// revient à Core comme une demande. Voir design/calme/ephemere.html.
Window {
    id: ephemeral

    // Le contrôle montré (« volume », « son », « bluetooth »…)
    property string name: ""
    // Une action sensible attend un second geste : sa demande, et sa question
    property string confirming: ""
    property string question: ""

    onNameChanged: {
        confirming = ""
        question = ""
    }
    property bool shown: false
    // Ouvert depuis la ligne : il prend le clavier ; depuis une touche, non
    property bool interactive: false
    // Relu à chaque changement des données de Core
    readonly property var control: NashiCore.revision >= 0 && name !== "" ? NashiCore.control(name) : null
    readonly property var parts: control ? control.parts : []
    // Une liste ou des actions se lisent : plus longtemps
    readonly property bool lingering: parts.some(part => part.type === "list" || (part.actions ?? []).length > 0)

    signal passwordRequested(string ssid)

    function show(controlName, keyboard) {
        name = controlName
        // Demandé par la ligne ou Airi : showControl l'a déjà préparé
        if (keyboard !== true)
            NashiCore.prepareControl(controlName)
        interactive = keyboard === true
        shown = true
        hideTimer.restart()
        if (interactive)
            Qt.callLater(() => { ephemeral.requestActivate(); column.focusFirst() })
    }

    function hide() {
        confirming = ""
        question = ""
        shown = false
        interactive = false
        NashiCore.settle()
    }

    function keep() {
        hideTimer.restart()
    }

    // Cette demande vient-elle du contrôle montré ? (il reste alors tel quel)
    function handles(kind) {
        for (const part of parts) {
            if (part.set === kind || part.setOn === kind || part.setOff === kind)
                return true
            for (const option of part.options ?? [])
                if (option.kind === kind)
                    return true
            for (const row of part.items ?? [])
                if (row.kind === kind)
                    return true
            for (const action of part.actions ?? [])
                if (action.kind === kind)
                    return true
        }
        return false
    }

    function request(kind, value) {
        if (!kind)
            return
        // Ton geste : il se défait, mais n'est pas écrit au journal. Une
        // action sensible (arrêter un programme) se confirme d'un second geste
        const key = kind + "\n" + String(value ?? "")
        const result = NashiCore.set(kind, String(value ?? ""), confirming === key)
        if (result.confirm) {
            confirming = key
            // « Arrêter Firefox ? (oui / non) » : la ligne attend un mot, ici un geste
            question = qsTr("%1 Encore une fois pour confirmer.").arg(String(result.message).replace(/\s*\([^)]*\)\s*$/, ""))
        } else {
            confirming = ""
            question = result.failed ? result.message : ""
        }
        keep()
    }

    // Une ligne de liste : sa demande, ou ce qu'elle ouvre
    function runItem(row) {
        const ui = row.ui ?? ""
        if (ui.startsWith("password:")) {
            hide()
            passwordRequested(ui.slice(9))
        } else if (ui.startsWith("settings:")) {
            hide()
            AppLauncher.openSettings(ui.slice(9))
        } else if (row.kind === "control") {
            // Le détail d'une ligne (« la machine » → « processeur ») : il
            // remplace le contrôle, sans rien dire au-dessus de la ligne
            confirming = ""
            question = ""
            NashiCore.showControl(row.value)
        } else {
            request(row.kind, row.value)
        }
    }

    visible: shown || card.opacity > 0
    title: "Nashi Calme"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    width: 440
    height: Math.max(120, Math.min(column.implicitHeight + 60, 720))

    LayerShell.Window.scope: "nashi-osd"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    // Sans ancre : au milieu de l'écran
    LayerShell.Window.anchors: LayerShell.Window.AnchorNone
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity: interactive && shown
        ? LayerShell.Window.KeyboardInteractivityOnDemand
        : LayerShell.Window.KeyboardInteractivityNone

    Timer {
        id: hideTimer
        interval: (ephemeral.lingering ? 12000 : 5000) * ThemeManager.displayTime
        onTriggered: {
            if (hover.hovered || column.dragging)
                restart()
            else
                ephemeral.hide()
        }
    }

    HoverHandler { id: hover }

    Rectangle {
        id: card

        anchors.fill: parent
        radius: 14
        color: Calme.paper
        opacity: ephemeral.shown ? 1 : 0
        scale: ephemeral.shown ? 1 : 0.98
        Behavior on opacity { NumberAnimation { duration: Calme.normal } }
        Behavior on scale { NumberAnimation { duration: Calme.normal; easing.type: Easing.OutCubic } }

        Accessible.role: Accessible.Dialog
        Accessible.name: ephemeral.control ? ephemeral.control.title : ""

        FocusScope {
            id: column

            property bool dragging: false

            function focusFirst() {
                const first = column.nextItemInFocusChain(true)
                if (first)
                    first.forceActiveFocus()
            }

            anchors.fill: parent
            anchors.topMargin: 30
            anchors.bottomMargin: 30
            anchors.leftMargin: 40
            anchors.rightMargin: 40
            implicitHeight: stack.implicitHeight
            focus: true

            // Haut et bas passent d'un élément à l'autre, Échap ferme
            Keys.onUpPressed: nextItemInFocusChain(false)?.forceActiveFocus()
            Keys.onDownPressed: nextItemInFocusChain(true)?.forceActiveFocus()
            Keys.onEscapePressed: ephemeral.hide()
            Keys.onPressed: event => ephemeral.keep()

            Column {
                id: stack

                width: parent.width
                spacing: 22

                Repeater {
                    model: ephemeral.parts

                    delegate: Column {
                        id: partView

                        required property var modelData
                        required property int index

                        width: stack.width
                        spacing: 12

                        // Un trait entre deux parties
                        Rectangle {
                            visible: partView.index > 0
                            width: parent.width
                            height: 1
                            color: Calme.line
                        }

                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: String(partView.modelData.label ?? "").toUpperCase()
                            color: Calme.soft
                            font { family: Calme.font; pixelSize: Theme.scaled(13); letterSpacing: 3 }
                        }

                        // La valeur, en grand (sauf pour une liste)
                        Text {
                            width: parent.width
                            horizontalAlignment: Text.AlignHCenter
                            elide: Text.ElideRight
                            visible: partView.modelData.type !== "list" && text !== ""
                            text: partView.modelData.text ?? ""
                            color: Calme.ink
                            // Un long nom (une sortie audio) s'écrit plus petit
                            readonly property bool small: partView.modelData.type === "info" || text.length > 14
                            font {
                                family: Calme.font
                                pixelSize: Theme.scaled(small ? 24 : 44)
                                weight: small ? Font.Light : Font.ExtraLight
                            }
                        }

                        Loader {
                            width: parent.width
                            property var part: partView.modelData
                            active: sourceComponent !== null
                            sourceComponent: part.type === "level" ? levelPart
                                : part.type === "switch" ? switchPart
                                : part.type === "choice" ? choicePart
                                : part.type === "list" ? listPart : null
                        }

                        // Des mots qui agissent (lecture, recherche d'appareils)
                        Row {
                            anchors.horizontalCenter: parent.horizontalCenter
                            spacing: 26
                            visible: (partView.modelData.actions ?? []).length > 0

                            Repeater {
                                model: partView.modelData.actions ?? []

                                delegate: Word {
                                    required property var modelData
                                    text: modelData.label
                                    onActivated: ephemeral.request(modelData.kind, modelData.value)
                                }
                            }
                        }

                        Text {
                            width: parent.width
                            horizontalAlignment: Text.AlignHCenter
                            wrapMode: Text.WordWrap
                            visible: text !== ""
                            text: partView.modelData.hint ?? ""
                            color: Calme.faint
                            font { family: Calme.font; pixelSize: Theme.scaled(13) }
                        }
                    }
                }

                // La question d'une action sensible, ou ce qui a échoué
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    visible: text !== ""
                    text: ephemeral.question
                    color: Calme.ink
                    font { family: Calme.font; pixelSize: Theme.scaled(13) }
                    Accessible.role: Accessible.AlertMessage
                    Accessible.name: text
                }
            }
        }
    }

    // ------------------------------------------------------------
    // Les formes
    // ------------------------------------------------------------

    // Un mot qu'on clique (ou Entrée) : doux, encre au survol ou au focus
    component Word: Text {
        id: word

        property bool active: false
        property bool underline: false
        signal activated()

        color: active || wordHover.hovered || activeFocus ? Calme.ink : Calme.soft
        font { family: Calme.font; pixelSize: Theme.scaled(15) }
        activeFocusOnTab: true
        Behavior on color { ColorAnimation { duration: Calme.fast } }

        Accessible.role: Accessible.Button
        Accessible.name: text
        Accessible.onPressAction: activated()
        Keys.onReturnPressed: activated()
        Keys.onEnterPressed: activated()
        Keys.onSpacePressed: activated()

        HoverHandler { id: wordHover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: word.activated() }

        // Le choisi est souligné ; plus épais quand le choix a le clavier
        property bool focused: false
        Rectangle {
            anchors.top: parent.bottom
            anchors.topMargin: 3
            width: parent.width
            height: word.focused ? 2 : 1
            color: Calme.light
            visible: word.underline
        }
    }

    // Niveau : un trait, et un point qu'on fait glisser
    Component {
        id: levelPart

        Item {
            id: level

            readonly property var part: parent ? parent.part : ({})
            readonly property int minimum: part.min ?? 0
            readonly property real fraction: (part.value ?? 0) / 100
            // Pendant le geste, le point suit la main, pas l'aller-retour de Core
            property real dragFraction: -1
            readonly property real position: dragFraction >= 0 ? dragFraction : fraction

            function set(target) {
                const value = Math.max(minimum, Math.round(Math.max(0, Math.min(1, target)) * 100))
                dragFraction = value / 100
                NashiCore.adjust(part.set, String(value))
                ephemeral.keep()
            }

            function step(delta) {
                set(position + delta)
                NashiCore.settle()
                dragFraction = -1
            }

            width: parent ? parent.width : 0
            height: 24
            activeFocusOnTab: true

            Accessible.role: Accessible.Slider
            Accessible.name: part.label ?? ""
            Keys.onLeftPressed: step(-0.05)
            Keys.onRightPressed: step(0.05)

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width
                height: 1
                color: Calme.track
            }
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width * level.position
                height: 1
                color: Calme.ink
            }
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                x: parent.width * level.position - width / 2
                width: level.activeFocus ? 11 : 9
                height: width
                radius: width / 2
                color: Calme.ink
            }

            MouseArea {
                anchors.fill: parent
                anchors.margins: -8
                cursorShape: Qt.PointingHandCursor
                onPressed: mouse => { column.dragging = true; level.set((mouse.x - 8) / level.width) }
                onPositionChanged: mouse => {
                    if (pressed)
                        level.set((mouse.x - 8) / level.width)
                }
                onReleased: { column.dragging = false; NashiCore.settle(); level.dragFraction = -1 }
                onCanceled: { column.dragging = false; NashiCore.settle(); level.dragFraction = -1 }
                onWheel: wheel => level.step(wheel.angleDelta.y > 0 ? 0.05 : -0.05)
            }
        }
    }

    // Interrupteur : le même trait, deux arrêts, un mot de chaque côté
    Component {
        id: switchPart

        Item {
            id: toggle

            readonly property var part: parent ? parent.part : ({})
            readonly property bool on: part.on === true
            readonly property var words: part.words ?? ["", ""]

            function set(value) {
                if (value !== on)
                    ephemeral.request(value ? part.setOn : part.setOff)
                ephemeral.keep()
            }

            width: parent ? parent.width : 0
            height: 24
            activeFocusOnTab: true

            Accessible.role: Accessible.CheckBox
            Accessible.name: part.label ?? ""
            Accessible.checked: on
            Keys.onLeftPressed: set(false)
            Keys.onRightPressed: set(true)
            Keys.onSpacePressed: set(!on)
            Keys.onReturnPressed: set(!on)

            Row {
                anchors.centerIn: parent
                spacing: 16

                Word {
                    anchors.verticalCenter: parent.verticalCenter
                    text: toggle.words[0]
                    active: !toggle.on
                    activeFocusOnTab: false
                    onActivated: toggle.set(false)
                }

                Item {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 54
                    height: 24

                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: parent.width
                        height: 1
                        color: Calme.track
                    }
                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        x: toggle.on ? parent.width - width : 0
                        width: toggle.activeFocus ? 11 : 9
                        height: width
                        radius: width / 2
                        color: toggle.on ? Calme.ink : Calme.soft
                        Behavior on x { NumberAnimation { duration: Calme.fast; easing.type: Easing.OutCubic } }
                    }
                    TapHandler { onTapped: toggle.set(!toggle.on) }
                    HoverHandler { cursorShape: Qt.PointingHandCursor }
                }

                Word {
                    anchors.verticalCenter: parent.verticalCenter
                    text: toggle.words[1]
                    active: toggle.on
                    activeFocusOnTab: false
                    onActivated: toggle.set(true)
                }
            }
        }
    }

    // Choix : des mots, le choisi souligné de lumière ; des points pour des couleurs
    Component {
        id: choicePart

        Item {
            id: choice

            readonly property var part: parent ? parent.part : ({})
            readonly property var options: part.options ?? []
            readonly property bool dots: options.length > 0 && options[0].color !== undefined
            readonly property int current: options.findIndex(option => option.active)

            function pick(index) {
                const option = options[index]
                if (option && !option.active)
                    ephemeral.request(option.kind, option.value)
                ephemeral.keep()
            }

            width: parent ? parent.width : 0
            height: flow.implicitHeight
            activeFocusOnTab: true

            Accessible.role: Accessible.List
            Accessible.name: part.label ?? ""
            Keys.onLeftPressed: pick(Math.max(0, current - 1))
            Keys.onRightPressed: pick(Math.min(options.length - 1, current + 1))

            // Sur une ligne si tout tient, sinon un mot par ligne
            Row {
                id: measure
                visible: false
                spacing: choice.dots ? 14 : 22
                Repeater {
                    model: choice.options
                    delegate: Text {
                        required property var modelData
                        width: choice.dots ? 26 : implicitWidth
                        text: choice.dots ? "" : modelData.label
                        font { family: Calme.font; pixelSize: Theme.scaled(15) }
                    }
                }
            }

            Grid {
                id: flow

                anchors.horizontalCenter: parent.horizontalCenter
                columns: measure.implicitWidth <= choice.width ? Math.max(1, choice.options.length) : 1
                columnSpacing: choice.dots ? 14 : 22
                rowSpacing: 10
                horizontalItemAlignment: Grid.AlignHCenter

                Repeater {
                    model: choice.options

                    delegate: Item {
                        id: optionView

                        required property var modelData
                        required property int index

                        width: choice.dots ? 26 : Math.min(label.implicitWidth, choice.width)
                        height: choice.dots ? 26 : label.implicitHeight + 4

                        Word {
                            id: label
                            width: parent.width
                            elide: Text.ElideRight
                            visible: !choice.dots
                            text: optionView.modelData.label
                            active: optionView.modelData.active
                            underline: optionView.modelData.active
                            focused: choice.activeFocus
                            activeFocusOnTab: false
                            onActivated: choice.pick(optionView.index)
                        }

                        // Une couleur : un point, cerclé quand il est choisi
                        Rectangle {
                            visible: choice.dots
                            anchors.centerIn: parent
                            width: 26
                            height: 26
                            radius: 13
                            color: "transparent"
                            border.width: 1
                            border.color: optionView.modelData.active ? Calme.ink
                                : choice.activeFocus ? Calme.track : "transparent"

                            Rectangle {
                                anchors.centerIn: parent
                                width: 18
                                height: 18
                                radius: 9
                                color: optionView.modelData.color ?? Calme.soft
                            }
                            TapHandler { onTapped: choice.pick(optionView.index) }
                            HoverHandler { cursorShape: Qt.PointingHandCursor }
                            Accessible.role: Accessible.RadioButton
                            Accessible.name: optionView.modelData.label
                            Accessible.checked: optionView.modelData.active
                        }
                    }
                }
            }
        }
    }

    // Liste : quelques lignes, chacune une demande
    Component {
        id: listPart

        Column {
            id: list

            readonly property var part: parent ? parent.part : ({})

            width: parent ? parent.width : 0

            Repeater {
                model: list.part.items ?? []

                delegate: Item {
                    id: row

                    required property var modelData
                    required property int index
                    readonly property bool acts: (modelData.kind ?? "") !== "" || (modelData.ui ?? "") !== ""
                    readonly property bool lit: rowHover.hovered || activeFocus

                    width: list.width
                    height: 42
                    activeFocusOnTab: acts

                    Accessible.role: Accessible.Button
                    Accessible.name: modelData.title + " " + (modelData.info ?? "")
                    Accessible.onPressAction: ephemeral.runItem(modelData)
                    Keys.onReturnPressed: ephemeral.runItem(modelData)
                    Keys.onEnterPressed: ephemeral.runItem(modelData)

                    Text {
                        anchors.left: parent.left
                        anchors.leftMargin: row.lit && row.acts ? 6 : 0
                        anchors.right: info.left
                        anchors.rightMargin: 16
                        anchors.verticalCenter: parent.verticalCenter
                        elide: Text.ElideRight
                        text: row.modelData.title
                        color: row.modelData.active || (row.lit && row.acts) ? Calme.ink : Calme.soft
                        font { family: Calme.font; pixelSize: Theme.scaled(15) }
                        Behavior on anchors.leftMargin { NumberAnimation { duration: Calme.fast } }
                    }
                    Text {
                        id: info
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        text: row.modelData.info ?? ""
                        // Une valeur à lire reste lisible ; ce qui ouvre ou agit, plus discret
                        color: row.modelData.active ? Calme.light : row.acts ? Calme.faint : Calme.soft
                        font { family: Calme.font; pixelSize: Theme.scaled(13) }
                    }
                    Rectangle {
                        anchors.bottom: parent.bottom
                        width: parent.width
                        height: 1
                        color: Calme.line
                        visible: row.index < (list.part.items ?? []).length - 1
                    }

                    HoverHandler { id: rowHover; cursorShape: row.acts ? Qt.PointingHandCursor : Qt.ArrowCursor }
                    TapHandler {
                        enabled: row.acts
                        onTapped: ephemeral.runItem(row.modelData)
                    }
                }
            }
        }
    }
}
