pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiFiles

// Paramètres d’affichage de la vue active (sous-menu du menu de l'app)
NMenu {
    id: viewMenu

    // La fenêtre (Main.qml) : l'état et les actions de Nashi Files
    required property var host

    title: qsTr("Paramètres d’affichage")
    popupType: Popup.Window
    enabled: !!viewMenu.host.current

    readonly property var sortModes: [
        { label: qsTr("Nom"), column: DirectoryModel.Name },
        { label: qsTr("Taille"), column: DirectoryModel.Size },
        { label: qsTr("Date"), column: DirectoryModel.Modified },
        { label: qsTr("Type"), column: DirectoryModel.Type }
    ]

    Item {
        implicitWidth: parent ? parent.width : 200
        implicitHeight: 40

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 6
            spacing: 4

            Text {
                Layout.fillWidth: true
                text: qsTr("Zoom")
                color: Theme.textColor
                font.pixelSize: WindowMetrics.MenuFontSize
            }
            FilesButton {
                quiet: true
                text: "−"
                fontSize: 18
                implicitWidth: 30
                implicitHeight: 30
                radius: Theme.radiusMenuItem
                enabled: !!viewMenu.host.current && viewMenu.host.current.zoom > 0.75
                Accessible.name: qsTr("Zoom arrière")
                onClicked: viewMenu.host.zoomBy(-0.25)
            }
            Text {
                Layout.preferredWidth: 42
                horizontalAlignment: Text.AlignHCenter
                text: Math.round((viewMenu.host.current?.zoom ?? 1) * 100) + " %"
                color: Theme.textColor
                font.pixelSize: WindowMetrics.MenuFontSize
                TapHandler { onTapped: viewMenu.host.zoomBy(0) }
            }
            FilesButton {
                quiet: true
                text: "+"
                fontSize: 18
                implicitWidth: 30
                implicitHeight: 30
                radius: Theme.radiusMenuItem
                enabled: !!viewMenu.host.current && viewMenu.host.current.zoom < 2
                Accessible.name: qsTr("Zoom avant")
                onClicked: viewMenu.host.zoomBy(0.25)
            }
        }
    }
    FileMenuSeparator {}
    NMenuItem {
        text: qsTr("Icônes")
        checkable: true
        checked: viewMenu.host.current?.viewMode === "icons"
        onTriggered: viewMenu.host.setViewMode("icons")
    }
    NMenuItem {
        text: qsTr("Compacte")
        checkable: true
        checked: viewMenu.host.current?.viewMode === "compact"
        onTriggered: viewMenu.host.setViewMode("compact")
    }
    NMenuItem {
        text: qsTr("Détails")
        checkable: true
        checked: viewMenu.host.current?.viewMode === "details"
        onTriggered: viewMenu.host.setViewMode("details")
    }
    FileMenuSeparator {}
    Repeater {
        model: viewMenu.sortModes

        delegate: NMenuItem {
            required property var modelData

            text: qsTr("Trier par %1").arg(modelData.label.toLowerCase())
            checkable: true
            checked: !!viewMenu.host.directory && viewMenu.host.directory.sortColumn === modelData.column
            onTriggered: viewMenu.host.chooseSort(modelData.column, viewMenu.host.directory.sortDescending)
        }
    }
    FileMenuSeparator {}
    NMenuItem {
        text: qsTr("Ordre croissant")
        checkable: true
        checked: !!viewMenu.host.directory && !viewMenu.host.directory.sortDescending
        onTriggered: viewMenu.host.chooseSort(viewMenu.host.directory.sortColumn, false)
    }
    NMenuItem {
        text: qsTr("Ordre décroissant")
        checkable: true
        checked: !!viewMenu.host.directory && viewMenu.host.directory.sortDescending
        onTriggered: viewMenu.host.chooseSort(viewMenu.host.directory.sortColumn, true)
    }
}
