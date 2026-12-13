pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

import NashiUI
import NashiKit

Window {
    id: topWindow

    required property Window shell

    signal openPanel(string page)
    signal openNotifications()
    signal showTrayOverflow()

    readonly property bool compact: width < 650
    // Panneau Nashi Vision : la marque à gauche, l'état à droite, sans pilule
    readonly property bool vision: ThemeManager.topStyle === "vision"
    readonly property real visionPad: Math.max(20, Math.min(64, width * 0.045))
    readonly property string icons: "qrc:/qt/qml/NashiKit/icons/shell-"

    // Un appareil Bluetooth est connecté (écouteurs, souris…)
    readonly property var bluetoothConnectedDevices: BluetoothControl.bluetoothEnabled
        ? BluetoothControl.bluetoothDevices.filter(device => device.connected) : []
    readonly property bool bluetoothConnected: bluetoothConnectedDevices.length > 0
    readonly property int trayLimit: Math.max(0, Math.min(6, Math.floor((width - 680 - (ThemeManager.monitorTray ? 120 : 0)
        - (ThemeManager.monitorTray && SystemStats.usbDisks.length > 0 ? 72 : 0)) / 40)))
    readonly property var activeTrayItems: TrayService.items.filter(item => !item.passive)
    readonly property var trayOverflow: activeTrayItems.slice(trayLimit)
        .concat(TrayService.items.filter(item => item.passive))
    readonly property int sideGap: vision ? 0 : compact ? 8 : Theme.desktopSideInset
    readonly property int barBottom: Theme.desktopTopInset + Theme.topBarHeight
    readonly property int reservedZone: barBottom + 6
    property date now: new Date()

    // Panneau Vision devant une fenêtre maximisée : caché pour lui laisser
    // tout l'écran, il revient quand le pointeur touche le milieu du bord haut
    // (les coins restent aux boutons des fenêtres)
    readonly property bool autoHide: vision && ThemeManager.autoHideBars
    readonly property bool covered: {
        const desktop = WorkspaceControl.desktopIds[WorkspaceControl.currentIndex]
        const name = shell.screen ? shell.screen.name : ""
        return TaskManager.windows.some(window => window.maximized && !window.minimized
            && window.screen === name
            && (!desktop || window.desktops.length === 0 || window.desktops.includes(desktop)))
    }
    readonly property bool wanted: !autoHide || !covered
    property bool revealed: true

    // 0 = caché au-dessus du bord, 1 = en place
    property real reveal: revealed ? 1 : 0
    Behavior on reveal {
        NumberAnimation {
            duration: Theme.motionNormal
            easing.type: Easing.OutCubic
        }
    }

    readonly property rect inputRect: {
        if (revealed || reveal > 0)
            return Qt.rect(0, 0, width, height)
        const strip = Math.min(760, Math.floor(width / 2))
        return Qt.rect(Math.floor((width - strip) / 2), 0, strip, 1)
    }
    onInputRectChanged: WindowMask.setInputRect(topWindow, inputRect)

    function updateReveal() {
        if (wanted) {
            revealTimer.stop()
            revealed = true
        } else if (hover.hovered === revealed) {
            revealTimer.stop()
        } else {
            revealTimer.restart()
        }
    }

    onWantedChanged: updateReveal()
    Component.onCompleted: {
        revealed = wanted
        WindowMask.setInputRect(topWindow, inputRect)
    }

    // Court délai à l'apparition, plus long avant de se cacher
    Timer {
        id: revealTimer

        interval: topWindow.revealed ? 400 : 200
        onTriggered: topWindow.revealed = topWindow.wanted || hover.hovered
    }

    HoverHandler {
        id: hover

        onHoveredChanged: topWindow.updateReveal()
    }

    visible: true
    title: "Nashi Top"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null
    width: shell.width > 0 ? shell.width : screen ? screen.width : 800
    height: reservedZone

    LayerShell.Window.scope: "nashi-top"
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.anchors: LayerShell.Window.AnchorTop
        | LayerShell.Window.AnchorLeft | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: autoHide && covered ? 0 : reservedZone
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone

    Timer {
        interval: 1000
        running: true
        repeat: true
        onTriggered: {
            const time = new Date()
            if (Math.floor(time.getTime() / 60000) !== Math.floor(topWindow.now.getTime() / 60000))
                topWindow.now = time
        }
    }

    Binding {
        target: SystemStats
        property: "active"
        value: ThemeManager.monitorTray
    }

    Rectangle {
        id: bar

        anchors.top: parent.top
        // Revenu sur une fenêtre maximisée, un fond opaque : il la recouvre
        anchors.topMargin: Theme.desktopTopInset
            - (1 - topWindow.reveal) * topWindow.barBottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: topWindow.sideGap
        anchors.rightMargin: topWindow.sideGap
        height: Theme.topBarHeight
        radius: Theme.topBarRadius
        color: !topWindow.vision || (topWindow.autoHide && topWindow.covered)
            ? Theme.panelColor : "transparent"
        border.color: topWindow.vision ? "transparent" : Theme.borderColor
        border.width: 1

        // Marque (maquette Nashi Vision)
        Row {
            visible: topWindow.vision
            anchors.left: parent.left
            anchors.leftMargin: topWindow.visionPad
            anchors.verticalCenter: parent.verticalCenter
            spacing: 10

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: 6
                height: 6
                radius: 3
                color: Theme.accentColor
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: "NASHI"
                color: Theme.mutedTextColor
                font { family: "Ubuntu"; pixelSize: 13; letterSpacing: 4 }
            }
        }

        Row {
            id: workspaceRow

            visible: !topWindow.vision
            anchors.left: parent.left
            anchors.leftMargin: topWindow.compact ? 5 : 10
            anchors.verticalCenter: parent.verticalCenter
            spacing: topWindow.compact ? 3 : 7

            Rectangle {
                id: workspaces

                readonly property int buttonWidth: topWindow.compact ? 23 : 28
                visible: WorkspaceControl.count > 0 && width >= buttonWidth + 8
                width: Math.min(workspaceButtons.implicitWidth + 8, Math.max(0, bar.width / 2 - (topWindow.compact ? 82 : 145)))
                height: 36
                radius: 18
                color: Theme.surfaceColor

                Flickable {
                    id: workspaceScroll

                    anchors.fill: parent
                    anchors.margins: 4
                    contentWidth: workspaceButtons.implicitWidth
                    contentHeight: height
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds

                    function revealCurrent() {
                        const button = workspaceRepeater.itemAt(WorkspaceControl.currentIndex)
                        if (!button)
                            return

                        if (button.x < contentX)
                            contentX = button.x
                        else if (button.x + button.width > contentX + width)
                            contentX = button.x + button.width - width
                    }

                    onWidthChanged: Qt.callLater(revealCurrent)
                    Connections {
                        target: WorkspaceControl
                        function onCurrentChanged() { Qt.callLater(workspaceScroll.revealCurrent) }
                    }

                    Row {
                        id: workspaceButtons
                        spacing: 4

                        Repeater {
                            id: workspaceRepeater

                            model: WorkspaceControl.desktopIds

                            delegate: ShellButton {
                                id: workspace

                                required property int index
                                required property string modelData
                                readonly property bool occupied: TaskManager.windows.some(window =>
                                    window.desktops.length === 0 || window.desktops.includes(modelData))

                                implicitWidth: workspaces.buttonWidth
                                implicitHeight: 28
                                quiet: true
                                text: index + 1
                                selected: index === WorkspaceControl.currentIndex
                                Accessible.name: WorkspaceControl.names[index] ?? qsTr("Espace %1").arg(text)
                                Accessible.checkable: true
                                Accessible.checked: selected

                                onClicked: WorkspaceControl.activate(index)

                                Rectangle {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    anchors.bottom: parent.bottom
                                    anchors.bottomMargin: 2
                                    visible: workspace.occupied
                                    width: 4
                                    height: 4
                                    radius: 2
                                    color: workspace.selected ? Theme.inkColor : Theme.mutedTextColor
                                }
                            }
                        }
                    }
                }
            }

            IconButton {
                iconKey: "overview"
                label: qsTr("Vue d’ensemble")
                onClicked: topWindow.openPanel("overview")
            }
        }

        ShellButton {
            id: clock

            visible: !topWindow.vision
            anchors.verticalCenter: parent.verticalCenter
            x: Math.min(Math.max((bar.width - width) / 2, workspaceRow.x + workspaceRow.width + 4),
                        statusButtons.x - width - 4)
            implicitWidth: implicitContentWidth + (topWindow.compact ? 10 : 22)
            quiet: true
            text: (bar.width >= 780
                ? topWindow.now.toLocaleDateString(Qt.locale(), qsTr("ddd d MMM")) + "  ·  "
                : "") + Qt.formatTime(topWindow.now, "HH:mm")
            Accessible.name: qsTr("Calendrier · %1").arg(text)

            onClicked: topWindow.openPanel("calendar")
        }

        // Noms des espaces (maquette Nashi Vision : #spaceNav). Entre la
        // marque et l'état, ils défilent s'ils manquent de place
        Flickable {
            id: spaceNav

            visible: topWindow.vision && WorkspaceControl.count > 0 && width >= 120
            anchors.centerIn: parent
            width: Math.max(0, Math.min(spaceRow.implicitWidth,
                bar.width - 2 * (statusButtons.width + topWindow.visionPad + 16)))
            height: 46
            contentWidth: spaceRow.implicitWidth
            contentHeight: height
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            function revealCurrent() {
                const button = spaceRepeater.itemAt(WorkspaceControl.currentIndex)
                if (!button)
                    return
                if (button.x < contentX)
                    contentX = button.x
                else if (button.x + button.width > contentX + width)
                    contentX = button.x + button.width - width
            }

            onWidthChanged: Qt.callLater(revealCurrent)
            Connections {
                target: WorkspaceControl
                function onCurrentChanged() { Qt.callLater(spaceNav.revealCurrent) }
            }

            Row {
                id: spaceRow

                spacing: 6
                // La place du nom au survol, aux deux bouts
                leftPadding: 18
                rightPadding: 18

                Repeater {
                    id: spaceRepeater

                    model: WorkspaceControl.desktopIds

                    delegate: SpaceTab {
                        required property int index

                        order: index
                        current: index === WorkspaceControl.currentIndex
                        text: WorkspaceControl.names[index] ?? qsTr("Espace %1").arg(index + 1)
                        Accessible.checkable: true
                        Accessible.checked: current
                        onClicked: WorkspaceControl.activate(index)
                    }
                }

                SpaceTab {
                    planet: false
                    text: "+"
                    Accessible.name: qsTr("Nouvel espace")
                    onClicked: WorkspaceControl.create("")
                }
            }
        }

        Row {
            id: statusButtons
            anchors.right: parent.right
            anchors.rightMargin: topWindow.vision ? topWindow.visionPad - 14 : topWindow.compact ? 5 : 10
            anchors.verticalCenter: parent.verticalCenter
            spacing: topWindow.compact ? 3 : 7

            Repeater {
                // Panneau Vision : les icônes sont dans Pulse
                model: topWindow.vision ? [] : topWindow.activeTrayItems.slice(0, topWindow.trayLimit)

                delegate: TrayButton {
                    required property var modelData
                    width: implicitWidth
                    height: implicitHeight
                    trayItem: modelData
                }
            }

            ShellButton {
                id: monitor

                // Activité du disque USB le plus occupé, -1 sans disque USB
                readonly property real usb: SystemStats.usbDisks.reduce(
                    (most, disk) => Math.max(most, disk.activity), -1)
                readonly property string summary: [
                    qsTr("Processeur %1 %").arg(Math.round(SystemStats.cpu)),
                    qsTr("Mémoire %1 %").arg(Math.round(SystemStats.memory))
                ].concat(SystemStats.gpuAvailable ? [qsTr("GPU %1 %").arg(Math.round(SystemStats.gpu))] : [])
                    .concat(SystemStats.usbDisks.map(disk =>
                        qsTr("%1 : %2 %").arg(disk.name).arg(Math.round(disk.activity)))).join("\n")

                visible: ThemeManager.monitorTray
                implicitWidth: topWindow.compact ? 29 : monitorRow.implicitWidth + 20
                Accessible.name: qsTr("Moniteur système · %1").arg(summary)
                onClicked: AppLauncher.launch("org.nashi.Monitor")

                PanelToolTip {
                    target: monitor
                    text: monitor.summary
                    wanted: monitor.hovered
                }

                contentItem: Item {
                    Row {
                        id: monitorRow

                        anchors.centerIn: parent
                        spacing: 6

                        NIcon {
                            anchors.verticalCenter: parent.verticalCenter
                            source: "qrc:/qt/qml/NashiKit/icons/app-monitor.svg"
                            tint: Theme.textColor
                            size: 18
                        }

                        // Largeur fixe : la barre ne bouge pas à chaque mesure
                        Repeater {
                            model: topWindow.compact ? [] : [SystemStats.cpu, SystemStats.memory]

                            Text {
                                required property real modelData

                                anchors.verticalCenter: parent.verticalCenter
                                width: 34
                                text: Math.round(modelData) + " %"
                                color: Theme.textColor
                                font.pixelSize: 12
                                font.features: ({ tnum: 1 })
                                horizontalAlignment: Text.AlignRight
                            }
                        }

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            visible: monitor.usb >= 0 && !topWindow.compact
                            width: 66
                            text: qsTr("USB %1 %").arg(Math.round(monitor.usb))
                            color: Theme.textColor
                            font.pixelSize: 12
                            font.features: ({ tnum: 1 })
                            horizontalAlignment: Text.AlignRight
                        }
                    }
                }
            }

            IconButton {
                visible: topWindow.trayOverflow.length > 0 && !topWindow.vision
                icon.name: "go-down-symbolic"
                label: qsTr("Afficher les icônes d’applications")
                onClicked: topWindow.showTrayOverflow()
            }

            IconButton {
                visible: ClipboardHistory.available && !topWindow.vision
                iconKey: "clipboard"
                label: qsTr("Historique du presse-papiers")
                onClicked: topWindow.openPanel("clipboard")
            }

            IconButton {
                visible: !topWindow.vision
                iconKey: "bell"
                label: qsTr("Notifications")
                onClicked: topWindow.openNotifications()

                Rectangle {
                    anchors.top: parent.top
                    anchors.right: parent.right
                    readonly property int unread: NotificationManager.unreadCount

                    visible: unread > 0
                    width: Math.max(14, unreadText.implicitWidth + 6)
                    height: 14
                    radius: 7
                    color: Theme.accentColor

                    Text {
                        id: unreadText

                        anchors.centerIn: parent
                        text: parent.unread > 9 ? "9+" : parent.unread
                        color: Theme.inkColor
                        font.pixelSize: 9
                        font.bold: true
                    }
                }
            }

            // Panneau Vision : réseau, volume et date en une ligne, qui ouvre Pulse
            ShellButton {
                id: visionStatus

                readonly property int unread: NotificationManager.unreadCount
                readonly property string network: !NetworkControl.networkConnected ? qsTr("Hors ligne")
                    : NetworkControl.networkType === "Wired" ? qsTr("Câble")
                    : NetworkControl.ssid !== "" ? NetworkControl.ssid : qsTr("Connecté")
                readonly property string sound: AudioControl.muted ? qsTr("Son coupé")
                    : qsTr("Volume %1 %").arg(AudioControl.volume)
                readonly property string summary: (topWindow.compact ? [] : [network, sound])
                    .concat([topWindow.now.toLocaleDateString(Qt.locale(), qsTr("dddd d MMMM")),
                             Qt.formatTime(topWindow.now, "HH:mm")]).join("  ·  ")

                visible: topWindow.vision
                quiet: true
                implicitWidth: statusText.implicitWidth + (unread > 0 ? 22 : 0) + 28
                Accessible.name: qsTr("Pulse · %1").arg(summary)
                onClicked: topWindow.openPanel("quick")

                contentItem: Item {
                    implicitHeight: statusText.implicitHeight

                    Row {
                        anchors.centerIn: parent
                        spacing: 10

                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            visible: visionStatus.unread > 0
                            width: 8
                            height: 8
                            radius: 4
                            color: Theme.accentColor
                        }
                        Text {
                            id: statusText

                            anchors.verticalCenter: parent.verticalCenter
                            textFormat: Text.PlainText
                            text: visionStatus.summary
                            color: visionStatus.hovered ? Theme.textColor : Theme.mutedTextColor
                            font { family: "Ubuntu"; pixelSize: 13; features: ({ tnum: 1 }) }
                        }
                    }
                }
            }

            ShellButton {
                id: status

                visible: !topWindow.vision
                implicitWidth: controls.implicitWidth + (topWindow.compact ? 12 : 26)
                Accessible.name: qsTr("Réglages rapides")
                onClicked: topWindow.openPanel("quick")

                contentItem: Item {
                    implicitWidth: controls.implicitWidth
                    implicitHeight: controls.implicitHeight

                    Row {
                        id: controls

                        anchors.centerIn: parent
                        spacing: topWindow.compact ? 4 : 8

                        NIcon {
                            anchors.verticalCenter: parent.verticalCenter
                            name: NetworkControl.networkType === "Wired" && NetworkControl.networkConnected
                                ? "network-wired-symbolic" : ""
                            source: topWindow.icons + (NetworkControl.networkConnected ? "wifi.svg" : "offline.svg")
                            tint: Theme.textColor
                            size: 20
                        }

                        // Désactivé, activé, ou au moins un appareil connecté
                        NIcon {
                            anchors.verticalCenter: parent.verticalCenter
                            visible: BluetoothControl.bluetoothAvailable
                            source: topWindow.icons + (!BluetoothControl.bluetoothEnabled
                                ? "bluetooth-off.svg"
                                : topWindow.bluetoothConnected ? "bluetooth-connected.svg" : "bluetooth.svg")
                            tint: topWindow.bluetoothConnected ? Theme.accentTextColor : Theme.textColor
                            opacity: BluetoothControl.bluetoothEnabled ? 1 : 0.6
                            size: 20
                        }

                        NIcon {
                            anchors.verticalCenter: parent.verticalCenter
                            source: topWindow.icons + (AudioControl.muted || AudioControl.volume === 0 ? "mute.svg" : "sound.svg")
                            tint: Theme.textColor
                            size: 20
                        }

                        NIcon {
                            anchors.verticalCenter: parent.verticalCenter
                            visible: PowerControl.batteryAvailable && !topWindow.compact
                            name: PowerControl.batteryCharging ? "battery-full-charging-symbolic" : ""
                            source: topWindow.icons + "battery.svg"
                            tint: Theme.textColor
                            size: 20
                        }

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            visible: PowerControl.batteryAvailable && PowerControl.batteryPercent >= 0 && !topWindow.compact
                            text: PowerControl.batteryPercent + " %"
                            color: Theme.textColor
                            font.pixelSize: 12
                        }
                    }
                }
            }

            IconButton {
                visible: !topWindow.vision
                iconKey: "power"
                label: qsTr("Session")
                onClicked: topWindow.openPanel("session")
            }
        }
    }

    component IconButton: ShellButton {
        id: button

        property string iconKey: ""
        property string label: ""
        implicitWidth: topWindow.compact ? 29 : 36
        Accessible.name: label
        icon.source: iconKey === "" ? "" : topWindow.icons + iconKey + ".svg"

        contentItem: Item {
            NIcon {
                anchors.centerIn: parent
                name: button.icon.name
                source: button.icon.source
                tint: Theme.textColor
                size: 20
            }
        }
    }

    // Un espace de travail : une petite planète. Son nom reste dessous s'il
    // en a un, sinon il apparaît au survol.
    component SpaceTab: Button {
        id: tab

        property bool current: false
        // Faux pour « + », un simple signe
        property bool planet: true
        property int order: 0

        readonly property bool named:
            !/^(desktop|bureau|workspace|espace)\s*\d*$/i.test(text)
        readonly property color tone:
            Theme.hue(1, [0, -0.14, 0.18, -0.3, 0.38, 0.08][order % 6])

        implicitHeight: 46
        implicitWidth: planet && named ? Math.max(40, label.implicitWidth + 18) : 40
        padding: 0
        hoverEnabled: true

        contentItem: Item {
            Rectangle {
                visible: tab.planet
                x: (parent.width - width) / 2
                y: 16 - height / 2
                width: tab.current ? 28 : 24
                height: width
                radius: width / 2
                color: "transparent"
                border.width: tab.visualFocus ? 2 : tab.current ? 1 : 0
                border.color: tab.visualFocus ? Theme.accentColor : tab.tone
            }
            Rectangle {
                visible: tab.planet
                x: (parent.width - width) / 2
                y: 16 - height / 2
                width: tab.current ? 17 : tab.hovered ? 15 : 12
                height: width
                radius: width / 2
                color: tab.tone
                opacity: tab.current || tab.hovered ? 1 : 0.6
                Behavior on width { NumberAnimation { duration: Theme.motionSlow } }
            }
            Text {
                id: label

                x: (parent.width - width) / 2
                y: tab.planet ? 32 : (parent.height - height) / 2 - 7
                visible: !tab.planet || tab.named || tab.hovered || tab.visualFocus
                textFormat: Text.PlainText
                text: tab.text
                color: tab.current || tab.hovered ? Theme.textColor : Theme.mutedTextColor
                font { family: "Ubuntu"; pixelSize: tab.planet ? 11 : 17 }
            }
        }

        background: null
    }
}
