import QtQuick
import QtQuick.Controls
import NashiUI
import NashiKit

// Sélecteur de fenêtres d'une application (plusieurs fenêtres ouvertes,
// clic sur son icône du dock) : une carte par fenêtre (WindowCard).
Item {
    id: root

    anchors.fill: parent
    visible: false
    z: 1000

    property var windowModel: []
    property string appName: ""
    property string appIcon: ""
    property string desktopId: ""

    // ============================================================
    // Ouverture, fermeture, suivi des fenêtres
    // ============================================================

    function open(windows, name, icon, appDesktopId) {
        root.windowModel = windows
        root.appName = name
        root.appIcon = icon
        root.desktopId = appDesktopId
        root.visible = true

        openAnimation.restart()
    }

    function close() {
        root.visible = false
        root.windowModel = []
        root.appName = ""
        root.appIcon = ""
        root.desktopId = ""
    }

    function selectWindow(internalId) {
        root.close()

        TaskManager.toggleWindow(
            internalId
        )
    }

    Connections {
        target: TaskManager

        function onWindowsChanged() {
            if (
                !root.visible
                || root.desktopId === ""
            ) {
                return
            }

            const windows =
                TaskManager.windowsForApp(
                    root.desktopId
                )

            if (windows.length === 0) {
                root.close()
                return
            }

            if (windows.length === 1) {
                const internalId =
                    windows[0].internalId

                root.close()

                TaskManager.toggleWindow(
                    internalId
                )

                return
            }

            root.windowModel = windows
        }
    }

    // ============================================================
    // Fond
    // ============================================================

    Rectangle {
        id: backdrop

        anchors.fill: parent

        color:
            Theme.darkMode
                ? Qt.rgba(0, 0, 0, 0.48)
                : Qt.rgba(0.08, 0.10, 0.14, 0.25)

        Behavior on color {
            ColorAnimation {
                duration: 180 * Theme.motionScale
            }
        }

        MouseArea {
            anchors.fill: parent

            onClicked: {
                root.close()
            }
        }
    }

    // ============================================================
    // Panneau principal
    // ============================================================

    Rectangle {
        id: pickerPanel

        anchors.centerIn: parent

        width:
            Math.min(
                parent.width - 80,
                1000
            )

        height:
            Math.min(
                parent.height - 120,
                pickerContent.implicitHeight + 36
            )

        radius: 20

        color: Theme.strongGlassColor

        border.color: Theme.borderColor
        border.width: 1

        opacity: 1

        transform: [
            Translate {
                id: pickerTranslate
                y: 0
            },

            Scale {
                id: pickerScale

                origin.x:
                    pickerPanel.width / 2

                origin.y:
                    pickerPanel.height / 2

                xScale: 1
                yScale: 1
            }
        ]

        // Empêche un clic dans le panneau
        // de fermer le picker via le backdrop.
        MouseArea {
            anchors.fill: parent

            acceptedButtons:
                Qt.NoButton
        }

        Column {
            id: pickerContent

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top

            anchors.margins: 18

            spacing: 18

            // ====================================================
            // Header
            // ====================================================

            Row {
                width: parent.width
                height: 42

                spacing: 11

                Button {
                    width: 38
                    height: 38

                    anchors.verticalCenter:
                        parent.verticalCenter

                    icon.name:
                        root.appIcon

                    icon.width: 30
                    icon.height: 30

                    icon.color:
                        "transparent"

                    background: Rectangle {
                        radius: 11

                        color:
                            Qt.rgba(
                                0.5,
                                0.5,
                                0.5,
                                0.08
                            )

                        border.color:
                            Theme.hairlineColor

                        border.width: 1
                    }

                    enabled: false

                    visible:
                        root.appIcon !== ""
                }

                Column {
                    anchors.verticalCenter:
                        parent.verticalCenter

                    spacing: 2

                    Text {
                        text:
                            root.appName !== ""
                                ? root.appName
                                : "Application"

                        color:
                            Theme.textColor

                        font.pixelSize: 17
                        font.bold: true
                    }

                    Text {
                        text:
                            root.windowModel.length
                            + (
                                root.windowModel.length === 1
                                    ? " window"
                                    : " windows"
                            )

                        color:
                            Theme.mutedTextColor

                        font.pixelSize: 10
                    }
                }
            }

            Rectangle {
                width: parent.width
                height: 1

                color:
                    Theme.hairlineColor
            }

            // ====================================================
            // Fenêtres
            // ====================================================

            Flow {
                id: windowFlow

                width: parent.width

                spacing: 12

                Repeater {
                    model:
                        root.windowModel

                    delegate: WindowCard {
                        required property var modelData

                        window: modelData

                        width: Math.min(292, (windowFlow.width - 24) / 3)

                        onSelected: function(internalId) {
                            root.selectWindow(internalId)
                        }
                    }
                }
            }

            // ====================================================
            // Footer
            // ====================================================

            Rectangle {
                width: parent.width
                height: 1

                color:
                    Theme.hairlineColor
            }

            Row {
                width: parent.width
                height: 20

                Text {
                    width:
                        parent.width / 2

                    text:
                        "✨ Nashi Window Picker"

                    color:
                        Theme.subtleTextColor

                    font.pixelSize: 9
                }

                Text {
                    width:
                        parent.width / 2

                    horizontalAlignment:
                        Text.AlignRight

                    text:
                        "Esc  Close"

                    color:
                        Theme.subtleTextColor

                    font.pixelSize: 9
                }
            }
        }
    }

    // ============================================================
    // Animation d'ouverture
    // ============================================================

    ParallelAnimation {
        id: openAnimation

        NumberAnimation {
            target: pickerPanel
            property: "opacity"

            from: 0
            to: 1

            duration: 170 * Theme.motionScale
            easing.type:
                Easing.OutCubic
        }

        NumberAnimation {
            target: pickerTranslate
            property: "y"

            from: 10
            to: 0

            duration: 170 * Theme.motionScale
            easing.type:
                Easing.OutCubic
        }

        NumberAnimation {
            target: pickerScale
            property: "xScale"

            from: 0.97
            to: 1

            duration: 170 * Theme.motionScale
            easing.type:
                Easing.OutCubic
        }

        NumberAnimation {
            target: pickerScale
            property: "yScale"

            from: 0.97
            to: 1

            duration: 170 * Theme.motionScale
            easing.type:
                Easing.OutCubic
        }
    }

    Keys.onEscapePressed: {
        root.close()
    }

    onVisibleChanged: {
        if (visible) {
            forceActiveFocus()
        }
    }
}