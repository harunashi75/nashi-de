pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiFiles

// Barre latérale : dossiers personnels, système et supports, en pastilles
// rondes comme les boutons de Pulse. Le nom est dans l'info-bulle
ListView {
    id: placeList

    // La fenêtre (Main.qml) : l'état et les actions de Nashi Files
    required property var host
    readonly property int bubbleSize: host.compact ? 40 : 48

    spacing: 8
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
        spacing: 8

        // Sépare les dossiers personnels du système
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: placeRow.systemStart
            width: 24
            height: 2
            radius: 1
            color: Theme.borderColor
        }

        FilesButton {
            id: place

            anchors.horizontalCenter: parent.horizontalCenter
            implicitWidth: placeList.bubbleSize
            implicitHeight: placeList.bubbleSize
            radius: width / 2
            text: placeRow.modelData.name
            enabled: !placeRow.device || placeRow.modelData.mounted || !FileActions.storageBusy
            // Un support non monté reste en retrait
            opacity: placeRow.device && !placeRow.modelData.mounted ? 0.55 : 1
            ToolTip.text: placeRow.device && !placeRow.modelData.mounted
                ? qsTr("Monter %1").arg(text) : text
            selected: !!placeList.host.directory
                && placeRow.modelData.url.toString() === placeList.host.directory.folder.toString()

            function showMenu() {
                const point = mapToItem(placeList.host.contentItem, width + 4, 0)
                placeList.host.showPlaceMenu(placeRow.modelData, point.x, point.y)
            }

            onClicked: {
                if (placeRow.device && !placeRow.modelData.mounted)
                    placeList.host.mountDevice(placeRow.modelData.udi)
                else
                    placeList.host.directory?.openFolder(placeRow.modelData.url)
            }
            Keys.onMenuPressed: showMenu()

            contentItem: Item {
                NIcon {
                    anchors.centerIn: parent
                    source: "qrc:/qt/qml/NashiKit/icons/place-"
                        + placeList.host.placeGlyph(placeRow.modelData.icon) + ".svg"
                    tint: place.selected ? Theme.inkColor : Theme.accentTextColor
                    size: placeList.host.compact ? 20 : 24
                    horizontalPadding: 0
                }
            }

            // Clic droit : menu de l'emplacement (corbeille, disque…),
            // comme Nautilus et Dolphin
            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.RightButton

                onClicked: place.showMenu()
            }
        }
    }
}
