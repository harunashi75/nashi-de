pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

// Onglet Processus : liste triable, regroupée par programme, avec les
// actions arrêter / forcer / suspendre / reprendre
ColumnLayout {
    id: page

    required property var processes

    property string selectedKey: ""
    property string selectedName: ""
    property string selectedCommand: ""
    property int selectedCount: 1
    property bool selectedOwn: false
    property string error: ""
    property string pending: ""   // « term » ou « kill », en attente de confirmation

    readonly property bool wide: width >= 760
    readonly property var columns: [
        { key: "name", text: qsTr("Nom"), width: 0 },
        { key: "user", text: qsTr("Utilisateur"), width: wide ? 110 : 0 },
        { key: "pid", text: qsTr("PID"), width: 64 },
        { key: "cpu", text: qsTr("CPU"), width: 68 },
        { key: "memory", text: qsTr("Mémoire"), width: 88 },
        { key: "disk", text: qsTr("Disque"), width: 92 }
    ]

    function totalFor(key) {
        switch (key) {
        case "cpu": return Fmt.percent(page.processes.totalCpu, 1)
        case "memory": return Fmt.size(page.processes.totalMemory)
        case "disk": return Fmt.rate(page.processes.totalDisk)
        case "pid": return page.processes.processCount
        }
        return ""
    }

    function run(action) {
        page.error = page.processes.send(page.selectedKey, action) ? ""
            : qsTr("Impossible d’agir sur « %1 » (processus d’un autre compte ou déjà terminé).").arg(page.selectedName)
        page.processes.refresh()
    }

    spacing: 8

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        NTextField {
            Layout.fillWidth: true
            placeholderText: qsTr("Rechercher un processus, un utilisateur ou un PID")
            Accessible.name: placeholderText
            onTextChanged: page.processes.filter = text
        }

        Text {
            text: qsTr("Regrouper")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }

        NSwitch {
            checked: page.processes.grouped
            Accessible.name: qsTr("Regrouper par programme")
            onToggled: value => page.processes.grouped = value
        }

        Text {
            text: qsTr("Les miens")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
        }

        NSwitch {
            checked: page.processes.onlyMine
            Accessible.name: qsTr("Seulement mes processus")
            onToggled: value => page.processes.onlyMine = value
        }
    }

    // En-têtes : clic pour trier, totaux dessous
    RowLayout {
        Layout.fillWidth: true
        Layout.rightMargin: 21
        Layout.leftMargin: 9
        spacing: 10

        Repeater {
            model: page.columns

            Item {
                id: header

                required property var modelData
                readonly property bool sorted: page.processes.sortKey === modelData.key

                Layout.fillWidth: modelData.width === 0
                Layout.preferredWidth: modelData.width
                visible: modelData.width !== 0 || modelData.key === "name"
                implicitHeight: 38

                Column {
                    anchors.fill: parent

                    Row {
                        layoutDirection: header.modelData.key === "name" || header.modelData.key === "user"
                            ? Qt.LeftToRight : Qt.RightToLeft
                        width: parent.width
                        spacing: 4

                        Text {
                            text: header.modelData.text
                            color: header.sorted ? Theme.accentTextColor : Theme.mutedTextColor
                            font.pixelSize: Theme.fontSmall
                            font.weight: header.sorted ? Font.DemiBold : Font.Normal
                        }

                        Text {
                            visible: header.sorted
                            text: page.processes.sortDescending ? "▾" : "▴"
                            color: Theme.accentTextColor
                            font.pixelSize: Theme.fontSmall
                        }
                    }

                    Text {
                        width: parent.width
                        text: page.totalFor(header.modelData.key)
                        color: Theme.textColor
                        font.pixelSize: Theme.fontSmall
                        font.features: ({ tnum: 1 })
                        horizontalAlignment: header.modelData.key === "name" || header.modelData.key === "user"
                            ? Text.AlignLeft : Text.AlignRight
                        elide: Text.ElideRight
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    Accessible.role: Accessible.Button
                    Accessible.name: qsTr("Trier par %1").arg(header.modelData.text)
                    onClicked: page.processes.sortBy(header.modelData.key)
                }
            }
        }
    }

    ListView {
        id: list

        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        spacing: 1
        boundsBehavior: Flickable.StopAtBounds
        model: page.processes
        ScrollBar.vertical: NScrollBar {}

        delegate: ItemDelegate {
            id: row

            required property string key
            required property int pid
            required property string name
            required property string user
            required property string state
            required property int threads
            required property real cpu
            required property real memory
            required property real disk
            required property string command
            required property int count
            required property int depth
            required property bool expanded
            required property bool own

            readonly property bool group: count > 1 && depth === 0

            width: ListView.view.width - 12
            height: 34
            padding: 9
            topPadding: 0
            bottomPadding: 0
            Accessible.name: name + ", " + (group ? qsTr("%n processus", "", count) : qsTr("processus %1").arg(pid))
            onClicked: {
                page.selectedKey = key
                page.selectedName = name
                page.selectedCommand = command
                page.selectedCount = count
                page.selectedOwn = own
                page.error = ""
            }
            onDoubleClicked: if (group) page.processes.toggleExpanded(key)

            background: Rectangle {
                radius: Theme.radiusMenuItem
                color: row.key === page.selectedKey ? Theme.accentSoftColor
                    : row.hovered ? Theme.surfaceHoverColor
                    : row.depth > 0 ? Theme.accentSofterColor : "transparent"
                border.width: row.visualFocus ? 2 : 0
                border.color: Theme.accentTextColor
            }

            contentItem: RowLayout {
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Item {
                        Layout.preferredWidth: 18 + row.depth * 18
                        Layout.preferredHeight: 18

                        Text {
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            visible: row.group
                            text: row.expanded ? "▾" : "▸"
                            color: Theme.mutedTextColor
                            font.pixelSize: Theme.fontSmall

                            MouseArea {
                                anchors.fill: parent
                                anchors.margins: -6
                                cursorShape: Qt.PointingHandCursor
                                Accessible.role: Accessible.Button
                                Accessible.name: row.expanded ? qsTr("Replier") : qsTr("Déplier")
                                onClicked: page.processes.toggleExpanded(row.key)
                            }
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        textFormat: Text.PlainText
                        text: row.name + (row.group ? "  (" + row.count + ")" : "")
                        color: row.state === "Suspendu" ? Theme.mutedTextColor : Theme.textColor
                        font.pixelSize: 13
                        elide: Text.ElideRight
                    }
                }

                Text {
                    Layout.preferredWidth: page.wide ? 110 : 0
                    visible: page.wide
                    textFormat: Text.PlainText
                    text: row.user
                    color: Theme.mutedTextColor
                    font.pixelSize: Theme.fontSmall
                    elide: Text.ElideRight
                }

                Text {
                    Layout.preferredWidth: 64
                    text: row.pid > 0 ? row.pid : ""
                    color: Theme.mutedTextColor
                    font.pixelSize: Theme.fontSmall
                    horizontalAlignment: Text.AlignRight
                }

                Text {
                    Layout.preferredWidth: 68
                    text: Fmt.percent(row.cpu, 1)
                    color: row.cpu >= 50 ? Theme.accentTextColor : Theme.textColor
                    font.pixelSize: Theme.fontSmall
                    font.features: ({ tnum: 1 })
                    horizontalAlignment: Text.AlignRight
                }

                Text {
                    Layout.preferredWidth: 88
                    text: Fmt.size(row.memory)
                    color: Theme.textColor
                    font.pixelSize: Theme.fontSmall
                    font.features: ({ tnum: 1 })
                    horizontalAlignment: Text.AlignRight
                }

                Text {
                    Layout.preferredWidth: 92
                    text: row.disk > 0 ? Fmt.rate(row.disk) : "—"
                    color: row.disk > 0 ? Theme.textColor : Theme.subtleTextColor
                    font.pixelSize: Theme.fontSmall
                    font.features: ({ tnum: 1 })
                    horizontalAlignment: Text.AlignRight
                }
            }
        }
    }

    Text {
        Layout.fillWidth: true
        visible: page.selectedCommand !== "" && page.error === ""
        textFormat: Text.PlainText
        text: page.selectedCommand
        color: Theme.subtleTextColor
        font.pixelSize: Theme.fontCaption
        elide: Text.ElideMiddle
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        Text {
            Layout.fillWidth: true
            textFormat: Text.PlainText
            text: page.error !== "" ? page.error
                : page.selectedKey !== "" ? page.selectedName
                    + (page.selectedCount > 1 ? " · " + qsTr("%n processus", "", page.selectedCount) : "")
                : qsTr("%n processus", "", page.processes.processCount)
            color: page.error !== "" ? Theme.dangerColor : Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
            elide: Text.ElideRight
        }

        NButton {
            text: qsTr("Suspendre")
            enabled: page.selectedKey !== ""
            onClicked: page.run("stop")
        }

        NButton {
            text: qsTr("Reprendre")
            enabled: page.selectedKey !== ""
            onClicked: page.run("cont")
        }

        NButton {
            text: qsTr("Arrêter")
            enabled: page.selectedKey !== ""
            onClicked: { page.pending = "term"; confirm.open() }
        }

        NButton {
            text: qsTr("Forcer l’arrêt")
            enabled: page.selectedKey !== ""
            onClicked: { page.pending = "kill"; confirm.open() }
        }
    }

    NDialog {
        id: confirm

        anchors.centerIn: Overlay.overlay
        width: Math.min(420, page.width - 40)
        modal: true
        title: (page.pending === "kill" ? qsTr("Forcer l’arrêt de %1 ?") : qsTr("Arrêter %1 ?")).arg(page.selectedName)
        standardButtons: Dialog.Cancel | Dialog.Ok

        contentItem: Text {
            width: confirm.availableWidth
            text: page.pending === "kill"
                ? qsTr("Le processus sera tué immédiatement, sans pouvoir enregistrer. Les données non enregistrées seront perdues.")
                : qsTr("Les données non enregistrées de ce processus peuvent être perdues.")
            color: Theme.textColor
            font.pixelSize: 13
            wrapMode: Text.Wrap
        }

        onAccepted: {
            page.run(page.pending)
            page.selectedKey = ""
            page.selectedCommand = ""
        }
    }
}
