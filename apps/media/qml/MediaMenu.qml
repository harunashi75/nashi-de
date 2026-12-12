pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

// Menu de l'app : ouvrir et accès aux réglages du lecteur
Popup {
    id: menu

    // La fenêtre (Main.qml) : l'état et les actions du lecteur
    required property var host

    width: 270
    margins: 8
    padding: 10
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

    background: Rectangle {
        radius: Theme.radiusMenu
        color: Theme.panelColor
        border.color: Theme.withAlpha(Theme.textColor, 0.12)
    }

    component Entry: NMenuItem {
        Layout.fillWidth: true
    }

    contentItem: ColumnLayout {
        spacing: 2

        NButton {
            Layout.fillWidth: true
            Layout.bottomMargin: 4
            primary: true
            text: qsTr("+ Ouvrir un média")
            onClicked: {
                menu.close()
                menu.host.openDialog()
            }
        }
        Entry {
            text: qsTr("Ouvrir une adresse réseau…")
            onClicked: {
                menu.close()
                menu.host.openAddressDialog()
            }
        }
        Entry {
            text: qsTr("Ajouter des sous-titres…")
            onClicked: {
                menu.close()
                menu.host.openSubtitleDialog()
            }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: 4
            Layout.bottomMargin: 4
            implicitHeight: 1
            color: Theme.borderColor
        }
        Entry {
            text: qsTr("Playlist (%1)").arg(menu.host.playlist.length)
            onClicked: {
                menu.close()
                menu.host.showPanel("playlist")
            }
        }
        Entry {
            text: qsTr("Piste audio")
            onClicked: {
                menu.close()
                menu.host.showPanel("audio")
            }
        }
        Entry {
            text: qsTr("Sous-titres")
            onClicked: {
                menu.close()
                menu.host.showPanel("subtitles")
            }
        }
        Entry {
            text: qsTr("Vitesse, image et informations")
            onClicked: {
                menu.close()
                menu.host.showPanel("video")
            }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: 4
            Layout.bottomMargin: 4
            implicitHeight: 1
            color: Theme.borderColor
        }
        Entry {
            text: qsTr("Lecture aléatoire")
            checkable: true
            checked: menu.host.shuffle
            onClicked: menu.host.toggleShuffle()
        }
        Entry {
            text: menu.host.repeatMode === "off" ? qsTr("Répéter : non")
                : menu.host.repeatMode === "all" ? qsTr("Répéter : la playlist") : qsTr("Répéter : le média")
            onClicked: menu.host.cycleRepeat()
        }
        Entry {
            text: menu.host.fullScreen ? qsTr("Quitter le plein écran") : qsTr("Plein écran")
            onClicked: {
                menu.close()
                menu.host.toggleFullScreen()
            }
        }
    }
}
