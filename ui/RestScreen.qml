import QtQuick
import NashiUI
import NashiKit

// Calme, au repos : l'heure, la date, et une seule ligne pour ce qui compte
// maintenant (une notification, sinon le prochain rendez-vous). Rien d'autre.
// Ce qu'on tape ici va à la ligne d'intention. Derrière, Nashi Aura respire.
Item {
    id: rest

    // Frappe sur le bureau : elle continue dans la ligne d'intention
    signal askTyped(string text)
    // Une ligne touchée : la demande correspondante dans la ligne
    signal askRequested(string text)

    // Faux sur les écrans secondaires : seulement le fond
    property bool showContent: true
    // L'écran de ce fond : ses fenêtres ouvertes font la concentration
    property string screenName: ""
    // Ce que fait le shell : « listening », « executing », « activity », ou « rest »
    property string shellMood: "rest"
    property date now: new Date()

    readonly property var unread: NotificationManager.notifications.filter(n => !n.read)
    readonly property var latest: unread.length > 0 ? unread[unread.length - 1] : null
    readonly property var event: HomeInfo.nextEvent
    readonly property bool hasEvent: !!event.title

    readonly property real k: Math.max(0.7, Math.min(1.3, width / 1600, height / 900))

    function eventWhen() {
        if (event.days > 1)
            return qsTr("dans %n jour(s)", "", event.days)
        if (event.days === 1)
            return event.time ? qsTr("demain à %1").arg(event.time) : qsTr("demain")
        if (event.minutes < 0)
            return qsTr("aujourd’hui")
        if (event.minutes === 0)
            return qsTr("maintenant")
        const hours = Math.floor(event.minutes / 60)
        return hours > 0
            ? qsTr("dans %1 h %2").arg(hours).arg(String(event.minutes % 60).padStart(2, "0"))
            : qsTr("dans %1 min").arg(event.minutes)
    }

    // L'état de l'ordinateur, seulement quand il mérite d'être dit
    readonly property string status: {
        const parts = []
        if (PowerControl.batteryAvailable) {
            if (PowerControl.batteryCharging)
                parts.push(qsTr("en charge, %1 %").arg(PowerControl.batteryPercent))
            else if (PowerControl.batteryPercent <= 20)
                parts.push(qsTr("batterie à %1 %, pense à brancher").arg(PowerControl.batteryPercent))
        }
        if (NetworkControl && NetworkControl.networkAvailable && !NetworkControl.networkConnected)
            parts.push(qsTr("hors ligne"))
        return parts.join(" · ")
    }

    // ============================================================
    // Nashi Aura
    // ============================================================

    // Une fenêtre ouverte sur cet écran : on travaille, l'aura se tait
    readonly property bool working: TaskManager.windows.some(window => !window.minimized
        && (rest.screenName === "" || window.screen === rest.screenName))
    property bool night: false
    readonly property string auraMood: IdleWatch.idle ? "ambient"
        : shellMood !== "rest" ? shellMood
        : working || ThemeManager.doNotDisturb ? "focus"
        : "rest"

    // Une notification : une petite pulsation là où elle s'écrit
    function notify() {
        if (ThemeManager.doNotDisturb)
            return
        const at = rest.showContent && nowLine.text !== ""
            ? nowLine.mapToItem(rest, nowLine.width / 2, nowLine.height / 2)
            : Qt.point(rest.width / 2, rest.height - Calme.lineBottom - 20)
        aura.pulse(at.x / rest.width, at.y / rest.height)
    }

    function updateNight() {
        const hour = new Date().getHours()
        night = hour >= 22 || hour < 6
    }

    Timer {
        interval: 60000
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: rest.updateNight()
    }

    focus: true
    Keys.onPressed: event => {
        const shortcut = event.modifiers & (Qt.ControlModifier | Qt.MetaModifier | Qt.AltModifier)
        // AltGr (@, #, [ …) n'est pas un raccourci
        if (shortcut || event.text <= " " || event.text === "\u007f")
            return
        rest.askTyped(event.text)
        event.accepted = true
    }

    Timer {
        interval: 1000
        running: rest.showContent
        repeat: true
        triggeredOnStart: true
        onTriggered: rest.now = new Date()
    }

    Aura {
        id: aura

        anchors.fill: parent
        mood: rest.auraMood
        night: rest.night
        light: !Calme.dark
        accent: Theme.accentColor
        background: Calme.bg
        still: Theme.reduceMotion
    }

    Column {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: -24 * rest.k
        visible: rest.showContent
        spacing: 6 * rest.k

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            // 12 h si la langue le veut, mais sans AM / PM
            text: Qt.formatTime(rest.now, Qt.locale().timeFormat(Locale.ShortFormat).toLowerCase().indexOf("a") >= 0
                ? "h:mm" : "HH:mm")
            color: Calme.ink
            font { family: Calme.font; pixelSize: 128 * rest.k; weight: Font.ExtraLight; letterSpacing: -4 * rest.k }
            Accessible.role: Accessible.StaticText
            Accessible.name: text
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: rest.now.toLocaleDateString(Qt.locale(), "dddd d MMMM")
            color: Calme.soft
            font { family: Calme.font; pixelSize: 17 * rest.k }
        }

        Item { width: 1; height: 36 * rest.k }

        // Ce qui compte maintenant : une ligne, au plus
        Text {
            id: nowLine

            anchors.horizontalCenter: parent.horizontalCenter
            width: Math.min(implicitWidth, rest.width * 0.7)
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            textFormat: Text.StyledText
            text: {
                if (rest.latest) {
                    const more = rest.unread.length > 1
                        ? "<font color='%1'>  ·  %2</font>".arg(Calme.faint)
                            .arg(qsTr("et %n autre(s)", "", rest.unread.length - 1))
                        : ""
                    return "<font color='%1'>%2</font>  %3%4".arg(Calme.ink)
                        .arg(plain(rest.latest.summary || rest.latest.appName))
                        .arg(plain(rest.latest.appName && rest.latest.summary ? rest.latest.appName : ""))
                        .arg(more)
                }
                if (ThemeManager.doNotDisturb)
                    return qsTr("Calme. Rien ne te dérangera.")
                if (rest.hasEvent)
                    return "<font color='%1'>%2</font>  %3".arg(Calme.ink)
                        .arg(plain(rest.event.title)).arg(rest.eventWhen())
                return ""
            }
            color: Calme.soft
            font { family: Calme.font; pixelSize: 17 * rest.k }

            function plain(text) {
                return String(text ?? "").replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;")
            }

            MouseArea {
                anchors.fill: parent
                enabled: rest.latest !== null || rest.hasEvent
                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                onClicked: rest.askRequested(rest.latest ? qsTr("notifications") : qsTr("agenda"))
            }
        }

        // Une activité rangée, ou coupée par la fin de la session : la reprendre
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: Activities.proposal !== "" && Activities.current === ""
            spacing: 18 * rest.k
            height: visible ? implicitHeight : 0

            Text {
                text: qsTr("Tu reprends « %1 » ?").arg(Activities.proposal)
                color: Calme.soft
                font { family: Calme.font; pixelSize: 17 * rest.k }
            }

            Text {
                text: qsTr("oui")
                color: Calme.light
                font { family: Calme.font; pixelSize: 17 * rest.k }
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Reprendre « %1 »").arg(Activities.proposal)

                MouseArea {
                    anchors.fill: parent
                    anchors.margins: -8
                    cursorShape: Qt.PointingHandCursor
                    onClicked: Activities.resume(Activities.proposal)
                }
            }

            Text {
                text: qsTr("plus tard")
                color: Calme.faint
                font { family: Calme.font; pixelSize: 17 * rest.k }
                Accessible.role: Accessible.Button
                Accessible.name: text

                MouseArea {
                    anchors.fill: parent
                    anchors.margins: -8
                    cursorShape: Qt.PointingHandCursor
                    onClicked: Activities.later()
                }
            }
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: text !== ""
            text: rest.status
            color: Calme.faint
            font { family: Calme.font; pixelSize: 14 * rest.k }
        }
    }
}
