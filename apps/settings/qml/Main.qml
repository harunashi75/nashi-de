pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Réglages Nashi (maquette Nashi DE 1.1 : fenêtre « Paramètres ») :
// navigation à gauche (Apparence, Réseau, Affichage, Son, À propos, et
// les pages en plus rangées avant À propos), page à droite.
NWindow {
    id: window

    title: "Réglages Nashi"
    iconSource: "qrc:/nashi/icons/org.nashi.Settings.svg"

    width: 940
    height: 680
    minimumWidth: 760
    minimumHeight: 560

    visible: true

    property string page: "appearance"

    readonly property var pages: [
        { id: "appearance", text: "Apparence" },
        { id: "network", text: "Réseau" },
        { id: "bluetooth", text: "Bluetooth" },
        { id: "display", text: "Affichage" },
        { id: "power", text: "Énergie" },
        { id: "sound", text: "Son" },
        { id: "wallpaper", text: "Fond d'écran" },
        { id: "shortcuts", text: "Raccourcis" },
        { id: "accessibility", text: "Accessibilité" },
        { id: "startup", text: "Démarrage" },
        { id: "about", text: "À propos" }
    ]

    RowLayout {
        anchors {
            fill: parent
            leftMargin: 18
            rightMargin: 8
            bottomMargin: 18
            topMargin: 0
        }

        spacing: 15

        // ========================================================
        // Navigation
        // ========================================================

        // Largeur fixe : sans fillWidth: false, la colonne hériterait
        // du fillWidth de ses entrées et mangerait toute la place.
        ColumnLayout {
            Layout.preferredWidth: 160
            Layout.maximumWidth: 160
            Layout.fillWidth: false
            Layout.fillHeight: true

            spacing: 5

            Flickable {
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: width
                contentHeight: navigation.height
                boundsBehavior: Flickable.StopAtBounds
                clip: true

                Column {
                    id: navigation
                    width: parent.width
                    spacing: 5

                    Repeater {
                        model: window.pages

                        delegate: NavItem {
                            required property var modelData

                            width: navigation.width
                            height: implicitHeight
                            text: modelData.text
                            selected: window.page === modelData.id

                            onClicked: window.page = modelData.id
                        }
                    }
                }

                ScrollBar.vertical: ScrollBar {
                    policy: ScrollBar.AsNeeded
                }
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
                    case "power": return powerPage
                    case "startup": return startupPage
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
        AppearancePage {
            onPageRequested: (id) => window.page = id
        }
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
        id: powerPage
        PowerPage {}
    }

    Component {
        id: startupPage
        StartupPage {}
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
