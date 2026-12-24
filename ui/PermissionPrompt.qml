import QtQuick
import QtQuick.Layouts
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell
import NashiUI
import NashiKit

// Un programme qui n'est pas Nashi demande quelque chose à Nashi Core
// (Permissions) : le bureau seul pose la question. Calque plein écran sur la
// couche « Overlay », qui garde le clavier tant que la question est posée.
// Refuser est le choix par défaut (Échap, Entrée) ; les boutons ne répondent
// qu'après un court instant, pour qu'un clic déjà en cours ne réponde pas à
// la place de l'utilisateur.
Window {
    id: prompt

    // Les boutons répondent après ce délai
    readonly property int armDelay: 600
    property bool armed: false

    function decide(decision) {
        if (armed)
            Permissions.answer(decision)
    }

    visible: Permissions.asking
    title: "Nashi Permission"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint

    LayerShell.Window.scope: "nashi-permission"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors:
        LayerShell.Window.AnchorTop
        | LayerShell.Window.AnchorBottom
        | LayerShell.Window.AnchorLeft
        | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityExclusive

    // Chaque nouvelle question réarme le délai et ramène le focus sur Refuser
    Connections {
        target: Permissions

        function onChanged() {
            if (!Permissions.asking)
                return
            prompt.armed = false
            arm.restart()
            deny.forceActiveFocus()
        }
    }

    onVisibleChanged: {
        if (visible) {
            armed = false
            arm.restart()
            deny.forceActiveFocus()
        }
    }

    Timer {
        id: arm

        interval: prompt.armDelay
        onTriggered: prompt.armed = true
    }

    // Voile : le reste de l'écran ne reçoit rien tant qu'on n'a pas répondu
    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, 0.45)

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
        }
    }

    Rectangle {
        id: card

        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 460)
        height: content.implicitHeight + 48
        radius: Theme.radiusCard
        color: Theme.basePanelColor
        border.color: Theme.borderColor

        Accessible.role: Accessible.AlertMessage
        Accessible.name: qsTr("%1 demande une permission").arg(Permissions.program)

        Keys.onEscapePressed: prompt.decide(Permissions.Deny)

        ColumnLayout {
            id: content

            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 24 }
            spacing: 12

            Text {
                Layout.fillWidth: true
                text: qsTr("« %1 » demande une permission").arg(Permissions.program)
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                color: Theme.textColor
                font.pixelSize: Theme.scaled(19)
                font.weight: Font.DemiBold
            }

            Text {
                Layout.fillWidth: true
                text: Permissions.action
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                color: Theme.textColor
                font.pixelSize: Theme.scaled(16)
            }

            Text {
                Layout.fillWidth: true
                text: qsTr("Demande : %1").arg(Permissions.detail)
                textFormat: Text.PlainText
                wrapMode: Text.WrapAnywhere
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }

            Text {
                Layout.fillWidth: true
                text: qsTr("Programme : %1").arg(Permissions.programPath)
                textFormat: Text.PlainText
                wrapMode: Text.WrapAnywhere
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }

            Text {
                Layout.fillWidth: true
                visible: Permissions.lasting
                text: qsTr("« Toujours autoriser » lui permet tout ce qui touche à : %1. Réglages › Permissions pour le retirer.")
                    .arg(Permissions.capability)
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }

            Text {
                Layout.fillWidth: true
                visible: Permissions.waiting > 0
                text: qsTr("%n autre(s) demande(s) en attente", "", Permissions.waiting)
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 8
                spacing: 8

                Item { Layout.fillWidth: true }

                NButton {
                    text: qsTr("Toujours autoriser")
                    visible: Permissions.lasting
                    enabled: prompt.armed
                    onClicked: prompt.decide(Permissions.Always)
                    Keys.onEscapePressed: prompt.decide(Permissions.Deny)
                }

                NButton {
                    text: qsTr("Autoriser une fois")
                    enabled: prompt.armed
                    onClicked: prompt.decide(Permissions.Once)
                    Keys.onEscapePressed: prompt.decide(Permissions.Deny)
                }

                NButton {
                    id: deny

                    primary: true
                    text: qsTr("Refuser")
                    onClicked: Permissions.answer(Permissions.Deny)
                    Keys.onEscapePressed: Permissions.answer(Permissions.Deny)
                }
            }
        }
    }
}
