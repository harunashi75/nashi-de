pragma ComponentBehavior: Bound

import QtQuick
import NashiUI
import NashiKit

// Le menu d'une application en fond, dans Pulse : une constellation qui se
// déplie sous son astre, une étoile par choix, les sous-menus à côté.
Item {
    id: menu

    // Centre de l'astre cliqué
    property point star
    property bool open: false
    // Les niveaux au-dessus du sous-menu montré
    property var levels: []
    property int openedEntry: -1
    property bool loading: false
    property real born: 0

    visible: open
    z: 20

    function start() {
        if (!open) {
            open = true
            born = 0
            unfold.restart()
            forceActiveFocus()
        }
    }

    function back() {
        if (levels.length === 0) {
            TrayService.closeMenu()
            return
        }
        levels = levels.slice(0, -1)
        openedEntry = -1
        loading = true
        TrayService.menuBack()
    }

    function choose(entry, fromParent) {
        if (fromParent) {
            const same = entry.id === openedEntry
            back()
            if (same)
                return
        }
        if (entry.submenu) {
            levels = levels.concat([TrayService.menu])
            openedEntry = entry.id
            loading = true
        }
        TrayService.selectMenuEntry(entry.id, entry.submenu, Date.now() >>> 0)
    }

    Keys.onEscapePressed: back()

    NumberAnimation {
        id: unfold
        target: menu
        property: "born"
        from: 0
        to: 1
        duration: Theme.reduceMotion ? 0 : 380
    }

    Connections {
        target: TrayService

        function onMenuOpened() {
            menu.start()
        }
        function onMenuChanged() {
            menu.loading = false
        }
        function onMenuClosed() {
            menu.open = false
            menu.levels = []
            menu.openedEntry = -1
        }
    }

    // Le reste de Pulse s'efface un peu derrière le menu
    Rectangle {
        anchors.fill: parent
        color: Theme.basePanelColor
        opacity: menu.born * 0.55
    }

    // Un clic ailleurs referme
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        onClicked: TrayService.closeMenu()
    }

    Strand {
        id: first

        fromX: menu.star.x
        fromY: menu.star.y
        entries: menu.levels.length > 0 ? menu.levels[menu.levels.length - 1] : TrayService.menu
        parentStrand: menu.levels.length > 0
    }

    Strand {
        visible: menu.levels.length > 0 && !menu.loading
        fromX: first.x + first.widest - 8
        fromY: first.y + first.openedY
        entries: menu.levels.length > 0 ? TrayService.menu : []
    }

    // Une colonne d'étoiles reliées, qui part du point donné
    component Strand: Flickable {
        id: strand

        property real fromX
        property real fromY
        property var entries: []
        property bool parentStrand: false

        readonly property real rowHeight: 34
        readonly property real total: rows.implicitHeight
        readonly property real widest: Math.min(290, 62 + entries.reduce(
            (width, entry) => Math.max(width, metrics.advanceWidth(entry.label)), 0))
        // Hauteur, dans la colonne, de l'entrée dont le sous-menu est ouvert
        readonly property real openedY: {
            let y = 0
            for (const entry of entries) {
                if (entry.id === menu.openedEntry)
                    break
                y += entry.separator ? 12 : rowHeight
            }
            return Math.max(0, y - contentY)
        }

        x: Math.min(fromX + 30, menu.width - 320)
        y: Math.max(12, Math.min(fromY + 24, menu.height - total - 12))
        width: 320
        height: Math.min(total, menu.height - 24)
        contentHeight: total
        boundsBehavior: Flickable.StopAtBounds
        clip: total > height

        FontMetrics {
            id: metrics
            font { family: "Ubuntu"; pixelSize: 13 }
        }

        Column {
            id: rows

            Repeater {
                model: strand.entries

                delegate: Item {
                    id: choice

                    required property var modelData
                    required property int index

                    readonly property bool separator: modelData.separator
                    readonly property real sway: 14 + Math.sin(index * 1.7) * 7
                    readonly property bool leaving: /^(quit|exit|close|fermer)/i.test(modelData.label)
                    readonly property real shown: Math.max(0, Math.min(1, menu.born * 3 - index * 0.18))

                    width: 320
                    height: separator ? 12 : strand.rowHeight
                    opacity: shown * (modelData.enabled ? 1 : 0.5)

                    function activate() {
                        if (!separator && modelData.enabled)
                            menu.choose(modelData, strand.parentStrand)
                    }

                    activeFocusOnTab: !separator
                    Accessible.ignored: separator
                    Accessible.role: Accessible.MenuItem
                    Accessible.name: modelData.label
                    Accessible.checkable: modelData.toggle !== ""
                    Accessible.checked: modelData.checked
                    Accessible.onPressAction: choice.activate()
                    Keys.onReturnPressed: activate()
                    Keys.onSpacePressed: activate()
                    Keys.onUpPressed: nextItemInFocusChain(false).forceActiveFocus(Qt.BacktabFocusReason)
                    Keys.onDownPressed: nextItemInFocusChain(true).forceActiveFocus(Qt.TabFocusReason)

                    // Le fil vers l'étoile précédente
                    Rectangle {
                        readonly property real tx: (choice.index > 0
                            ? 14 + Math.sin((choice.index - 1) * 1.7) * 7 : -16) - choice.sway
                        readonly property real ty: choice.index > 0 ? -strand.rowHeight : -24

                        visible: !choice.separator
                        x: choice.sway
                        y: choice.height / 2
                        width: Math.hypot(tx, ty)
                        height: 1
                        antialiasing: true
                        transformOrigin: Item.Left
                        rotation: Math.atan2(ty, tx) * 180 / Math.PI
                        color: Theme.withAlpha(Theme.accentColor, 0.35)
                    }
                    Rectangle {
                        visible: !choice.separator
                        x: choice.sway - 15
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.min(290, label.implicitWidth + 62)
                        height: 30
                        radius: 15
                        color: mouse.containsMouse || choice.activeFocus || choice.modelData.id === menu.openedEntry
                            ? Theme.surfaceHoverColor : Theme.withAlpha(Theme.basePanelColor, 0.96)
                        border.width: choice.activeFocus ? 2 : 0
                        border.color: Theme.accentTextColor

                        // L'étoile : pleine, ou un anneau si la case est décochée
                        Rectangle {
                            readonly property real size: choice.modelData.checked ? 12 : 8

                            x: 15 - size / 2
                            anchors.verticalCenter: parent.verticalCenter
                            width: size
                            height: size
                            radius: size / 2
                            color: choice.modelData.toggle !== "" && !choice.modelData.checked ? "transparent"
                                : choice.leaving ? "#ff9fb2" : Theme.accentColor
                            border.color: choice.leaving ? "#ff9fb2" : Theme.accentColor
                        }
                        Text {
                            id: label
                            x: 31
                            width: parent.width - 52
                            anchors.verticalCenter: parent.verticalCenter
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            text: choice.modelData.label
                            color: choice.leaving ? Theme.dangerColor : Theme.textColor
                            font { family: "Ubuntu"; pixelSize: 13 }
                        }
                        Text {
                            anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
                            visible: choice.modelData.submenu
                            text: "›"
                            color: Theme.mutedTextColor
                            font.pixelSize: 16
                        }
                        MouseArea {
                            id: mouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: choice.activate()
                        }
                    }
                }
            }
        }
    }
}
