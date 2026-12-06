pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

// Colonne des disques
Rectangle {
    id: list

    required property var client
    property string current: ""

    signal chosen(string path)

    radius: Theme.radiusCard
    color: Theme.surfaceColor

    function iconFor(kind) {
        return kind === "usb" || kind === "sd" ? "qrc:/qt/qml/NashiKit/icons/app-usb.svg"
            : "qrc:/qt/qml/NashiKit/icons/app-disks.svg"
    }

    ListView {
        id: view

        anchors.fill: parent
        anchors.margins: 6
        clip: true
        spacing: 2
        model: list.client.drives
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: NScrollBar {}

        delegate: Rectangle {
            id: row

            required property var modelData
            readonly property bool selected: modelData.path === list.current

            width: view.width
            height: 62
            radius: Theme.radiusControl
            color: selected ? Theme.accentSoftColor
                : hover.hovered ? Theme.surfaceHoverColor : "transparent"
            activeFocusOnTab: true
            Accessible.role: Accessible.ListItem
            Accessible.name: modelData.name + ", " + list.client.formatSize(modelData.size)
            Keys.onReturnPressed: list.chosen(modelData.path)
            Keys.onSpacePressed: list.chosen(modelData.path)
            border.width: activeFocus ? 2 : 0
            border.color: Theme.accentTextColor

            HoverHandler { id: hover }
            TapHandler {
                acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad | PointerDevice.Stylus
                onTapped: list.chosen(row.modelData.path)
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                spacing: 10

                Rectangle {
                    Layout.preferredWidth: 38
                    Layout.preferredHeight: 38
                    radius: 14
                    color: Theme.accentSofterColor

                    NIcon {
                        anchors.centerIn: parent
                        source: list.iconFor(row.modelData.kind)
                        tint: Theme.accentColor
                        size: 20
                    }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Text {
                        Layout.fillWidth: true
                        textFormat: Text.PlainText
                        text: row.modelData.name
                        color: Theme.textColor
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }
                    Text {
                        Layout.fillWidth: true
                        textFormat: Text.PlainText
                        text: (row.modelData.mediaAvailable ? list.client.formatSize(row.modelData.size) + " · " : "")
                            + row.modelData.device
                        color: Theme.mutedTextColor
                        font.pixelSize: Theme.fontCaption
                        elide: Text.ElideRight
                    }
                }
            }
        }
    }

    Text {
        anchors.centerIn: parent
        width: parent.width - 30
        visible: view.count === 0
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        text: list.client.available ? qsTr("Aucun disque.") : qsTr("UDisks ne répond pas.\nInstallez udisks2 et lancez son service.")
        color: Theme.mutedTextColor
        font.pixelSize: 13
    }
}
