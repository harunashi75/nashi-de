import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiKit
import NashiUI

Window {
    id: popup

    required property real topOffset
    required property var overflowItems
    signal opened()

    // Pulse ouvert : il montre lui-même les menus
    property bool suppressed: false

    property string page: ""

    function toggleItems() {
        if (page === "items") {
            closeTray()
        } else {
            TrayService.closeMenu()
            page = "items"
            opened()
            focusArea.forceActiveFocus()
        }
    }

    function closeTray() {
        page = ""
        TrayService.closeMenu()
    }

    visible: page !== ""
    title: "Nashi Tray"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    transientParent: null

    LayerShell.Window.scope: "nashi-tray"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors:
        LayerShell.Window.AnchorTop | LayerShell.Window.AnchorBottom
        | LayerShell.Window.AnchorLeft | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityExclusive

    Connections {
        target: TrayService

        function onMenuOpened() {
            if (popup.page === "menu" || popup.suppressed)
                return
            popup.page = "menu"
            popup.opened()
            focusArea.forceActiveFocus()
        }

        function onMenuClosed() {
            if (popup.page === "menu")
                popup.page = ""
        }
    }

    Item {
        id: focusArea
        anchors.fill: parent

        Keys.onEscapePressed: popup.closeTray()

        MouseArea {
            anchors.fill: parent
            onClicked: popup.closeTray()
        }

        Rectangle {
            width: Math.min(320, parent.width - 2 * Theme.desktopSideInset)
            height: Math.min(column.implicitHeight + 20, parent.height - y - 16)
            anchors.right: parent.right
            anchors.rightMargin: Theme.desktopSideInset
            y: popup.topOffset
            radius: Theme.radiusMedium
            color: Theme.panelColor
            border.color: Theme.borderColor

            MouseArea {
                anchors.fill: parent
                onClicked: (mouse) => mouse.accepted = true
            }

            ScrollView {
                anchors.fill: parent
                anchors.margins: 10
                contentWidth: availableWidth
                ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                clip: true

                ColumnLayout {
                    id: column
                    width: parent.width
                    spacing: 3

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6

                        NButton {
                            visible: popup.page === "menu" && TrayService.menuHasParent
                            text: "‹"
                            Accessible.name: qsTr("Retour")
                            onClicked: TrayService.menuBack()
                        }

                        Text {
                            Layout.fillWidth: true
                            Layout.margins: 5
                            text: popup.page === "menu" ? TrayService.menuTitle : qsTr("Icônes d’applications")
                            textFormat: Text.PlainText
                            color: Theme.textColor
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                        }
                    }

                    Repeater {
                        model: popup.page === "items" ? popup.overflowItems : []

                        TrayButton {
                            required property var modelData
                            Layout.fillWidth: true
                            trayItem: modelData
                            showLabel: true
                            onSelected: popup.page = ""
                        }
                    }

                    Repeater {
                        model: popup.page === "menu" ? TrayService.menu : []

                        Loader {
                            required property var modelData
                            Layout.fillWidth: true
                            sourceComponent: modelData.separator ? separator : action

                            Component {
                                id: separator
                                Rectangle {
                                    implicitHeight: 1
                                    color: Theme.hairlineColor
                                }
                            }

                            Component {
                                id: action
                                Button {
                                    id: actionButton
                                    text: modelData.label
                                    flat: true
                                    enabled: modelData.enabled
                                    onClicked: TrayService.selectMenuEntry(modelData.id, modelData.submenu, Date.now() >>> 0)

                                    contentItem: RowLayout {
                                        spacing: 6

                                        Text {
                                            Layout.preferredWidth: 14
                                            text: modelData.checked ? (modelData.toggle === "radio" ? "●" : "✓") : ""
                                            color: Theme.accentTextColor
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            text: actionButton.text
                                            textFormat: Text.PlainText
                                            elide: Text.ElideRight
                                            color: actionButton.enabled ? Theme.textColor : Theme.subtleTextColor
                                            font.pixelSize: 13
                                        }

                                        Text {
                                            text: modelData.submenu ? "›" : ""
                                            color: Theme.mutedTextColor
                                        }
                                    }

                                    background: Rectangle {
                                        implicitHeight: 34
                                        radius: 8
                                        color: actionButton.hovered || actionButton.activeFocus
                                            ? Theme.surfaceHoverColor : "transparent"
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
