pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Assistant au premier lancement (nashi-welcome), ouvert par
// le shell à la première connexion. Airi accompagne, comme dans
// l'installateur : chaque choix s'applique tout de suite au bureau, et le
// fond de la fenêtre le montre. Fermer la fenêtre compte comme « vu » :
// l'assistant ne revient pas.
NWindow {
    id: window

    title: qsTr("Bienvenue dans Nashi")
    iconSource: "qrc:/nashi/icons/org.nashi.Welcome.svg"
    glyphSource: "qrc:/qt/qml/NashiKit/icons/app-settings.svg"
    width: 1120
    height: 740
    minimumWidth: 780
    minimumHeight: 600
    visible: true

    // Étapes : 0 salut, 1 ambiance, 2 fond, 3 bureau, 4 à toi
    property int step: 0
    readonly property int lastStep: 4
    readonly property bool finale: step === lastStep

    readonly property var stepNames: [qsTr("Salut"), qsTr("Ambiance"), qsTr("Fond"), qsTr("Bureau")]
    readonly property string firstName: (AccountSettings.currentUser.realName || "").trim().split(" ")[0]

    // Ce qu'Airi dit à chaque étape : une phrase, puis une précision
    readonly property string headline: {
        switch (step) {
        case 0: return firstName === "" ? qsTr("Salut, moi c’est Airi !")
                                        : qsTr("Salut %1, moi c’est Airi !").arg(firstName)
        case 1: return qsTr("Quelle ambiance te va ?")
        case 2: return qsTr("Et derrière les fenêtres ?")
        case 3: return qsTr("Comment on range ton bureau ?")
        default: return firstName === "" ? qsTr("C’est à toi !") : qsTr("C’est à toi, %1 !").arg(firstName)
        }
    }
    readonly property string detail: {
        switch (step) {
        case 0: return qsTr("Ton bureau est prêt. Quatre petites questions pour le faire à ton image.")
        case 1: return qsTr("Clair, sombre ou selon l’heure, puis ta couleur. Regarde, tout change en direct.")
        case 2: return qsTr("Nashi Flow suit ta couleur. Une image à toi marche aussi.")
        case 3: return qsTr("Touche un modèle pour l’essayer. Rien n’est définitif : tout se change dans Réglages.")
        default: return ThemeManager.bottomStyle === "bar"
            ? qsTr("Touche une phrase : je l’écris dans la barre « Demande », puis Entrée.")
            : qsTr("Voici quelques gestes utiles pour commencer.")
        }
    }

    // Ce qu'on peut essayer tout de suite dans la barre « Demande »
    readonly property var tries: [
        qsTr("ouvre le terminal"),
        qsTr("accent soleil"),
        qsTr("15% de 80"),
        "/danse"
    ]
    readonly property var gestures: [
        { keys: qsTr("Méta"), label: qsTr("Lanceur") },
        { keys: qsTr("Alt + Tab"), label: qsTr("Fenêtres") },
        { keys: qsTr("Méta + V"), label: qsTr("Presse-papiers") },
        { keys: qsTr("3 doigts ↑"), label: qsTr("Lanceur") },
        { keys: qsTr("Clic droit"), label: qsTr("Menu du bureau") }
    ]

    // Une petite joie à chaque choix
    Timer {
        id: cheer
        interval: 900
    }
    onStepChanged: if (step > 0) cheer.restart()

    Connections {
        target: ThemeManager
        function onModeChanged() { cheer.restart() }
        function onPaletteChanged() { cheer.restart() }
        function onWallpaperChanged() { cheer.restart() }
        function onTopStyleChanged() { cheer.restart() }
        function onBottomStyleChanged() { cheer.restart() }
    }

    onClosing: WelcomeSettings.finish()

    // Étape dans une zone qui défile si la fenêtre est petite
    component StepPage: Flickable {
        default property alias content: column.data

        clip: true
        contentWidth: width
        contentHeight: column.implicitHeight + 8
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

        ColumnLayout {
            id: column

            width: parent.width - 12
            spacing: 10
        }
    }

    // Un modèle de bureau : un petit écran dessiné, à toucher
    component DeskCard: Button {
        id: card

        // "vision" ou "classic" en haut, "bar" ou "dock" en bas
        property string kind: ""
        property bool selected: false
        readonly property bool above: kind === "vision" || kind === "classic"

        Layout.fillWidth: true
        Layout.preferredWidth: 100
        padding: 6
        Accessible.checkable: true
        Accessible.checked: selected

        background: Rectangle {
            radius: Theme.radiusMedium
            color: card.selected ? Theme.accentSoftColor
                : card.hovered ? Theme.surfaceHoverColor : Theme.cardColor
            border.width: card.selected || card.visualFocus ? 2 : 0
            border.color: Theme.accentColor
        }

        contentItem: ColumnLayout {
            spacing: 6

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 82
                radius: 12
                clip: true
                color: Theme.darkMode ? "#110f19" : "#ece8fb"

                // Panneau Vision : une pastille flottante au centre
                Rectangle {
                    visible: card.kind === "vision"
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 8
                    width: parent.width * 0.34
                    height: 12
                    radius: 6
                    color: Theme.accentColor
                }
                // Barre classique : toute la largeur
                Rectangle {
                    visible: card.kind === "classic"
                    width: parent.width
                    height: 11
                    color: Theme.accentColor

                    Rectangle {
                        x: 6; y: 4
                        width: 18; height: 3; radius: 1.5
                        color: Theme.inkColor
                    }
                    Rectangle {
                        anchors.right: parent.right
                        anchors.rightMargin: 6
                        y: 4
                        width: 26; height: 3; radius: 1.5
                        color: Theme.inkColor
                    }
                }
                // La fenêtre, pour l'échelle
                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: card.above ? 30 : 10
                    width: parent.width * 0.56
                    height: card.above ? 42 : 40
                    radius: 8
                    color: Theme.darkMode ? "#2a2838" : "#ffffff"
                }
                // Barre « Demande »
                Rectangle {
                    visible: card.kind === "bar"
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 8
                    width: parent.width * 0.66
                    height: 17
                    radius: 8.5
                    color: "transparent"
                    border.width: 2
                    border.color: Theme.accentColor

                    Rectangle {
                        x: 8
                        anchors.verticalCenter: parent.verticalCenter
                        width: parent.width * 0.4
                        height: 3
                        radius: 1.5
                        color: Theme.mutedTextColor
                    }
                }
                // Dock
                Row {
                    visible: card.kind === "dock"
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 8
                    spacing: 4

                    Repeater {
                        model: 5

                        Rectangle {
                            required property int index

                            width: Math.min(15, card.availableWidth / 7)
                            height: width
                            radius: width / 3
                            color: Theme.accentColor
                            opacity: 1 - index * 0.13
                        }
                    }
                }
            }

            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: card.text
                color: Theme.textColor
                font.pixelSize: 13
                font.weight: card.selected ? Font.DemiBold : Font.Normal
                elide: Text.ElideRight
            }
        }
    }

    // Nashi Flow (ou le fond choisi), aux couleurs de l'accent
    NWallpaper {
        anchors.fill: parent
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: window.contentMargin
        anchors.topMargin: 6
        spacing: 16

        // Le chemin : chaque étape s'ouvre d'un clic
        Row {
            Layout.alignment: Qt.AlignHCenter
            spacing: 6
            opacity: window.finale ? 0 : 1
            enabled: !window.finale

            Repeater {
                model: window.stepNames

                Rectangle {
                    id: chip

                    required property string modelData
                    required property int index
                    readonly property bool current: index === window.step
                    readonly property bool done: index < window.step

                    width: chipText.implicitWidth + 24
                    height: 30
                    radius: 15
                    color: current ? Theme.accentColor
                        : chipHover.hovered ? Theme.surfaceHoverColor : Theme.glassColor
                    border.width: 1
                    border.color: done ? Qt.alpha(Theme.accentColor, 0.6) : Theme.hairlineColor

                    Accessible.role: Accessible.PageTab
                    Accessible.name: modelData
                    Accessible.onPressAction: window.step = index

                    Behavior on color { ColorAnimation { duration: Theme.motionFast } }

                    Text {
                        id: chipText

                        anchors.centerIn: parent
                        text: chip.done ? "✓ " + chip.modelData : chip.modelData
                        color: chip.current ? Theme.inkColor : chip.done ? Theme.textColor : Theme.mutedTextColor
                        font.pixelSize: 12
                        font.weight: chip.current ? Font.DemiBold : Font.Normal
                    }

                    HoverHandler {
                        id: chipHover
                        cursorShape: Qt.PointingHandCursor
                    }
                    TapHandler {
                        onTapped: window.step = chip.index
                    }
                }
            }
        }

        // Les questions : Airi à gauche, la réponse à droite
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !window.finale
            spacing: 22

            Item {
                Layout.preferredWidth: Math.min(340, window.width * 0.32)
                Layout.fillHeight: true

                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: guide.top
                    anchors.bottomMargin: 14
                    height: speechColumn.implicitHeight + 32
                    radius: Theme.radiusLarge
                    color: Theme.glassColor
                    border.width: 1
                    border.color: Qt.alpha(Theme.accentColor, 0.35)

                    // La pointe de la bulle
                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.verticalCenter: parent.bottom
                        width: 14
                        height: 14
                        rotation: 45
                        color: parent.color
                    }

                    ColumnLayout {
                        id: speechColumn

                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: 16
                        spacing: 8

                        Text {
                            Layout.fillWidth: true
                            textFormat: Text.PlainText
                            text: window.headline
                            color: Theme.textColor
                            font.pixelSize: 21
                            font.weight: Font.Bold
                            font.letterSpacing: -0.5
                            wrapMode: Text.WordWrap
                        }
                        Text {
                            Layout.fillWidth: true
                            textFormat: Text.PlainText
                            text: window.detail
                            color: Theme.mutedTextColor
                            font.pixelSize: 13
                            lineHeight: 1.2
                            wrapMode: Text.WordWrap
                        }
                    }
                }

                NAiri {
                    id: guide

                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    width: Math.min(230, parent.width * 0.8, parent.height * 0.42)
                    animated: !Theme.reduceMotion
                    mood: cheer.running || window.step === 0 ? "happy" : "listening"
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: Theme.radiusXLarge
                color: Theme.glassColor
                border.width: 1
                border.color: Theme.hairlineColor

                StackLayout {
                    anchors.fill: parent
                    anchors.margins: 18
                    currentIndex: Math.min(window.step, window.lastStep - 1)

                    // 0. Salut : ce qui attend
                    StepPage {
                        Text {
                            Layout.topMargin: 8
                            text: "Nashi"
                            color: Theme.textColor
                            font.pixelSize: 54
                            font.weight: Font.Bold
                            font.letterSpacing: -2.5
                        }
                        Text {
                            Layout.fillWidth: true
                            Layout.bottomMargin: 10
                            text: qsTr("Un bureau qui écoute, se range et te ressemble.")
                            color: Theme.accentTextColor
                            font.pixelSize: 16
                            wrapMode: Text.WordWrap
                        }

                        Repeater {
                            model: [
                                { icon: "✦", title: qsTr("La barre « Demande »"),
                                  text: qsTr("Écris ce que tu veux : ouvrir, calculer, régler.") },
                                { icon: "◈", title: qsTr("Nashi Spatial"),
                                  text: qsTr("Les fenêtres se disposent toutes seules.") },
                                { icon: "♥", title: qsTr("Airi"),
                                  text: qsTr("Elle te dit tes notifications et connaît quelques tours.") }
                            ]

                            delegate: Rectangle {
                                id: feature

                                required property var modelData

                                Layout.fillWidth: true
                                implicitHeight: 72
                                radius: Theme.radiusMedium
                                color: Theme.cardColor

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 16
                                    anchors.rightMargin: 16
                                    spacing: 14

                                    Rectangle {
                                        implicitWidth: 40
                                        implicitHeight: 40
                                        radius: 20
                                        color: Theme.accentSoftColor

                                        Text {
                                            anchors.centerIn: parent
                                            text: feature.modelData.icon
                                            color: Theme.accentTextColor
                                            font.pixelSize: 18
                                        }
                                    }

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 2

                                        Text {
                                            text: feature.modelData.title
                                            color: Theme.textColor
                                            font.pixelSize: 14
                                            font.weight: Font.DemiBold
                                        }
                                        Text {
                                            Layout.fillWidth: true
                                            text: feature.modelData.text
                                            color: Theme.mutedTextColor
                                            font.pixelSize: 12
                                            elide: Text.ElideRight
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // 1. Ambiance
                    StepPage {
                        SectionLabel { text: qsTr("Mode") }

                        SettingsGroup {
                            padding: 15

                            ModeChooser {
                                Layout.fillWidth: true
                            }
                        }

                        SectionLabel { text: qsTr("Couleur d’accent") }

                        SettingsGroup {
                            padding: 15

                            AccentChooser {}
                        }
                    }

                    // 2. Fond d'écran
                    StepPage {
                        WallpaperSection {
                            Layout.fillWidth: true
                        }
                    }

                    // 3. Bureau et clavier
                    StepPage {
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 16
                            uniformCellSizes: true

                            ColumnLayout {
                                spacing: 6

                                SectionLabel { text: qsTr("En haut") }

                                RowLayout {
                                    spacing: 8

                                    DeskCard {
                                        kind: "vision"
                                        text: qsTr("Panneau Vision")
                                        selected: ThemeManager.topStyle === kind
                                        onClicked: ThemeManager.topStyle = kind
                                    }
                                    DeskCard {
                                        kind: "classic"
                                        text: qsTr("Barre classique")
                                        selected: ThemeManager.topStyle === kind
                                        onClicked: ThemeManager.topStyle = kind
                                    }
                                }
                            }

                            ColumnLayout {
                                spacing: 6

                                SectionLabel { text: qsTr("En bas") }

                                RowLayout {
                                    spacing: 8

                                    DeskCard {
                                        kind: "bar"
                                        text: qsTr("Barre « Demande »")
                                        selected: ThemeManager.bottomStyle === kind
                                        onClicked: ThemeManager.bottomStyle = kind
                                    }
                                    DeskCard {
                                        kind: "dock"
                                        text: qsTr("Dock")
                                        selected: ThemeManager.bottomStyle === kind
                                        onClicked: ThemeManager.bottomStyle = kind
                                    }
                                }
                            }
                        }

                        SettingsGroup {
                            Layout.topMargin: 8

                            SettingRow {
                                title: qsTr("Disposition du clavier")
                                description: InputSettings.layouts.length === 0 ? qsTr("Registre des dispositions XKB indisponible.") : ""

                                SettingCombo {
                                    Accessible.name: qsTr("Disposition du clavier")
                                    enabled: InputSettings.layouts.length > 0
                                    model: InputSettings.layouts
                                    selectedId: InputSettings.layout
                                    placeholder: qsTr("Disposition système")
                                    onChosen: id => InputSettings.setLayout(id)
                                }
                            }

                            SettingRow {
                                visible: ThemeManager.bottomStyle === "dock"
                                divider: true
                                title: qsTr("Position du dock")

                                SettingCombo {
                                    width: 220
                                    Accessible.name: qsTr("Position du dock")
                                    model: [
                                        { id: "bottom", label: qsTr("En bas") },
                                        { id: "left", label: qsTr("À gauche") },
                                        { id: "right", label: qsTr("À droite") }
                                    ]
                                    selectedId: ThemeManager.dockPosition
                                    onChosen: id => ThemeManager.dockPosition = id
                                }
                            }

                            SettingRow {
                                divider: true
                                title: qsTr("Nashi Spatial")
                                description: qsTr("Les fenêtres se disposent toutes seules. Meta+Maj+E pour changer.")

                                NSwitch {
                                    Accessible.name: "Nashi Spatial"
                                    checked: ThemeManager.spatial
                                    onToggled: value => ThemeManager.spatial = value
                                }
                            }

                            SettingRow {
                                divider: true
                                title: qsTr("Accueil sur le bureau")
                                description: qsTr("L’heure, le salut et « En ce moment » sur le fond d’écran.")

                                NSwitch {
                                    Accessible.name: qsTr("Accueil sur le bureau")
                                    checked: ThemeManager.desktopClock
                                    onToggled: value => ThemeManager.desktopClock = value
                                }
                            }
                        }
                    }
                }
            }
        }

        // La fin : Airi au milieu de son souffle, et de quoi essayer
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: window.finale
            clip: true

            Item {
                id: stage

                anchors.top: parent.top
                anchors.bottom: words.top
                width: parent.width

                readonly property real ring: Math.min(width, height)

                AiriEnergy {
                    anchors.centerIn: parent
                    width: stage.ring
                    height: width
                    accent: Theme.accentColor
                    NumberAnimation on time {
                        from: 0
                        to: 1
                        duration: 3840
                        loops: Animation.Infinite
                        running: window.finale && !Theme.reduceMotion
                    }
                    NumberAnimation on turn {
                        from: 0
                        to: 1
                        duration: 8400
                        loops: Animation.Infinite
                        running: window.finale && !Theme.reduceMotion
                    }
                }

                NAiri {
                    anchors.centerIn: parent
                    width: stage.ring * 0.42
                    animated: !Theme.reduceMotion
                    mood: "happy"
                    trick: window.finale ? "party" : ""
                }
            }

            // La fête : une pluie de confettis
            Repeater {
                model: window.finale && !Theme.reduceMotion ? 60 : 0

                Rectangle {
                    id: confetti

                    required property int index
                    readonly property real start: Math.random()
                    property real fall: 0

                    x: start * parent.width + Math.sin(fall * 9 + index) * 18
                    y: -20 + fall * (parent.height + 20)
                    width: 8
                    height: 12
                    radius: 2
                    rotation: fall * 720 + index * 37
                    color: ["#c5b5ff", "#a8e6c4", "#ffb5c7", "#a9d4ff", "#f6d08b"][index % 5]
                    visible: fall > 0 && fall < 1

                    SequentialAnimation on fall {
                        PauseAnimation { duration: (confetti.index * 137) % 2500 }
                        NumberAnimation { from: 0; to: 1; duration: 2400 + (confetti.index * 53) % 1600 }
                    }
                }
            }

            ColumnLayout {
                id: words

                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                width: Math.min(720, parent.width)
                spacing: 8

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    textFormat: Text.PlainText
                    text: window.headline
                    color: Theme.textColor
                    font.pixelSize: 28
                    font.weight: Font.Bold
                    font.letterSpacing: -0.8
                    wrapMode: Text.WordWrap
                }
                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    textFormat: Text.PlainText
                    text: window.detail
                    color: Theme.mutedTextColor
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }

                Row {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 6
                    visible: ThemeManager.bottomStyle === "bar"
                    spacing: 8

                    Repeater {
                        model: window.tries

                        NButton {
                            required property string modelData

                            text: "✦ " + modelData
                            onClicked: ShellAsk.ask(modelData)
                        }
                    }
                }

                Row {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 10
                    spacing: 8

                    Repeater {
                        model: window.gestures

                        Rectangle {
                            id: gesture

                            required property var modelData

                            width: gestureRow.implicitWidth + 24
                            height: 32
                            radius: 16
                            color: Theme.glassColor
                            border.width: 1
                            border.color: Theme.hairlineColor

                            Row {
                                id: gestureRow

                                anchors.centerIn: parent
                                spacing: 8

                                Text {
                                    text: gesture.modelData.keys
                                    color: Theme.accentTextColor
                                    font.pixelSize: 12
                                    font.weight: Font.DemiBold
                                }
                                Text {
                                    text: gesture.modelData.label
                                    color: Theme.mutedTextColor
                                    font.pixelSize: 12
                                }
                            }
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            NButton {
                visible: window.step === 0
                text: qsTr("Passer")
                onClicked: window.close()
            }

            NButton {
                visible: window.step > 0
                text: qsTr("Retour")
                onClicked: window.step -= 1
            }

            Item { Layout.fillWidth: true }

            NButton {
                visible: window.finale
                text: qsTr("Ouvrir les Réglages")
                onClicked: {
                    WelcomeSettings.openSettings()
                    window.close()
                }
            }

            NButton {
                primary: true
                text: window.step === 0 ? qsTr("Commencer")
                    : window.finale ? qsTr("Terminer") : qsTr("Suivant")
                onClicked: {
                    if (window.finale)
                        window.close()
                    else
                        window.step += 1
                }
            }
        }
    }
}
