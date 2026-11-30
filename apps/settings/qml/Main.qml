pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Réglages Nashi (maquette : #settings) : navigation à gauche, page à
// droite.
NWindow {
    id: window

    title: "Réglages Nashi"
    iconName: "preferences-system-symbolic"

    width: 940
    height: 680
    minimumWidth: 760
    minimumHeight: 560

    visible: true

    property string page: "appearance"

    readonly property var pages: [
        { id: "appearance", text: "Apparence", icon: "preferences-desktop-theme-symbolic" },
        { id: "wallpaper", text: "Fond d'écran", icon: "preferences-desktop-wallpaper" },
        { id: "network", text: "Réseau", icon: "network-wireless-symbolic" },
        { id: "bluetooth", text: "Bluetooth", icon: "preferences-system-bluetooth-symbolic" },
        { id: "sound", text: "Son", icon: "audio-volume-high-symbolic" },
        { id: "display", text: "Écran", icon: "video-display-symbolic" },
        { id: "shortcuts", text: "Raccourcis", icon: "preferences-desktop-keyboard-shortcut-symbolic" },
        { id: "accessibility", text: "Accessibilité", icon: "preferences-desktop-accessibility-symbolic" },
        { id: "about", text: "À propos", icon: "help-about-symbolic" }
    ]

    RowLayout {
        anchors {
            fill: parent
            leftMargin: 18
            rightMargin: 8
            bottomMargin: 18
            topMargin: 4
        }

        spacing: 20

        // ========================================================
        // Navigation
        // ========================================================

        // Largeur fixe : sans fillWidth: false, la colonne hériterait
        // du fillWidth de ses entrées et mangerait toute la place.
        ColumnLayout {
            Layout.preferredWidth: 210
            Layout.maximumWidth: 210
            Layout.fillWidth: false
            Layout.fillHeight: true

            spacing: 6

            Repeater {
                model: window.pages

                delegate: NavItem {
                    required property var modelData

                    Layout.fillWidth: true

                    text: modelData.text
                    iconName: modelData.icon
                    selected: window.page === modelData.id

                    onClicked: window.page = modelData.id
                }
            }

            Item {
                Layout.fillHeight: true
            }

            Text {
                Layout.leftMargin: 14

                text: "Nashi DE " + SystemInfo.nashiVersion
                color: Theme.subtleTextColor
                font.pixelSize: 11
            }
        }

        // ========================================================
        // Page
        // ========================================================

        Flickable {
            id: flick

            Layout.fillWidth: true
            Layout.fillHeight: true

            contentWidth: width
            contentHeight: pageLoader.height + 24

            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AsNeeded
            }

            Loader {
                id: pageLoader

                width: flick.width - 14

                sourceComponent: {
                    switch (window.page) {
                    case "wallpaper": return wallpaperPage
                    case "network": return networkPage
                    case "bluetooth": return bluetoothPage
                    case "shortcuts": return shortcutsPage
                    case "accessibility": return accessibilityPage
                    case "sound": return soundPage
                    case "display": return displayPage
                    case "about": return aboutPage
                    default: return appearancePage
                    }
                }

                // Petit fondu à chaque changement de page
                onLoaded: {
                    flick.contentY = 0
                    fadeIn.restart()
                }

                NumberAnimation {
                    id: fadeIn

                    target: pageLoader
                    property: "opacity"
                    from: 0
                    to: 1
                    duration: Theme.motionNormal
                    easing.type: Easing.OutCubic
                }
            }
        }
    }

    Component {
        id: appearancePage
        AppearancePage {}
    }

    Component {
        id: soundPage
        SoundPage {}
    }

    Component {
        id: displayPage
        DisplayPage {}
    }

    Component {
        id: aboutPage
        AboutPage {}
    }

    Component {
        id: wallpaperPage
        WallpaperPage {}
    }

    Component {
        id: networkPage
        NetworkPage {}
    }

    Component {
        id: bluetoothPage
        BluetoothPage {}
    }

    Component {
        id: shortcutsPage
        ShortcutsPage {}
    }

    Component {
        id: accessibilityPage
        AccessibilityPage {}
    }
}
