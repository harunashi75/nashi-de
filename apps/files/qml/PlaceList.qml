pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiFiles

// Barre latérale : dossiers personnels, système et supports
ListView {
    id: placeList

    // La fenêtre (Main.qml) : l'état et les actions de Nashi Files
    required property var host

    spacing: 4
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    model: FileActions.places

    delegate: Column {
        id: placeRow

        required property var modelData
        required property int index
        readonly property bool device: !!modelData.udi
        // Premier emplacement qui n'est pas un dossier personnel
        readonly property bool systemStart: modelData.icon === "drive-harddisk-symbolic"
            && modelData.url.toString() === "file:///"

        width: placeList.width
        spacing: 4

        Text {
            visible: placeRow.index === 0 || placeRow.systemStart
            text: placeRow.index === 0 ? qsTr("Dossiers") : qsTr("Système")
            color: Theme.mutedTextColor
            font.pixelSize: Theme.fontSmall
            font.weight: Font.DemiBold
            leftPadding: 12
            topPadding: placeRow.index === 0 ? 2 : 12
            bottomPadding: 4
        }

        RowLayout {
            width: parent.width
            spacing: 0

            FilesButton {
                id: place

                Layout.fillWidth: true
                Layout.minimumWidth: 0
                quiet: true
                implicitHeight: Theme.controlHeight
                text: placeRow.modelData.name
                enabled: !placeRow.device || placeRow.modelData.mounted || !FileActions.storageBusy
                ToolTip.text: placeRow.device && !placeRow.modelData.mounted
                    ? qsTr("Monter %1").arg(text) : text
                ToolTip.visible: hovered && (label.truncated || (placeRow.device && !placeRow.modelData.mounted))
                selected: !!placeList.host.directory
                    && placeRow.modelData.url.toString() === placeList.host.directory.folder.toString()
                onClicked: {
                    if (placeRow.device && !placeRow.modelData.mounted)
                        placeList.host.mountDevice(placeRow.modelData.udi)
                    else
                        placeList.host.directory?.openFolder(placeRow.modelData.url)
                }

                contentItem: RowLayout {
                    spacing: 8

                    NIcon {
                        Layout.leftMargin: placeList.host.compact ? 6 : 12
                        source: "qrc:/qt/qml/NashiKit/icons/place-"
                            + placeList.host.placeGlyph(placeRow.modelData.icon) + ".svg"
                        tint: place.selected ? Theme.inkColor : Theme.accentTextColor
                        size: 18
                        horizontalPadding: 0
                        visible: !placeList.host.compact
                    }

                    Text {
                        id: label

                        Layout.fillWidth: true
                        Layout.leftMargin: placeList.host.compact ? 7 : 0
                        Layout.rightMargin: 5
                        textFormat: Text.PlainText
                        text: place.text
                        elide: Text.ElideRight
                        color: place.selected ? Theme.inkColor : Theme.textColor
                        font.pixelSize: placeList.host.compact ? 12 : 13
                    }
                }

                // Clic droit : menu de l'emplacement (corbeille,
                // disque…), comme Nautilus et Dolphin
                MouseArea {
                    anchors.fill: parent
                    acceptedButtons: Qt.RightButton

                    onClicked: mouse => {
                        const point = mapToItem(placeList.host.contentItem, mouse.x, mouse.y)
                        placeList.host.showPlaceMenu(placeRow.modelData, point.x, point.y)
                    }
                }
            }

            FilesButton {
                visible: placeRow.device
                enabled: !FileActions.storageBusy
                Layout.preferredWidth: 26
                implicitHeight: Theme.controlHeight
                quiet: true
                text: "⋯"
                ToolTip.text: qsTr("Actions pour %1").arg(placeRow.modelData.name)
                Accessible.name: ToolTip.text
                onClicked: {
                    const point = mapToItem(placeList.host.contentItem, 0, height)
                    placeList.host.showPlaceMenu(placeRow.modelData, point.x, point.y)
                }
            }
        }
    }
}
