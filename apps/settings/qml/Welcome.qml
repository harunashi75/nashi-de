pragma ComponentBehavior: Bound

import QtQuick

import NashiKit
import NashiSettings

// Accueil au premier lancement (nashi-welcome), en Calme (maquette
// design/calme/ecrans.html) : Airi au milieu de l'écran, quatre phrases, et
// les seuls choix qui comptent au début (jour ou nuit, sa couleur). Chaque
// choix s'applique tout de suite. Fermer compte comme « vu » : l'accueil ne
// revient pas.
Window {
    id: window

    title: qsTr("Bienvenue dans Nashi")
    visible: true
    visibility: Window.FullScreen
    width: 1280
    height: 800
    color: bg

    readonly property color bg: Theme.darkMode ? "#0c0c0d" : "#f3f2ef"
    readonly property color ink: Theme.darkMode ? "#ecebe8" : "#1c1c1b"
    readonly property color soft: Theme.darkMode ? "#8d8b86" : "#7a7873"
    readonly property color faint: Theme.darkMode ? "#4a4946" : "#b9b7b1"
    readonly property color lineColor: Theme.darkMode ? "#2a2a2b" : "#dddbd6"
    readonly property color light: Theme.darkMode ? Theme.accentColor : Theme.accentTextColor
    readonly property bool animated: !Theme.reduceMotion

    // 0 salut, 1 jour ou nuit, 2 la ligne, 3 à toi
    property int step: 0
    readonly property int lastStep: 3
    readonly property string firstName: {
        const name = String(AccountSettings.currentUser.realName || AccountSettings.currentUser.userName || "")
            .trim().split(" ")[0]
        return name.charAt(0).toUpperCase() + name.slice(1)
    }

    readonly property var steps: [
        { say: firstName !== "" ? qsTr("Salut %1, moi c’est Airi.").arg(firstName) : qsTr("Salut, moi c’est Airi."),
          more: qsTr("Ici, il n’y a presque rien. C’est voulu : ton écran reste à toi.") },
        { say: qsTr("Plutôt jour, ou plutôt nuit ?"),
          more: qsTr("Et ma couleur, si tu veux en changer.") },
        { say: qsTr("Tout passe par une seule ligne."),
          more: qsTr("Écris ce que tu veux, en bas de l’écran. Essaie l’une de celles-ci plus tard :") },
        { say: qsTr("C’est à toi."),
          more: qsTr("Je suis la petite lumière dans la ligne. Je me réchauffe quand quelque chose t’attend.") }
    ]

    // Un choix fait sourire Airi un instant
    property bool pleased: false
    Timer {
        id: cheer
        interval: 900
        onTriggered: window.pleased = false
    }
    function smile() {
        pleased = true
        cheer.restart()
    }

    function next() {
        if (step < lastStep)
            step += 1
        else
            close()
    }

    onClosing: WelcomeSettings.finish()

    Behavior on color { ColorAnimation { duration: 800 } }

    Item {
        anchors.fill: parent
        focus: true
        Keys.onPressed: event => {
            if (event.key === Qt.Key_Escape) {
                window.close()
                event.accepted = true
            } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Right) {
                window.next()
                event.accepted = true
            } else if (event.key === Qt.Key_Left && window.step > 0) {
                window.step -= 1
                event.accepted = true
            }
        }

        HoverHandler {
            id: pointer
        }

        // Où l'on en est (les deux étapes du milieu)
        Row {
            anchors { horizontalCenter: parent.horizontalCenter; top: parent.top; topMargin: 28 }
            spacing: 8
            opacity: window.step === 0 || window.step === window.lastStep ? 0 : 1
            Behavior on opacity { NumberAnimation { duration: 400 } }

            Repeater {
                model: 2
                Rectangle {
                    required property int index
                    width: 5
                    height: 5
                    radius: 2.5
                    color: index === window.step - 1 ? window.ink : window.lineColor
                }
            }
        }

        Column {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: -30
            width: Math.min(parent.width - 80, 620)

            NAiriLight {
                id: airi

                anchors.horizontalCenter: parent.horizontalCenter
                size: 84
                animated: window.animated
                light: window.light
                ink: window.ink
                background: window.bg
                mood: window.pleased || window.step === window.lastStep ? "happy" : "idle"
                lookX: pointer.hovered ? Math.max(-1, Math.min(1, (pointer.point.position.x - window.width / 2) / 400)) : 0
                lookY: pointer.hovered ? Math.max(-1, Math.min(1, (pointer.point.position.y - window.height / 2 + 120) / 400)) : 0
            }

            Item { width: 1; height: 34 }

            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: window.steps[window.step].say
                color: window.ink
                font { family: "Ubuntu"; weight: Font.Light; pixelSize: 30 }
                Accessible.role: Accessible.Heading
                Accessible.name: text
            }

            Text {
                width: parent.width
                topPadding: 8
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: window.steps[window.step].more
                color: window.soft
                font { family: "Ubuntu"; pixelSize: 16 }
            }

            Item { width: 1; height: 30 }

            // Jour, nuit ou selon l'heure ; puis la couleur d'Airi
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: window.step === 1
                spacing: 26

                Repeater {
                    model: [
                        { mode: "dark", text: qsTr("nuit") },
                        { mode: "light", text: qsTr("jour") },
                        { mode: "auto", text: qsTr("selon l’heure") }
                    ]

                    Text {
                        id: choice

                        required property var modelData
                        readonly property bool selected: ThemeManager.mode === modelData.mode

                        text: modelData.text
                        color: selected || choiceMouse.containsMouse ? window.ink : window.soft
                        bottomPadding: 2
                        font { family: "Ubuntu"; pixelSize: 16 }
                        Accessible.role: Accessible.RadioButton
                        Accessible.name: text
                        Accessible.checked: selected
                        Accessible.onPressAction: choiceMouse.clicked(null)

                        Rectangle {
                            anchors.bottom: parent.bottom
                            width: parent.width
                            height: 1
                            color: window.ink
                            visible: choice.selected
                        }

                        MouseArea {
                            id: choiceMouse
                            anchors.fill: parent
                            anchors.margins: -6
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                if (choice.modelData.mode === "dark")
                                    ThemeManager.setDarkMode()
                                else if (choice.modelData.mode === "light")
                                    ThemeManager.setLightMode()
                                else
                                    ThemeManager.setAutoMode()
                                window.smile()
                            }
                        }
                    }
                }

                Item { width: 4; height: 1 }

                Repeater {
                    model: ThemeManager.palettes()

                    Item {
                        id: swatch

                        required property string modelData
                        readonly property bool selected: ThemeManager.palette === modelData

                        anchors.verticalCenter: parent.verticalCenter
                        width: 13
                        height: 13
                        Accessible.role: Accessible.RadioButton
                        Accessible.name: Theme.accentNames[modelData]
                        Accessible.checked: selected

                        Rectangle {
                            anchors.centerIn: parent
                            width: 23
                            height: 23
                            radius: 11.5
                            color: "transparent"
                            border.width: 1
                            border.color: window.ink
                            visible: swatch.selected
                        }
                        Rectangle {
                            anchors.fill: parent
                            radius: 6.5
                            color: Theme.accents[swatch.modelData]
                        }
                        MouseArea {
                            anchors.fill: parent
                            anchors.margins: -6
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                ThemeManager.palette = swatch.modelData
                                window.smile()
                            }
                        }
                    }
                }
            }

            // Des phrases à essayer
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: window.step === 2
                spacing: 26

                Repeater {
                    model: [qsTr("ouvre le terminal"), qsTr("volume 30"), qsTr("nouvelle activité Lecture")]
                    Text {
                        required property string modelData
                        text: qsTr("« %1 »").arg(modelData)
                        color: window.soft
                        font { family: "Ubuntu"; pixelSize: 16 }
                    }
                }
            }
        }

        // Retour · continuer
        Row {
            anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 30 }
            spacing: 28

            Repeater {
                model: [
                    { id: "back", text: window.step === 0 ? qsTr("passer") : qsTr("retour") },
                    { id: "next", text: window.step === window.lastStep ? qsTr("commencer") : qsTr("continuer") }
                ]

                Text {
                    id: action

                    required property var modelData

                    text: modelData.text
                    color: modelData.id === "next" || actionMouse.containsMouse ? window.ink : window.soft
                    font { family: "Ubuntu"; pixelSize: 16 }
                    Accessible.role: Accessible.Button
                    Accessible.name: text
                    Accessible.onPressAction: actionMouse.clicked(null)

                    MouseArea {
                        id: actionMouse
                        anchors.fill: parent
                        anchors.margins: -8
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (action.modelData.id === "next")
                                window.next()
                            else if (window.step === 0)
                                window.close()
                            else
                                window.step -= 1
                        }
                    }
                }
            }
        }
    }
}
