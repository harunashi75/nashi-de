pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiMonitor

NWindow {
    id: window

    required property var stats
    required property var processes

    property string page: "overview"
    property int selectedPid: 0
    property string selectedName: ""
    property string error: ""

    function size(bytes) {
        const units = ["o", "Kio", "Mio", "Gio", "Tio"]
        let unit = 0
        while (bytes >= 1024 && unit < units.length - 1) {
            bytes /= 1024
            ++unit
        }
        return bytes.toLocaleString(Qt.locale("fr_FR"), "f", unit < 2 ? 0 : 1) + " " + units[unit]
    }

    function usage(used, total) {
        return size(used) + " sur " + size(total)
    }

    title: "Moniteur système"
    iconSource: "qrc:/nashi/icons/org.nashi.Monitor.svg"
    glyphSource: "qrc:/qt/qml/NashiKit/icons/app-monitor.svg"
    width: 620
    height: 600
    minimumWidth: 440
    minimumHeight: 420
    visible: true

    // La liste n'est lue que lorsqu'elle est affichée
    Binding {
        target: window.processes
        property: "active"
        value: window.page === "processes" && window.visibility !== Window.Minimized
    }

    headerItems: NWindowButton {
        id: menuButton

        iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
        flat: true
        Accessible.name: "Menu du Moniteur système"
        onClicked: menu.visible ? menu.close()
            : menu.popup(menuButton, width - menu.width, height + 8)
    }

    NMenu {
        id: menu

        // Un appui sur le bouton ne ferme pas : son clic s'en charge
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        NMenuItem {
            text: "Actualiser"
            onTriggered: {
                window.stats.refresh()
                if (window.page === "processes")
                    window.processes.refresh()
            }
        }
    }

    Shortcut {
        sequences: [StandardKey.Refresh]
        onActivated: {
            window.stats.refresh()
            if (window.page === "processes")
                window.processes.refresh()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: window.contentMargin
        spacing: 12

        NSegmented {
            Layout.alignment: Qt.AlignHCenter
            options: [
                { value: "overview", text: "Aperçu" },
                { value: "processes", text: "Processus" }
            ]
            current: window.page
            onActivated: value => window.page = value
        }

        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: window.page === "overview"
            contentHeight: cards.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: NScrollBar {}

            ColumnLayout {
                id: cards

                width: parent.width - 12
                spacing: 10

                UsageCard {
                    Layout.fillWidth: true
                    title: "CPU"
                    value: window.stats.cpu
                }

                UsageCard {
                    Layout.fillWidth: true
                    visible: window.stats.gpuAvailable
                    title: "GPU"
                    value: window.stats.gpu
                    detail: [
                        window.stats.gpuMemoryTotal > 0 ? "Mémoire vidéo : "
                            + window.usage(window.stats.gpuMemoryUsed, window.stats.gpuMemoryTotal) : "",
                        window.stats.gpuTemperature > 0
                            ? Math.round(window.stats.gpuTemperature) + " °C" : ""
                    ].filter(part => part !== "").join(" · ")
                }

                UsageCard {
                    Layout.fillWidth: true
                    title: "Mémoire"
                    value: window.stats.memory
                    detail: window.usage(window.stats.memoryUsed, window.stats.memoryTotal)
                }

                UsageCard {
                    Layout.fillWidth: true
                    visible: window.stats.swapTotal > 0
                    title: "Mémoire d’échange"
                    value: window.stats.swap
                    detail: window.usage(window.stats.swapUsed, window.stats.swapTotal)
                }

                UsageCard {
                    Layout.fillWidth: true
                    title: "Disque"
                    value: window.stats.disk
                    detail: window.usage(window.stats.diskUsed, window.stats.diskTotal)
                }

                // Un compteur par disque USB : le % est son activité
                Repeater {
                    model: window.stats.usbDisks.length

                    UsageCard {
                        required property int index
                        readonly property var disk: window.stats.usbDisks[index]
                            ?? ({ name: "", activity: 0, readRate: 0, writeRate: 0, used: 0, total: 0 })

                        Layout.fillWidth: true
                        title: "USB " + disk.name + " · activité"
                        value: disk.activity
                        detail: "Lecture " + window.size(disk.readRate) + "/s · Écriture "
                            + window.size(disk.writeRate) + "/s"
                            + (disk.total > 0 ? "\n" + window.usage(disk.used, disk.total) + " occupés" : "")
                    }
                }
            }
        }

        ColumnLayout {
            visible: window.page === "processes"
            spacing: 8

            RowLayout {
                spacing: 8

                NTextField {
                    Layout.fillWidth: true
                    placeholderText: "Rechercher un processus"
                    Accessible.name: placeholderText
                    onTextChanged: window.processes.filter = text
                }

                NSegmented {
                    implicitWidth: 240
                    options: [
                        { value: "cpu", text: "CPU" },
                        { value: "memory", text: "Mémoire" },
                        { value: "name", text: "Nom" }
                    ]
                    current: window.processes.sortKey
                    onActivated: value => window.processes.sortKey = value
                }
            }

            ListView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 2
                boundsBehavior: Flickable.StopAtBounds
                model: window.processes
                ScrollBar.vertical: NScrollBar {}

                delegate: ItemDelegate {
                    id: row

                    required property int pid
                    required property string name
                    required property real cpu
                    required property real memory

                    width: ListView.view.width
                    padding: 9
                    Accessible.name: name + ", processus " + pid
                    onClicked: {
                        window.selectedPid = pid
                        window.selectedName = name
                        window.error = ""
                    }

                    background: Rectangle {
                        radius: Theme.radiusMenuItem
                        color: row.pid === window.selectedPid ? Theme.accentSoftColor
                            : row.hovered ? Theme.surfaceHoverColor : "transparent"
                        border.width: row.visualFocus ? 2 : 0
                        border.color: Theme.accentTextColor
                    }

                    contentItem: RowLayout {
                        spacing: 10

                        Text {
                            Layout.fillWidth: true
                            textFormat: Text.PlainText
                            text: row.name
                            color: Theme.textColor
                            font.pixelSize: 13
                            elide: Text.ElideRight
                        }

                        Text {
                            Layout.preferredWidth: 60
                            text: row.pid
                            color: Theme.mutedTextColor
                            font.pixelSize: Theme.fontSmall
                            horizontalAlignment: Text.AlignRight
                        }

                        Text {
                            Layout.preferredWidth: 60
                            text: row.cpu.toLocaleString(Qt.locale("fr_FR"), "f", 1) + " %"
                            color: Theme.textColor
                            font.pixelSize: Theme.fontSmall
                            font.features: ({ tnum: 1 })
                            horizontalAlignment: Text.AlignRight
                        }

                        Text {
                            Layout.preferredWidth: 80
                            text: window.size(row.memory)
                            color: Theme.textColor
                            font.pixelSize: Theme.fontSmall
                            font.features: ({ tnum: 1 })
                            horizontalAlignment: Text.AlignRight
                        }
                    }
                }
            }

            RowLayout {
                Text {
                    Layout.fillWidth: true
                    textFormat: Text.PlainText
                    text: window.error !== "" ? window.error
                        : window.selectedPid > 0 ? window.selectedName + " (" + window.selectedPid + ")"
                        : window.processes.count + " processus"
                    color: window.error !== "" ? Theme.dangerColor : Theme.mutedTextColor
                    font.pixelSize: Theme.fontSmall
                    elide: Text.ElideRight
                }

                NButton {
                    text: "Arrêter le processus"
                    enabled: window.selectedPid > 0
                    onClicked: confirm.open()
                }
            }
        }
    }

    NDialog {
        id: confirm

        anchors.centerIn: Overlay.overlay
        width: Math.min(400, window.width - 40)
        modal: true
        title: "Arrêter " + window.selectedName + " ?"
        standardButtons: Dialog.Cancel | Dialog.Ok

        contentItem: Text {
            text: "Les données non enregistrées de ce processus peuvent être perdues."
            color: Theme.textColor
            font.pixelSize: 13
            wrapMode: Text.Wrap
        }

        onAccepted: {
            window.error = window.processes.terminate(window.selectedPid)
                ? "" : "Impossible d’arrêter " + window.selectedName + "."
            window.selectedPid = 0
            window.processes.refresh()
        }
    }
}
