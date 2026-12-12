pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiMonitor

NWindow {
    id: window

    required property var monitor
    required property var processes

    property string page: "performance"
    // La scène Orbite, ou la vue d'origine
    property bool classic: false
    readonly property bool visibleToUser: visibility !== Window.Minimized && visible

    function refreshAll() {
        monitor.refresh()
        if (page === "processes")
            processes.refresh()
    }

    title: qsTr("Moniteur système")
    iconSource: "qrc:/nashi/icons/org.nashi.Monitor.svg"
    glyphSource: "qrc:/qt/qml/NashiKit/icons/app-monitor.svg"
    width: 1040
    height: 700
    minimumWidth: 700
    minimumHeight: 460
    visible: true

    // Rien n'est lu pour ce qui n'est pas affiché
    Binding {
        target: window.monitor
        property: "active"
        value: window.classic && window.page === "performance" && window.visibleToUser
    }

    Binding {
        target: window.processes
        property: "active"
        value: (!window.classic || window.page === "processes") && window.visibleToUser
    }

    Binding {
        target: window.processes
        property: "interval"
        value: Math.max(1000, window.monitor.interval)
    }

    headerItems: [
        NViewButton {
            classic: window.classic
            onClicked: window.classic = !window.classic
        },
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu du Moniteur système")
            onClicked: menu.visible ? menu.close()
                : menu.popup(menuButton, width - menu.width, height + 8)
        }
    ]

    OrbitView {
        anchors.fill: parent
        visible: !window.classic
        processes: window.processes
    }

    NMenu {
        id: menu

        // Un appui sur le bouton ne ferme pas : son clic s'en charge
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        NMenuItem {
            text: qsTr("Actualiser")
            onTriggered: window.refreshAll()
        }

        Repeater {
            model: [
                { text: qsTr("Mise à jour toutes les 0,5 s"), value: 500 },
                { text: qsTr("Mise à jour toutes les secondes"), value: 1000 },
                { text: qsTr("Mise à jour toutes les 2 s"), value: 2000 },
                { text: qsTr("Mise à jour toutes les 5 s"), value: 5000 }
            ]

            NMenuItem {
                id: choice

                required property var modelData

                text: modelData.text
                checkable: true
                checked: window.monitor.interval === modelData.value
                onTriggered: {
                    window.monitor.interval = modelData.value
                    // Le clic a basculé « checked » : rétablir le lien
                    checked = Qt.binding(() => window.monitor.interval === choice.modelData.value)
                }
            }
        }
    }

    Shortcut {
        sequences: [StandardKey.Refresh]
        onActivated: window.refreshAll()
    }

    Shortcut {
        sequences: ["Ctrl+1"]
        onActivated: window.page = "performance"
    }

    Shortcut {
        sequences: ["Ctrl+2"]
        onActivated: window.page = "processes"
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: window.contentMargin
        spacing: 12
        visible: window.classic

        NSegmented {
            Layout.alignment: Qt.AlignHCenter
            implicitWidth: 300
            options: [
                { value: "performance", text: qsTr("Performances") },
                { value: "processes", text: qsTr("Processus") }
            ]
            current: window.page
            onActivated: value => window.page = value
        }

        PerformancePage {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: window.page === "performance"
            monitor: window.monitor
        }

        ProcessesPage {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: window.page === "processes"
            processes: window.processes
        }
    }
}
