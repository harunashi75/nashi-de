pragma ComponentBehavior: Bound

import QtQuick

import NashiKit
import NashiSettings

// Liens : toi au centre. Un objet approché se relie, éloigné se libère.
OrbitScene {
    id: scene

    readonly property bool powered: BluetoothControl.bluetoothEnabled
    readonly property var devices: {
        const list = []
        if (NetworkControl.wifiAvailable)
            list.push({ address: "wifi", name: NetworkControl.wifiEnabled && NetworkControl.ssid !== ""
                            ? NetworkControl.ssid : "Wi-Fi",
                        glyph: "≋", connected: NetworkControl.wifiEnabled, paired: true })
        if (powered)
            for (const device of BluetoothControl.bluetoothDevices) {
                if (list.length >= 9)
                    break
                const icon = device.icon || ""
                list.push({ address: device.address, name: device.name, connected: device.connected,
                            paired: device.paired,
                            glyph: icon.startsWith("audio") ? "♫" : icon.startsWith("input") ? "◖"
                                : icon.startsWith("phone") ? "▯" : icon.startsWith("printer") ? "▤" : "◉" })
            }
        return list
    }
    readonly property int linked: devices.filter(d => d.connected).length
    // Rafraîchit les traits pendant qu'on tient un objet
    property int motion: 0

    name: qsTr("Liens")
    page: "bluetooth"
    help: powered ? qsTr("Approche un objet de toi pour le relier. Éloigne-le pour le libérer. Touche-toi pour couper le Bluetooth.")
                  : qsTr("Le Bluetooth dort. Touche-toi pour le réveiller.")
    status: (linked === 0 ? qsTr("rien près de toi") : qsTr("%n objet(s) près de toi", "", linked))
        + (NetworkControl.networkConnected ? "" : "  ·  " + qsTr("hors ligne"))

    onDevicesChanged: repaint()
    onMotionChanged: repaint()

    // Chercher ce qui est proche tant que la scène est ouverte
    Component.onCompleted: if (!compact && powered) BluetoothControl.startDiscovery()
    Component.onDestruction: if (!compact && powered) BluetoothControl.stopDiscovery()

    function step(dx, dy) {}
    function inside(x, y) { return Math.hypot(x / (reach * 1.12), y / (reach * 0.9)) < 1 }

    painter: (ctx, w, h) => {
        const x = w / 2, y = h / 2, R = reach
        if (compact) {
            disc(ctx, x, y, R * 0.15, tint(1))
            devices.forEach((d, i) => {
                const a = i * 2 * Math.PI / Math.max(1, devices.length) + t * (d.connected ? 0.4 : 0.12)
                const q = R * (d.connected ? 0.45 : 0.82)
                const px = x + Math.cos(a) * q, py = y + Math.sin(a) * q
                if (d.connected) {
                    ctx.strokeStyle = tint(0.4)
                    ctx.beginPath()
                    ctx.moveTo(x, y)
                    ctx.lineTo(px, py)
                    ctx.stroke()
                }
                disc(ctx, px, py, d.connected ? 6 : 3, tint(d.connected ? 1 : 0.45, i * 0.05))
            })
            return
        }
        glow(ctx, x, y, R * 0.8, 0.22, 0)
        for (let i = 0; i < 72; ++i) {
            const a = i / 72 * 2 * Math.PI
            disc(ctx, x + Math.cos(a) * R * 1.12, y + Math.sin(a) * R * 0.9, 1.5, tint(0.5))
        }
        for (let i = 0; i < nodes.count; ++i) {
            const node = nodes.itemAt(i)
            if (!node || !node.modelData.connected)
                continue
            const px = node.x + node.width / 2, py = node.y + node.height / 2
            ctx.strokeStyle = tint(0.55, i * 0.04)
            ctx.lineWidth = 2
            ctx.beginPath()
            ctx.moveTo(x, y)
            ctx.quadraticCurveTo((x + px) / 2 + Math.sin(t * 2 + i) * 22, (y + py) / 2, px, py)
            ctx.stroke()
        }
    }

    // Toi
    Rectangle {
        anchors.centerIn: parent
        visible: !scene.compact
        width: 66
        height: 66
        radius: 33
        color: scene.powered ? Theme.accentColor : Theme.cardColor
        border.width: activeFocus ? 2 : 1
        border.color: Theme.accentColor
        activeFocusOnTab: true
        Accessible.role: Accessible.CheckBox
        Accessible.name: "Bluetooth"
        Accessible.checked: scene.powered
        Keys.onSpacePressed: tap.act()

        Text {
            anchors.centerIn: parent
            text: qsTr("toi")
            color: scene.powered ? Theme.inkColor : Theme.mutedTextColor
            font.pixelSize: 15
        }
        MouseArea {
            id: tap
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            function act() {
                if (!BluetoothControl.bluetoothAvailable)
                    return
                const on = !scene.powered
                BluetoothControl.setBluetoothEnabled(on)
                if (on)
                    BluetoothControl.startDiscovery()
            }
            onClicked: act()
        }
    }

    Repeater {
        id: nodes

        model: scene.compact ? [] : scene.devices

        Item {
            id: node

            required property var modelData
            required property int index

            // Sa place : près de toi s'il est relié, loin sinon
            readonly property real place: index * 2 * Math.PI / Math.max(1, scene.devices.length) - 1.2
            readonly property real away: modelData.connected ? 0.6 : 1.3
            readonly property real homeX: scene.width / 2 + Math.cos(place) * scene.reach * away - width / 2
            readonly property real homeY: scene.height / 2 + Math.sin(place) * scene.reach * away * 0.82 - height / 2

            width: 54
            height: 54
            x: homeX
            y: homeY
            onXChanged: scene.motion++
            onYChanged: scene.motion++

            Behavior on x { enabled: !grip.drag.active; NumberAnimation { duration: Theme.motionNormal; easing.type: Easing.OutCubic } }
            Behavior on y { enabled: !grip.drag.active; NumberAnimation { duration: Theme.motionNormal; easing.type: Easing.OutCubic } }

            activeFocusOnTab: true
            Accessible.role: Accessible.Button
            Accessible.name: modelData.name
            Keys.onSpacePressed: link(!modelData.connected)

            function link(wanted) {
                const d = modelData
                if (wanted === d.connected)
                    return
                if (d.address === "wifi") {
                    NetworkControl.setWifiEnabled(wanted)
                } else if (!wanted) {
                    BluetoothControl.disconnectBluetoothDevice(d.address)
                } else if (d.paired) {
                    BluetoothControl.connectBluetoothDevice(d.address)
                } else {
                    // Un nouvel objet demande parfois un code : la page s'en charge
                    scene.details("bluetooth")
                    return
                }
                scene.say(wanted ? qsTr("Je relie %1.").arg(d.name) : qsTr("%1 est libre.").arg(d.name))
            }

            Rectangle {
                anchors.fill: parent
                radius: width / 2
                color: node.modelData.connected ? Theme.accentColor : Theme.cardColor
                border.width: node.activeFocus ? 2 : 1
                border.color: Theme.accentColor

                Text {
                    anchors.centerIn: parent
                    text: node.modelData.glyph
                    color: node.modelData.connected ? Theme.inkColor : Theme.textColor
                    font.pixelSize: 20
                }
            }
            Text {
                anchors.top: parent.bottom
                anchors.topMargin: 4
                anchors.horizontalCenter: parent.horizontalCenter
                width: 120
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: node.modelData.name
                color: Theme.textColor
                font.pixelSize: 12
            }

            MouseArea {
                id: grip

                anchors.fill: parent
                cursorShape: drag.active ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                preventStealing: true
                drag.target: node
                drag.threshold: 4
                onReleased: {
                    if (!drag.active)
                        return
                    const wanted = scene.inside(node.x + node.width / 2 - scene.width / 2,
                                                node.y + node.height / 2 - scene.height / 2)
                    node.x = Qt.binding(() => node.homeX)
                    node.y = Qt.binding(() => node.homeY)
                    node.link(wanted)
                }
            }
        }
    }
}
