pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiUI

Rectangle {
    id: overview

    signal closeRequested()

    readonly property var windows: TaskManager.windows
    readonly property var desktopIds: WorkspaceControl.desktopIds

    function windowsOn(desktop) {
        return windows.filter(window => !window.desktops.length || window.desktops.includes(desktop))
    }

    function workspaceText(window) {
        if (window.desktops.length === 0)
            return desktopIds.length > 1 ? qsTr("Tous les espaces") : WorkspaceControl.names[0] ?? qsTr("Espace 1")

        return window.desktops.map(desktop => desktopIds.indexOf(desktop) + 1)
            .filter(position => position > 0)
            .map(position => WorkspaceControl.names[position - 1] ?? qsTr("Espace %1").arg(position)).join(", ")
    }

    radius: 28
    color: Theme.panelColor
    border.color: Theme.borderColor
    border.width: 1

    MouseArea { anchors.fill: parent }

    ScrollView {
        anchors.fill: parent
        anchors.margins: overview.width < 650 ? 12 : 25
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            width: parent.width
            spacing: 14

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Espaces de travail")
                    color: Theme.textColor
                    font.pixelSize: overview.width < 650 ? 22 : 28
                    font.bold: true
                }

                ShellButton {
                    text: "+"
                    // KWin s'arrête à 20 bureaux ; sans lui, la liste est vide
                    enabled: overview.desktopIds.length > 0 && overview.desktopIds.length < 20
                    Accessible.name: qsTr("Ajouter un espace de travail")
                    onClicked: WorkspaceControl.add()
                }

                ShellButton {
                    text: qsTr("Fermer")
                    onClicked: overview.closeRequested()
                }
            }

            // Tuiles ajoutées l'une après l'autre ; leur taille ne dépend pas
            // de leur nombre
            Flow {
                id: spaces

                // Cinq tuiles remplissent la largeur : quatre rangées pour les
                // 20 bureaux. Deux seulement sur un panneau étroit.
                readonly property int columns: overview.width < 650 ? 2 : 5
                readonly property real tileWidth:
                    Math.max(0, Math.floor((width - (columns - 1) * spacing) / columns))

                Layout.fillWidth: true
                spacing: 12

                Repeater {
                    model: overview.desktopIds

                    delegate: Button {
                        id: space

                        required property string modelData
                        required property int index
                        readonly property bool current: index === WorkspaceControl.currentIndex
                        readonly property var windows: overview.windowsOn(modelData)

                        width: spaces.tileWidth
                        height: 170
                        padding: 12
                        property bool editing: false
                        text: WorkspaceControl.names[index] ?? qsTr("Espace %1").arg(index + 1)
                        Accessible.checkable: true
                        Accessible.checked: current

                        background: Rectangle {
                            radius: 24
                            color: space.hovered ? Theme.surfaceHoverColor : Theme.surfaceColor
                            border.width: space.current || space.visualFocus ? 2 : 0
                            border.color: Theme.accentColor
                        }

                        contentItem: ColumnLayout {
                            spacing: 6

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                radius: 16
                                gradient: Gradient {
                                    orientation: Gradient.Horizontal
                                    GradientStop { position: 0; color: "#34476d" }
                                    GradientStop { position: 1; color: "#806b9b" }
                                }

                                Repeater {
                                    model: space.windows.slice(0, 5)

                                    delegate: Rectangle {
                                        required property int index
                                        required property var modelData
                                        x: parent.width * (0.08 + index * 0.09)
                                        y: parent.height * (0.12 + index * 0.06)
                                        width: parent.width * 0.52
                                        height: parent.height * 0.62
                                        radius: 5
                                        color: modelData.active ? Theme.accentColor : "#ccf3f0ff"
                                        opacity: modelData.minimized ? 0.42 : 0.90
                                    }
                                }
                            }

                            Text {
                                visible: !space.editing
                                Layout.fillWidth: true
                                text: space.text
                                elide: Text.ElideRight
                                color: Theme.textColor
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                            }

                            // Renommer : Entrée valide, Échap annule
                            TextInput {
                                id: nameInput

                                visible: space.editing
                                Layout.fillWidth: true
                                maximumLength: 24
                                selectByMouse: true
                                color: Theme.textColor
                                selectionColor: Theme.accentColor
                                selectedTextColor: Theme.inkColor
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                                Accessible.name: qsTr("Nom de l’espace")

                                function commit() {
                                    if (!space.editing)
                                        return
                                    space.editing = false
                                    WorkspaceControl.rename(space.index, text)
                                }

                                onAccepted: commit()
                                Keys.onEscapePressed: event => {
                                    space.editing = false
                                    event.accepted = true
                                }
                                onActiveFocusChanged: if (!activeFocus) commit()
                            }

                            Text {
                                text: qsTr("%n fenêtre(s)", "", space.windows.length)
                                color: Theme.mutedTextColor
                                font.pixelSize: 12
                            }
                        }

                        // Le dernier espace ne peut pas être retiré ; ses
                        // fenêtres passent sur un voisin (KWin s'en charge)
                        ShellButton {
                            z: 1
                            anchors.top: parent.top
                            anchors.right: parent.right
                            anchors.rightMargin: overview.desktopIds.length > 1 ? 52 : 18
                            anchors.topMargin: 18
                            implicitWidth: 28
                            implicitHeight: 28
                            text: "✎"
                            Accessible.name: qsTr("Renommer %1").arg(space.text)
                            onClicked: {
                                nameInput.text = space.text
                                space.editing = true
                                nameInput.forceActiveFocus()
                                nameInput.selectAll()
                            }
                        }

                        ShellButton {
                            z: 1
                            anchors.top: parent.top
                            anchors.right: parent.right
                            anchors.margins: 18
                            implicitWidth: 28
                            implicitHeight: 28
                            visible: overview.desktopIds.length > 1
                            text: qsTr("×")
                            Accessible.name: qsTr("Retirer %1").arg(space.text)
                            onClicked: WorkspaceControl.remove(space.index)
                        }

                        onClicked: {
                            WorkspaceControl.activate(index)
                            overview.closeRequested()
                        }
                    }
                }
            }

            Text {
                visible: overview.windows.length === 0
                text: qsTr("Aucune fenêtre ouverte")
                color: Theme.mutedTextColor
                font.pixelSize: 14
            }

            GridLayout {
                id: tasks

                Layout.fillWidth: true
                columns: Math.max(1, Math.floor((width + 12) / 242))
                uniformCellWidths: true
                columnSpacing: 12
                rowSpacing: 12

                Repeater {
                    model: overview.windows

                    delegate: Rectangle {
                        id: task

                        required property var modelData
                        readonly property var app: AppListModel.appByDesktopId(modelData.desktopFileName)
                        readonly property string label: modelData.title || app.name || modelData.resourceClass

                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        Layout.preferredWidth: 230
                        implicitHeight: 68
                        radius: 22
                        color: Theme.surfaceColor

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 9
                            spacing: 4

                            Button {
                                id: activate

                                Layout.fillWidth: true
                                Layout.minimumWidth: 0
                                Layout.fillHeight: true
                                padding: 5
                                text: task.label

                                background: Rectangle {
                                    radius: 14
                                    color: activate.hovered ? Theme.surfaceHoverColor : "transparent"
                                    border.width: activate.visualFocus ? 2 : 0
                                    border.color: Theme.accentColor
                                }

                                contentItem: RowLayout {
                                    spacing: 8

                                    NIcon {
                                        source: "qrc:/qt/qml/NashiKit/icons/shell-overview.svg"
                                        tint: Theme.accentTextColor
                                        size: 22
                                    }

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 3

                                        Text {
                                            Layout.fillWidth: true
                                            text: task.label
                                            color: Theme.textColor
                                            font.pixelSize: 13
                                            elide: Text.ElideRight
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            text: [overview.workspaceText(task.modelData),
                                                   task.modelData.spatial === "dormant" ? qsTr("Dormant")
                                                       : task.modelData.minimized ? qsTr("Réduite")
                                                       : task.modelData.spatial === "focus" ? qsTr("Focus") : ""].filter(Boolean).join(" · ")
                                            color: Theme.mutedTextColor
                                            font.pixelSize: 11
                                            elide: Text.ElideRight
                                        }
                                    }
                                }

                                onClicked: {
                                    const windowId = task.modelData.internalId
                                    overview.closeRequested()
                                    TaskManager.restoreWindow(windowId)
                                }
                            }

                            ShellButton {
                                implicitWidth: 32
                                text: qsTr("×")
                                Accessible.name: qsTr("Fermer %1").arg(task.label)
                                onClicked: TaskManager.closeWindow(task.modelData.internalId)
                            }
                        }
                    }
                }
            }
        }
    }
}
