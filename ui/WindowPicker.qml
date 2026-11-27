import QtQuick
import QtQuick.Controls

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
    // Palette Nashi
    // ============================================================

    readonly property var nashiRoot:
        Window.window

    readonly property color nashiText:
        nashiRoot && nashiRoot.textColor !== undefined
            ? nashiRoot.textColor
            : "#f5f7fa"

    readonly property color nashiMuted:
        nashiRoot && nashiRoot.mutedTextColor !== undefined
            ? nashiRoot.mutedTextColor
            : "#aab2bf"

    readonly property color nashiSubtle:
        nashiRoot && nashiRoot.subtleTextColor !== undefined
            ? nashiRoot.subtleTextColor
            : "#858e9c"

    readonly property color nashiGlass:
        nashiRoot && nashiRoot.strongGlassColor !== undefined
            ? nashiRoot.strongGlassColor
            : Qt.rgba(0.12, 0.13, 0.15, 0.90)

    readonly property color nashiCard:
        nashiRoot && nashiRoot.cardColor !== undefined
            ? nashiRoot.cardColor
            : Qt.rgba(1, 1, 1, 0.055)

    readonly property color nashiBorder:
        nashiRoot && nashiRoot.borderColor !== undefined
            ? nashiRoot.borderColor
            : Qt.rgba(1, 1, 1, 0.12)

    readonly property color nashiHairline:
        nashiRoot && nashiRoot.hairlineColor !== undefined
            ? nashiRoot.hairlineColor
            : Qt.rgba(1, 1, 1, 0.08)

    readonly property color nashiAccent:
        nashiRoot && nashiRoot.accentColor !== undefined
            ? nashiRoot.accentColor
            : "#007aff"

    // ============================================================
    // Logique existante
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
            nashiRoot && nashiRoot.darkMode
                ? Qt.rgba(0, 0, 0, 0.48)
                : Qt.rgba(0.08, 0.10, 0.14, 0.25)

        Behavior on color {
            ColorAnimation {
                duration: 180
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

        color: root.nashiGlass

        border.color: root.nashiBorder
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
                            root.nashiHairline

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
                            root.nashiText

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
                            root.nashiMuted

                        font.pixelSize: 10
                    }
                }
            }

            Rectangle {
                width: parent.width
                height: 1

                color:
                    root.nashiHairline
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

                    delegate: Rectangle {
                        id: windowCard

                        required property var modelData

                        width:
                            Math.min(
                                292,
                                (windowFlow.width - 24) / 3
                            )

                        height: 202

                        radius: 15

                        color:
                            cardMouse.containsMouse
                                ? Qt.rgba(
                                    root.nashiAccent.r,
                                    root.nashiAccent.g,
                                    root.nashiAccent.b,
                                    0.12
                                )
                                : root.nashiCard

                        border.width:
                            modelData.active
                                ? 2
                                : 1

                        border.color:
                            modelData.active
                                ? root.nashiAccent
                                : root.nashiHairline

                        scale:
                            cardMouse.containsMouse
                                ? 1.025
                                : 1.0

                        Behavior on color {
                            ColorAnimation {
                                duration: 130
                            }
                        }

                        Behavior on scale {
                            NumberAnimation {
                                duration: 140

                                easing.type:
                                    Easing.OutCubic
                            }
                        }

                        Column {
                            anchors.fill: parent
                            anchors.margins: 11

                            spacing: 8

                            // ====================================
                            // Aperçu symbolique
                            // ====================================

                            Rectangle {
                                width: parent.width
                                height: 96

                                radius: 11

                                color:
                                    Qt.rgba(
                                        0.5,
                                        0.5,
                                        0.5,
                                        0.07
                                    )

                                border.color:
                                    root.nashiHairline

                                border.width: 1

                                Text {
                                    anchors.centerIn:
                                        parent

                                    text:
                                        modelData.minimized
                                            ? "➖"
                                            : "🪟"

                                    font.pixelSize: 31
                                }

                                Rectangle {
                                    visible:
                                        modelData.active

                                    anchors.top:
                                        parent.top

                                    anchors.right:
                                        parent.right

                                    anchors.margins: 8

                                    width: 8
                                    height: 8

                                    radius: 4

                                    color:
                                        root.nashiAccent
                                }

                                MouseArea {
                                    id: previewMouse

                                    anchors.fill: parent

                                    hoverEnabled: true

                                    cursorShape:
                                        Qt.PointingHandCursor

                                    onClicked: {
                                        root.selectWindow(
                                            modelData.internalId
                                        )
                                    }
                                }
                            }

                            // ====================================
                            // Nom
                            // ====================================

                            Text {
                                width: parent.width

                                text:
                                    modelData.title !== ""
                                        ? modelData.title
                                        : "Window"

                                color:
                                    root.nashiText

                                font.pixelSize: 12

                                font.bold:
                                    modelData.active

                                elide:
                                    Text.ElideRight

                                maximumLineCount: 1
                            }

                            // ====================================
                            // État + contrôles
                            // ====================================

                            Row {
                                width: parent.width
                                height: 30

                                spacing: 6

                                Row {
                                    width:
                                        parent.width
                                        - controlsRow.width
                                        - 6

                                    anchors.verticalCenter:
                                        parent.verticalCenter

                                    spacing: 5

                                    Text {
                                        visible:
                                            modelData.active

                                        text: "●"

                                        color:
                                            root.nashiAccent

                                        font.pixelSize: 8

                                        anchors.verticalCenter:
                                            parent.verticalCenter
                                    }

                                    Text {
                                        text:
                                            modelData.minimized
                                                ? "Minimized"
                                                : modelData.active
                                                    ? "Active"
                                                    : "Open"

                                        color:
                                            modelData.active
                                                ? root.nashiAccent
                                                : root.nashiMuted

                                        font.pixelSize: 9

                                        anchors.verticalCenter:
                                            parent.verticalCenter
                                    }
                                }

                                Row {
                                    id: controlsRow

                                    height: 28
                                    spacing: 5

                                    // ----------------------------
                                    // Minimize
                                    // ----------------------------

                                    Rectangle {
                                        width: 28
                                        height: 28

                                        radius: 8

                                        color:
                                            minimizeRestoreMouse.containsMouse
                                                ? Qt.rgba(
                                                    root.nashiAccent.r,
                                                    root.nashiAccent.g,
                                                    root.nashiAccent.b,
                                                    0.16
                                                )
                                                : Qt.rgba(
                                                    0.5,
                                                    0.5,
                                                    0.5,
                                                    0.08
                                                )

                                        border.color:
                                            minimizeRestoreMouse.containsMouse
                                                ? Qt.rgba(
                                                    root.nashiAccent.r,
                                                    root.nashiAccent.g,
                                                    root.nashiAccent.b,
                                                    0.45
                                                )
                                                : root.nashiHairline

                                        border.width: 1

                                        Text {
                                            anchors.centerIn:
                                                parent

                                            text:
                                                modelData.minimized
                                                    ? "➕"
                                                    : "➖"

                                            color:
                                                modelData.minimized
                                                    ? root.nashiAccent
                                                    : root.nashiMuted

                                            font.pixelSize:
                                                modelData.minimized
                                                    ? 15
                                                    : 11
                                        }

                                        MouseArea {
                                            id: minimizeRestoreMouse

                                            anchors.fill: parent

                                            hoverEnabled: true

                                            cursorShape:
                                                Qt.PointingHandCursor

                                            onClicked: {
                                                if (modelData.minimized) {
                                                    TaskManager.restoreWindow(
                                                        modelData.internalId
                                                    )
                                                } else {
                                                    TaskManager.minimizeWindow(
                                                        modelData.internalId
                                                    )
                                                }
                                            }
                                        }
                                    }

                                    // ----------------------------
                                    // Close
                                    // ----------------------------

                                    Rectangle {
                                        width: 28
                                        height: 28

                                        radius: 8

                                        color:
                                            closeMouse.containsMouse
                                                ? Qt.rgba(
                                                    1.0,
                                                    0.25,
                                                    0.25,
                                                    0.18
                                                )
                                                : Qt.rgba(
                                                    0.5,
                                                    0.5,
                                                    0.5,
                                                    0.08
                                                )

                                        border.color:
                                            closeMouse.containsMouse
                                                ? Qt.rgba(
                                                    1.0,
                                                    0.35,
                                                    0.35,
                                                    0.55
                                                )
                                                : root.nashiHairline

                                        border.width: 1

                                        Text {
                                            anchors.centerIn:
                                                parent

                                            text: "✖️"

                                            color:
                                                closeMouse.containsMouse
                                                    ? "#ff6666"
                                                    : root.nashiMuted

                                            font.pixelSize: 13
                                            font.bold: true
                                        }

                                        MouseArea {
                                            id: closeMouse

                                            anchors.fill: parent

                                            hoverEnabled: true

                                            cursorShape:
                                                Qt.PointingHandCursor

                                            onClicked: {
                                                TaskManager.closeWindow(
                                                    modelData.internalId
                                                )
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        MouseArea {
                            id: cardMouse

                            anchors.fill: parent

                            hoverEnabled: true

                            acceptedButtons:
                                Qt.NoButton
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
                    root.nashiHairline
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
                        root.nashiSubtle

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
                        root.nashiSubtle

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

            duration: 170
            easing.type:
                Easing.OutCubic
        }

        NumberAnimation {
            target: pickerTranslate
            property: "y"

            from: 10
            to: 0

            duration: 170
            easing.type:
                Easing.OutCubic
        }

        NumberAnimation {
            target: pickerScale
            property: "xScale"

            from: 0.97
            to: 1

            duration: 170
            easing.type:
                Easing.OutCubic
        }

        NumberAnimation {
            target: pickerScale
            property: "yScale"

            from: 0.97
            to: 1

            duration: 170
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