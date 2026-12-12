pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Shapes

import NashiKit
import NashiSettings

// Orbite, l'accueil des Réglages : plus de menus ni d'interrupteurs. Airi au
// centre, six astres qu'on façonne à la main, ou qu'on demande avec ses mots.
// Une frise permet de remonter le temps.
FocusScope {
    id: orbit

    // Pages classiques, pour ce qui n'est pas un astre
    property var groups: []
    signal openPage(string page)

    // Astre ouvert, -1 : la vue d'ensemble
    property int open: -1
    readonly property var scene: focusLoader.item
    readonly property string firstName: (AccountSettings.currentUser.realName || "").trim().split(" ")[0]
    property string spoken: ""
    property real clockTime: 0

    readonly property var kinds: [lightScene, soundScene, linksScene, energyScene, moodScene, spaceScene]

    Component { id: lightScene; OrbitLight {} }
    Component { id: soundScene; OrbitSound {} }
    Component { id: linksScene; OrbitLinks {} }
    Component { id: energyScene; OrbitEnergy {} }
    Component { id: moodScene; OrbitMood {} }
    Component { id: spaceScene; OrbitSpace {} }

    Timer {
        interval: 40
        repeat: true
        running: orbit.visible && !Theme.reduceMotion && orbit.Window.active
        onTriggered: orbit.clockTime += 0.04
    }

    function speak(text) {
        spoken = text
        joy.restart()
        hush.restart()
    }
    Timer { id: joy; interval: 2200 }
    Timer { id: hush; interval: 6000; onTriggered: orbit.spoken = "" }

    function dive(index) {
        spoken = ""
        open = index
        if (index >= 0)
            focusLoader.forceActiveFocus()
        else
            words.forceActiveFocus()
    }

    // ------------------------------------------------------------
    // Remonter le temps
    // ------------------------------------------------------------
    property var past: []

    function snapshot() {
        return {
            brightness: DisplayControl.brightnessAvailable ? DisplayControl.brightness : -1,
            temperature: NightLightSettings.temperature,
            evening: NightLightSettings.eveningBegin,
            morning: NightLightSettings.morningBegin,
            nightMode: NightLightSettings.mode,
            night: NightLightSettings.active,
            volume: AudioSettings.output.volume,
            muted: !!AudioSettings.output.muted,
            performance: PowerSettings.activePerformance,
            palette: ThemeManager.palette,
            mode: ThemeManager.mode,
            spatial: ThemeManager.spatial,
            hideBars: ThemeManager.autoHideBars,
            quiet: ThemeManager.doNotDisturb
        }
    }
    function remember(what) {
        const state = snapshot()
        const last = past[past.length - 1]
        if (last && JSON.stringify(last.state) === JSON.stringify(state))
            return
        past = past.concat([{ state: state, what: what,
                              at: new Date().toLocaleTimeString(Qt.locale(), Locale.ShortFormat) }]).slice(-9)
    }
    function travel(index) {
        const s = past[index].state
        if (s.brightness >= 0)
            DisplayControl.setBrightness(s.brightness)
        if (NightLightSettings.available) {
            NightLightSettings.setTemperature(s.temperature)
            NightLightSettings.setMode(s.nightMode)
            NightLightSettings.setEveningBegin(s.evening)
            NightLightSettings.setMorningBegin(s.morning)
            NightLightSettings.setActive(s.night)
        }
        if (AudioSettings.available && s.volume !== undefined) {
            AudioSettings.setVolume(false, s.volume)
            AudioSettings.setMuted(false, s.muted)
        }
        if (s.performance !== "" && s.performance !== PowerSettings.activePerformance)
            PowerSettings.setActivePerformance(s.performance)
        ThemeManager.palette = s.palette
        ThemeManager.mode = s.mode
        ThemeManager.spatial = s.spatial
        ThemeManager.autoHideBars = s.hideBars
        ThemeManager.doNotDisturb = s.quiet
        past = past.slice(0, index)
        speak(qsTr("Voilà, comme avant."))
    }

    // ------------------------------------------------------------
    // Ce qu'on ressent
    // ------------------------------------------------------------
    function plain(text) {
        return text.trim().toLowerCase().normalize("NFD").replace(/[̀-ͯ]/g, "")
    }
    function dim(percent) {
        if (DisplayControl.brightnessAvailable)
            DisplayControl.setBrightness(percent)
    }
    function volume(percent) {
        if (!AudioSettings.available)
            return
        AudioSettings.setVolume(false, percent)
        AudioSettings.setMuted(false, false)
    }
    function calmEnergy() {
        if (PowerSettings.performanceChoices.indexOf("power-saver") >= 0)
            PowerSettings.setActivePerformance("power-saver")
    }
    function warm(on) {
        if (NightLightSettings.available)
            NightLightSettings.setNow(on)
    }

    readonly property var wishes: [
        { match: /\b(yeux|eblou|trop (fort|clair|de lumiere)|eyes|too bright)/, name: qsTr("j’ai mal aux yeux"),
          reply: qsTr("J’adoucis la lumière et je réchauffe les couleurs."),
          act: () => { dim(45); warm(true) } },
        { match: /\b(concentr|travail|focus|work\b)/, name: qsTr("je dois me concentrer"),
          reply: qsTr("Fenêtres rangées, notifications en silence, son discret."),
          act: () => { ThemeManager.spatial = true; ThemeManager.autoHideBars = true; ThemeManager.doNotDisturb = true; volume(20) } },
        { match: /\b(dormir|fatigu|bonne nuit|sleep\b|tired\b)/, name: qsTr("je vais dormir"),
          reply: qsTr("Tout se fait doux et silencieux. Bonne nuit."),
          act: () => { ThemeManager.mode = "dark"; ThemeManager.doNotDisturb = true; dim(25); warm(true)
                       if (AudioSettings.available) AudioSettings.setMuted(false, true) } },
        { match: /\b(train\b|voyage|durer|travel)/, name: qsTr("je prends le train"),
          reply: qsTr("Je fais durer l’énergie le plus longtemps possible."),
          act: () => { calmEnergy(); dim(50) } },
        { match: /\b(fete|danse|party|dance)/, name: qsTr("fais la fête"),
          reply: qsTr("C’est parti !"),
          act: () => { volume(85); ThemeManager.doNotDisturb = false } },
        { match: /\b(matin|reveil|bonjour|trop sombre|morning|wake|too dark)/, name: qsTr("bonjour, il fait sombre"),
          reply: qsTr("Bonjour ! J’ouvre les rideaux."),
          act: () => { ThemeManager.mode = "light"; ThemeManager.doNotDisturb = false; dim(100); warm(false) } }
    ]

    // Une envie, sinon la page de réglages qui en parle
    function hear(text) {
        const query = plain(text)
        if (query === "")
            return
        const wish = wishes.find(w => w.match.test(query) || query === plain(w.name))
        if (wish) {
            remember(wish.name)
            wish.act()
            speak(wish.reply)
            return
        }
        const entries = groups.reduce((all, group) => all.concat(group.pages), [])
        const terms = query.split(/\s+/).filter(term => term.length > 2)
        let best = null, score = 0
        for (const entry of entries) {
            const title = plain(entry.title), summary = plain(entry.summary)
            // L'identifiant de la page sert de mot-clé dans les deux langues
            const found = terms.reduce((n, term) => n + (title.includes(term) || entry.id.startsWith(term.slice(0, 6)) ? 3
                : summary.includes(term) ? 1 : 0), 0)
            if (found > score) {
                best = entry
                score = found
            }
        }
        if (best)
            openPage(best.id)
        else
            speak(qsTr("Je n’ai pas encore compris. Essaie une des idées."))
    }

    Keys.onEscapePressed: event => {
        if (open >= 0)
            dive(-1)
        else
            event.accepted = false
    }

    // ------------------------------------------------------------
    // Affichage
    // ------------------------------------------------------------
    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                textFormat: Text.PlainText
                text: orbit.open >= 0 && orbit.scene ? orbit.scene.name
                    : orbit.spoken !== "" ? orbit.spoken
                    : orbit.firstName === "" ? qsTr("Tout va bien.") : qsTr("Tout va bien, %1.").arg(orbit.firstName)
                color: Theme.textColor
                font.pixelSize: orbit.spoken !== "" && orbit.open < 0 ? 24 : 38
                font.weight: Font.Light
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                textFormat: Text.PlainText
                text: orbit.open < 0 ? qsTr("Touche un astre, ou dis-moi ce que tu ressens.")
                    : orbit.spoken !== "" ? orbit.spoken : orbit.scene ? orbit.scene.help : ""
                color: Theme.mutedTextColor
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
        }

        Item {
            id: sky

            Layout.fillWidth: true
            Layout.fillHeight: true

            readonly property real orb: Math.max(64, Math.min(130, height * 0.22, width * 0.14))
            readonly property real radiusX: Math.min(width / 2 - orb, 440)
            readonly property real radiusY: Math.max(40, Math.min((height - orb - 50) / 1.75, 240))

            // Vue d'ensemble
            Item {
                anchors.fill: parent
                visible: opacity > 0
                enabled: orbit.open < 0
                opacity: orbit.open < 0 ? 1 : 0
                scale: orbit.open < 0 ? 1 : 1.25

                Behavior on opacity { NumberAnimation { duration: Theme.motionNormal } }
                Behavior on scale { NumberAnimation { duration: Theme.motionNormal; easing.type: Easing.OutCubic } }

                // L'anneau sur lequel tournent les astres
                Shape {
                    anchors.fill: parent
                    preferredRendererType: Shape.CurveRenderer

                    ShapePath {
                        fillColor: "transparent"
                        strokeColor: Theme.withAlpha(Theme.accentColor, 0.16)
                        strokeWidth: 1
                        PathAngleArc {
                            centerX: sky.width / 2
                            centerY: sky.height / 2 - 18
                            radiusX: sky.radiusX
                            radiusY: sky.radiusY
                            sweepAngle: 360
                        }
                    }
                }

                Repeater {
                    model: orbit.kinds

                    Item {
                        id: planet

                        required property var modelData
                        required property int index
                        // Aucun astre juste en haut ni en bas
                        readonly property real place: index * Math.PI / 3 - 2 * Math.PI / 3

                        width: sky.orb
                        height: sky.orb
                        x: sky.width / 2 + Math.cos(place) * sky.radiusX - width / 2
                        y: sky.height / 2 - 18 + Math.sin(place) * sky.radiusY - height / 2
                        scale: hover.hovered || activeFocus ? 1.08 : 1
                        activeFocusOnTab: true

                        Accessible.role: Accessible.Button
                        Accessible.name: small.item ? small.item.name + ", " + small.item.status : ""
                        Accessible.onPressAction: orbit.dive(index)
                        Keys.onReturnPressed: orbit.dive(index)
                        Keys.onSpacePressed: orbit.dive(index)

                        Behavior on scale { NumberAnimation { duration: Theme.motionFast } }

                        Loader {
                            id: small

                            anchors.fill: parent
                            sourceComponent: planet.modelData
                            onLoaded: item.t = Qt.binding(() => orbit.open < 0 ? orbit.clockTime : 0)
                        }
                        Text {
                            id: label

                            anchors.top: parent.bottom
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: small.item ? small.item.name : ""
                            color: Theme.textColor
                            font.pixelSize: 15
                        }
                        Text {
                            anchors.top: label.bottom
                            anchors.horizontalCenter: parent.horizontalCenter
                            textFormat: Text.PlainText
                            text: small.item ? small.item.status : ""
                            color: Theme.mutedTextColor
                            font.pixelSize: 12
                        }
                        HoverHandler {
                            id: hover
                            cursorShape: Qt.PointingHandCursor
                        }
                        TapHandler { onTapped: orbit.dive(planet.index) }
                    }
                }
            }

            // L'astre ouvert
            Loader {
                id: focusLoader

                anchors.fill: parent
                active: orbit.open >= 0
                sourceComponent: orbit.open >= 0 ? orbit.kinds[orbit.open] : null
                focus: true

                onLoaded: {
                    item.compact = false
                    item.t = Qt.binding(() => orbit.clockTime)
                    item.remember.connect(orbit.remember)
                    item.say.connect(orbit.speak)
                    item.details.connect(orbit.openPage)
                    arrive.restart()
                }
                Keys.onPressed: event => {
                    const move = { [Qt.Key_Left]: [-1, 0], [Qt.Key_Right]: [1, 0],
                                   [Qt.Key_Up]: [0, -1], [Qt.Key_Down]: [0, 1] }[event.key]
                    if (move && item) {
                        orbit.remember(item.name)
                        item.step(move[0], move[1])
                        event.accepted = true
                    }
                }

                ParallelAnimation {
                    id: arrive
                    NumberAnimation { target: focusLoader; property: "opacity"; from: 0; to: 1; duration: Theme.motionNormal }
                    NumberAnimation { target: focusLoader; property: "scale"; from: 0.75; to: 1; duration: Theme.motionNormal; easing.type: Easing.OutCubic }
                }
            }

            // Airi : au centre, puis dans un coin pendant qu'on façonne
            NAiri {
                readonly property bool aside: orbit.open >= 0

                width: aside ? 78 : Math.max(90, Math.min(170, sky.height * 0.3, sky.width * 0.18))
                x: aside ? 0 : sky.width / 2 - width / 2
                y: aside ? sky.height - height : sky.height / 2 - 18 - height / 2
                animated: !Theme.reduceMotion
                mood: joy.running ? "happy" : words.text !== "" ? "listening" : "idle"

                Behavior on x { NumberAnimation { duration: Theme.motionNormal; easing.type: Easing.OutCubic } }
                Behavior on y { NumberAnimation { duration: Theme.motionNormal; easing.type: Easing.OutCubic } }
                Behavior on width { NumberAnimation { duration: Theme.motionNormal } }

                TapHandler {
                    onTapped: {
                        orbit.dive(-1)
                        joy.restart()
                    }
                }
            }

            Row {
                anchors.left: parent.left
                anchors.top: parent.top
                visible: orbit.open >= 0

                OrbitPill {
                    text: qsTr("← Orbite")
                    onClicked: orbit.dive(-1)
                }
            }
            OrbitPill {
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                visible: orbit.open >= 0
                text: qsTr("En détail")
                onClicked: orbit.openPage(orbit.scene.page)
            }
        }

        Flow {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: Math.min(implicitWidth, parent.width)
            Layout.maximumWidth: parent.width
            visible: orbit.height > 560
            spacing: 6

            Repeater {
                model: orbit.wishes

                OrbitPill {
                    required property var modelData

                    text: modelData.name
                    onClicked: orbit.hear(modelData.name)
                }
            }
        }

        OrbitField {
            id: words

            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: Math.min(580, parent.width)
            focus: true
            placeholderText: qsTr("Dis-le avec tes mots…")
            Accessible.name: placeholderText
            onAccepted: {
                orbit.hear(text)
                clear()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Item { Layout.preferredWidth: all.width }
            Item { Layout.fillWidth: true }

            // La frise du temps
            Text {
                visible: orbit.past.length > 0
                text: qsTr("remonter le temps")
                color: Theme.mutedTextColor
                font.pixelSize: 11
            }
            Repeater {
                model: orbit.past

                Rectangle {
                    id: moment

                    required property var modelData
                    required property int index

                    implicitWidth: 13
                    implicitHeight: 13
                    radius: 7
                    color: pointer.containsMouse || activeFocus ? Theme.accentColor : "transparent"
                    border.width: 1.5
                    border.color: Theme.accentColor
                    activeFocusOnTab: true
                    Accessible.role: Accessible.Button
                    Accessible.name: qsTr("Avant : %1, %2").arg(modelData.what).arg(modelData.at)
                    Accessible.onPressAction: orbit.travel(index)
                    Keys.onSpacePressed: orbit.travel(index)

                    MouseArea {
                        id: pointer
                        anchors.fill: parent
                        anchors.margins: -4
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: orbit.travel(moment.index)
                        onContainsMouseChanged: if (containsMouse) orbit.speak(moment.Accessible.name)
                    }
                }
            }

            Item { Layout.fillWidth: true }

            OrbitPill {
                id: all
                text: qsTr("Tous les réglages")
                onClicked: orbit.openPage("home")
            }
        }
    }
}
