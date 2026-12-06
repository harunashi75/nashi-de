pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiUI

Rectangle {
    id: panel

    signal closeRequested()
    property string pendingAction: ""

    implicitWidth: 260
    implicitHeight: contents.implicitHeight + 40
    radius: 28
    color: Theme.panelColor
    border.color: Theme.borderColor
    border.width: 1

    MouseArea { anchors.fill: parent }

    ColumnLayout {
        id: contents

        anchors.fill: parent
        anchors.margins: 20
        spacing: 8

        Text {
            text: qsTr("Session")
            color: Theme.textColor
            font.pixelSize: 20
            font.bold: true
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.bottomMargin: 6
            spacing: 10

            NIcon {
                source: "qrc:/qt/qml/NashiKit/icons/settings-account.svg"
                tint: Theme.accentTextColor
                size: 23
            }

            Text {
                Layout.fillWidth: true
                text: PowerControl.sessionEnding ? qsTr("Fermeture des applications…") : qsTr("Session locale")
                color: Theme.mutedTextColor
                font.pixelSize: 13
            }
        }

        Repeater {
            model: [
                { id: "lock", label: qsTr("Verrouiller"), icon: "system-lock-screen-symbolic", enabled: PowerControl.canLock },
                { id: "sleep", label: qsTr("Mettre en veille"), icon: "system-suspend-symbolic", enabled: PowerControl.canSuspend },
                ...(PowerControl.canHibernate ? [
                    { id: "hibernate", label: qsTr("Hiberner"), icon: "system-suspend-hibernate-symbolic", enabled: true }
                ] : []),
                { id: "logout", label: qsTr("Fermer la session"), icon: "system-log-out-symbolic", enabled: true },
                { id: "reboot", label: qsTr("Redémarrer"), icon: "system-reboot-symbolic", enabled: PowerControl.canReboot },
                { id: "off", label: qsTr("Éteindre"), icon: "system-shutdown-symbolic", enabled: PowerControl.canPowerOff }
            ]

            delegate: ShellButton {
                id: action

                required property var modelData
                Layout.fillWidth: true
                enabled: modelData.enabled && !PowerControl.sessionEnding
                text: panel.pendingAction === modelData.id ? qsTr("Confirmer · %1").arg(modelData.label) : modelData.label
                selected: panel.pendingAction === modelData.id

                contentItem: RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 10

                    NIcon {
                        name: action.modelData.icon
                        tint: action.selected ? Theme.inkColor : Theme.textColor
                        size: 20
                    }

                    Text {
                        Layout.fillWidth: true
                        text: action.text
                        color: action.selected ? Theme.inkColor : Theme.textColor
                        font.pixelSize: 13
                        opacity: action.enabled ? 1 : 0.55
                    }
                }

                onClicked: {
                    const id = modelData.id
                    if (id === "lock") {
                        panel.closeRequested()
                        PowerControl.lock()
                    } else if (id === "sleep") {
                        panel.closeRequested()
                        PowerControl.suspend()
                    } else if (panel.pendingAction !== id) {
                        panel.pendingAction = id
                    } else {
                        panel.closeRequested()
                        if (id === "logout")
                            PowerControl.logout()
                        else if (id === "hibernate")
                            PowerControl.hibernate()
                        else if (id === "reboot")
                            PowerControl.reboot()
                        else
                            PowerControl.powerOff()
                    }
                }
            }
        }
    }
}
