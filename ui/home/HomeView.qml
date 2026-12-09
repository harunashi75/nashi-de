import QtQuick
import NashiUI
import NashiKit

// Accueil du bureau (maquette Nashi Vision) : à gauche la grande heure, le
// salut et une phrase de contexte ; à droite les cartes « En ce moment ».
// Tout vient des services du bureau, par des règles simples.
Item {
    id: home

    // La barre « Demande » : ouvre le lanceur avec ce texte
    signal askRequested(string text)
    signal notificationsRequested()

    property date now: new Date()
    // Distance au bas de l'écran, la même que la barre du lanceur
    property int bottomOffset: 90
    // Heure, salut et cartes ; barre « Demande »
    property bool showContent: true
    property bool showBar: true

    readonly property bool wide: width >= 900
    readonly property bool compact: width < 650 || height < 720
    // Le bloc central laisse la place à la barre et à ses suggestions
    readonly property real centerShift: showBar ? -48 : 0
    readonly property real margin: Math.max(20, Math.min(64, width * 0.045))
    // Un dock sur le côté ne doit pas couvrir l'accueil
    readonly property real leftMargin:
        margin + (ThemeManager.bottomStyle === "dock" && ThemeManager.dockPosition === "left" ? Theme.dockHeight : 0)
    readonly property real rightMargin:
        margin + (ThemeManager.bottomStyle === "dock" && ThemeManager.dockPosition === "right" ? Theme.dockHeight : 0)

    // Écrit directement sur le fond d'écran
    readonly property color ink: Theme.flowLight ? "#1a1530" : "#f3f0ff"
    readonly property color softInk: Theme.flowLight ? "#4d4766" : "#b7b2cc"

    readonly property var event: HomeInfo.nextEvent
    readonly property int unread: NotificationManager.unreadCount
    readonly property var player: MediaControl.player
    // La fenêtre active, sinon la dernière de la liste
    readonly property var lastWindow: {
        const windows = TaskManager.windows
        return windows.find(window => window.active) ?? windows[windows.length - 1] ?? null
    }

    readonly property string salute: {
        const hour = now.getHours()
        if (hour < 5 || hour >= 18)
            return qsTr("Bonsoir %1.")
        return hour < 12 ? qsTr("Bonjour %1.") : qsTr("Bon après-midi %1.")
    }

    readonly property string context: {
        const lines = []
        if (PowerControl.batteryAvailable && !PowerControl.batteryCharging
                && PowerControl.batteryPercent <= 20)
            lines.push(qsTr("Batterie à %1 %, pense à brancher.").arg(PowerControl.batteryPercent))
        if (event.title && event.days === 0)
            lines.push(event.time ? qsTr("« %1 » est prévu à %2.").arg(event.title).arg(event.time)
                                  : qsTr("« %1 » est prévu aujourd’hui.").arg(event.title))
        if (unread > 0)
            lines.push(qsTr("%n notification(s) à lire.", "", unread))
        return lines.length > 0 ? lines.slice(0, 2).join(" ") : qsTr("Rien d’urgent pour le moment.")
    }

    function eventWhen() {
        if (event.days === 0)
            return event.time ? qsTr("Prévu à %1").arg(event.time) : qsTr("Toute la journée")
        const day = new Date(event.date + "T12:00:00").toLocaleDateString(Qt.locale(), qsTr("dddd d MMMM"))
        return event.time ? day + " · " + event.time : day
    }

    function eventIn() {
        if (event.days === 1)
            return qsTr("Demain")
        if (event.days > 1)
            return qsTr("Dans %n jour(s)", "", event.days)
        if (event.minutes < 0)
            return qsTr("Aujourd’hui")
        if (event.minutes === 0)
            return qsTr("Maintenant")
        const hours = Math.floor(event.minutes / 60)
        return hours > 0
            ? qsTr("Dans %1 h %2").arg(hours).arg(String(event.minutes % 60).padStart(2, "0"))
            : qsTr("Dans %1 min").arg(event.minutes)
    }

    Timer {
        interval: 1000
        running: home.visible
        repeat: true
        onTriggered: {
            const current = new Date()
            if (current.getMinutes() !== home.now.getMinutes()
                    || current.getDate() !== home.now.getDate())
                home.now = current
        }
    }

    Column {
        id: hero

        x: home.leftMargin
        anchors.verticalCenter: parent.verticalCenter
        anchors.verticalCenterOffset: home.centerShift
        width: Math.min(620, home.wide ? parent.width - cards.width - home.leftMargin - home.rightMargin - 48
                                       : parent.width - home.leftMargin - home.rightMargin)
        spacing: home.compact ? 8 : 18

        Text {
            text: Qt.formatTime(home.now, "HH:mm")
            color: home.ink
            font {
                family: "Ubuntu"
                weight: Font.Light
                letterSpacing: -4
                pixelSize: home.compact ? 80 : Math.max(96, Math.min(168, home.width * 0.11))
            }
        }
        Text {
            width: parent.width
            wrapMode: Text.WordWrap
            textFormat: Text.PlainText
            text: home.salute.arg(HomeInfo.firstName)
            color: home.ink
            font { family: "Ubuntu"; weight: Font.Light; pixelSize: home.compact ? 24 : 34 }
        }
        Text {
            width: parent.width
            wrapMode: Text.WordWrap
            textFormat: Text.PlainText
            lineHeight: 1.35
            text: home.context
            color: home.softInk
            font { family: "Ubuntu"; pixelSize: home.compact ? 15 : 19 }
        }
    }

    Column {
        id: cards

        visible: home.wide
        anchors {
            right: parent.right
            rightMargin: home.rightMargin
            verticalCenter: parent.verticalCenter
            verticalCenterOffset: home.centerShift
        }
        width: Math.min(460, parent.width * 0.38)
        spacing: home.height < 900 ? 8 : 12

        Text {
            text: qsTr("EN CE MOMENT")
            color: home.softInk
            font { family: "Ubuntu"; pixelSize: 12; letterSpacing: 2.4 }
        }

        HomeCard {
            visible: home.lastWindow !== null
            title: qsTr("Reprendre")
            detail: home.lastWindow ? home.lastWindow.title : ""
            action: qsTr("Ouvrir")
            onClicked: TaskManager.restoreWindow(home.lastWindow.internalId)
        }
        HomeCard {
            visible: !!home.player.name
            title: home.player.title || home.player.name || ""
            detail: home.player.artist || home.player.name || ""
            action: home.player.playing ? qsTr("Pause") : qsTr("Lire")
            onClicked: MediaControl.playPause()
        }
        HomeCard {
            readonly property var download: HomeInfo.downloads[0]

            visible: download !== undefined
            title: download ? download.name : ""
            detail: download ? qsTr("Téléchargement · %1 reçus")
                .arg(Qt.locale().formattedDataSize(download.bytes)) : ""
            action: qsTr("Dossier")
            onClicked: AppLauncher.openFile(HomeInfo.downloadsFolder)
        }
        HomeCard {
            visible: !!home.event.title
            title: home.event.title ?? ""
            detail: visible ? home.eventWhen() : ""
            action: visible ? home.eventIn() : ""
            actionColor: Theme.darkMode ? "#ffc9a8" : "#9a4d24"
            onClicked: AppLauncher.launch("org.nashi.Calendar")
        }
        HomeCard {
            visible: home.unread > 0
            title: qsTr("%n notification(s)", "", home.unread)
            detail: qsTr("Dans le centre de notifications")
            action: qsTr("Voir")
            onClicked: home.notificationsRequested()
        }
        HomeCard {
            title: qsTr("Toutes les apps")
            detail: qsTr("Ou tape simplement ce que tu cherches")
            action: qsTr("Ouvrir")
            onClicked: home.askRequested(qsTr("apps"))
        }
    }

    // Suggestions et barre « Demande »
    Column {
        anchors {
            horizontalCenter: parent.horizontalCenter
            bottom: parent.bottom
            bottomMargin: home.bottomOffset
        }
        width: Math.min(760, home.width - 32)
        spacing: 14
        visible: home.showBar

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: home.showContent && home.width >= 650
            spacing: 8

            Repeater {
                model: [qsTr("photos"), qsTr("volume 30"),
                    NightLightSettings.available ? qsTr("lumière nuit") : "",
                    qsTr("verrouiller"), "12*8"].filter(chip => chip !== "")

                PanelButton {
                    required property string modelData

                    implicitHeight: 36
                    text: modelData
                    onClicked: home.askRequested(modelData)
                }
            }
        }

        Rectangle {
            width: parent.width
            height: 64
            radius: 32
            // La même que celle du lanceur, qui vient se poser dessus
            color: Theme.basePanelColor
            border.width: activeFocus ? 2 : 1
            border.color: Theme.withAlpha(Theme.accentColor, activeFocus ? 1 : 0.25)

            activeFocusOnTab: true
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Que veux-tu faire ?")
            Accessible.onPressAction: home.askRequested("")
            Keys.onReturnPressed: home.askRequested("")

            Rectangle {
                id: dot
                anchors.verticalCenter: parent.verticalCenter
                x: 26
                width: 8
                height: 8
                radius: 4
                color: Theme.accentColor
            }
            Text {
                anchors { left: dot.right; leftMargin: 14; verticalCenter: parent.verticalCenter }
                text: WorkspaceControl.count > 1
                    ? qsTr("%1 · demande quelque chose").arg(WorkspaceControl.currentName)
                    : qsTr("Demande. Nashi s’occupe du reste.")
                color: Theme.subtleTextColor
                font { family: "Ubuntu"; pixelSize: 19; weight: Font.Light }
            }
            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.IBeamCursor
                onClicked: home.askRequested("")
            }
        }
    }
}
