pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes
import NashiUI
import NashiKit

// Accueil du bureau : le moment présent en orbite. L'heure est l'astre du
// centre ; la fenêtre à reprendre, la musique, les téléchargements, les
// notifications et le prochain rendez-vous tournent autour. Un rendez-vous
// se rapproche de l'heure à mesure qu'il arrive. Sans rien en cours, il ne
// reste que l'heure.
Item {
    id: home

    // Frappe sur le bureau, sans avoir cliqué sur la barre « Demande »
    signal askTyped(string text)
    signal notificationsRequested()

    property date now: new Date()
    // Distance au bas de l'écran, la même que la barre du lanceur
    property int bottomOffset: 90
    // L'heure et les astres
    property bool showContent: true
    // Écrire sur le bureau écrit dans la barre (pas avec le dock)
    property bool typeToAsk: true
    // Faux quand une fenêtre couvre l'écran : plus rien ne bouge
    property bool animated: true

    readonly property bool moving: animated && showContent && !Theme.reduceMotion

    // Tout caractère tapé va à la barre. L'espace reste aux astres qui ont
    // le focus.
    focus: true
    Keys.onPressed: event => {
        const shortcut = event.modifiers & (Qt.ControlModifier | Qt.MetaModifier | Qt.AltModifier)
        // AltGr (@, #, [ …) n'est pas un raccourci
        if (!typeToAsk || shortcut || event.text <= " " || event.text === "\u007f")
            return
        home.askTyped(event.text)
        event.accepted = true
    }
    Keys.onEscapePressed: unfolded = false

    // Un dock sur le côté ne doit pas couvrir l'accueil
    readonly property real leftInset:
        ThemeManager.bottomStyle === "dock" && ThemeManager.dockPosition === "left" ? Theme.dockHeight : 0
    readonly property real rightInset:
        ThemeManager.bottomStyle === "dock" && ThemeManager.dockPosition === "right" ? Theme.dockHeight : 0

    // Le centre, et l'échelle de tout ce qui l'entoure
    readonly property real cx: leftInset + (width - leftInset - rightInset) / 2
    readonly property real cy: height * 0.47
    readonly property real k: Math.max(0.6, Math.min(1.35, (width - leftInset - rightInset) / 1400, height / 800))
    readonly property real core: 112 * k
    readonly property var orbits: [270 * k, 400 * k, 540 * k]

    // Écrit directement sur le fond d'écran
    readonly property color ink: Theme.flowLight ? "#1a1530" : "#f3f0ff"
    readonly property color softInk: Theme.flowLight ? "#4d4766" : "#a9a4c0"

    readonly property color musicTone: "#f08ad0"
    readonly property color cometTone: "#8cdcff"
    readonly property color meetingTone: "#ffc9a8"

    readonly property var event: HomeInfo.nextEvent
    readonly property bool hasEvent: !!event.title
    // Commence dans moins d'un quart d'heure
    readonly property bool urgent: hasEvent && event.days === 0
        && event.minutes >= 0 && event.minutes < 15
    readonly property var player: MediaControl.player
    readonly property var download: HomeInfo.downloads[0]
    // Le dernier téléchargement arrivé, gardé une minute
    property string arrived: ""
    readonly property var unread: NotificationManager.notifications
        .filter(notification => !notification.read)
    readonly property int waiting: unread.length
    // Les notifications dépliées, les plus récentes d'abord
    property bool unfolded: false
    onWaitingChanged: if (waiting === 0) unfolded = false
    // La fenêtre active, sinon la dernière de la liste
    readonly property var lastWindow: {
        const windows = TaskManager.windows
        return windows.find(window => window.active) ?? windows[windows.length - 1] ?? null
    }
    readonly property bool busy: lastWindow !== null || !!player.name || download !== undefined
        || arrived !== "" || waiting > 0 || hasEvent

    readonly property string salute: {
        const hour = now.getHours()
        if (hour < 5 || hour >= 18)
            return qsTr("Bonsoir %1.")
        return hour < 12 ? qsTr("Bonjour %1.") : qsTr("Bon après-midi %1.")
    }

    readonly property string context: {
        if (PowerControl.batteryAvailable && !PowerControl.batteryCharging
                && PowerControl.batteryPercent <= 20)
            return qsTr("Batterie à %1 %, pense à brancher.").arg(PowerControl.batteryPercent)
        if (urgent)
            return event.minutes === 0 ? qsTr("« %1 » commence.").arg(event.title)
                                       : qsTr("« %1 » approche.").arg(event.title)
        return busy ? qsTr("Tout va bien.") : qsTr("Rien d’urgent. Profite.")
    }

    function eventWhen() {
        if (!hasEvent)
            return ""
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

    // Le temps qui fait se balancer les astres
    property real drift: 0
    // La place d'un astre sur son orbite, qu'il ne quitte jamais de plus de
    // quelques degrés
    function spot(orbit, degrees, phase) {
        const angle = (degrees + Math.sin(drift * 0.11 + phase) * 4) * Math.PI / 180
        return Qt.point(cx + Math.cos(angle) * orbits[orbit],
                        cy + Math.sin(angle) * orbits[orbit] * 0.52)
    }

    Timer {
        interval: 50
        running: home.moving && home.busy
        repeat: true
        onTriggered: home.drift += 0.05
    }
    Timer {
        interval: 1000
        running: home.visible && home.animated
        repeat: true
        triggeredOnStart: true
        onTriggered: home.now = new Date()
    }

    Connections {
        target: HomeInfo

        function onDownloadFinished(name) {
            home.arrived = name
            forget.restart()
        }
    }
    Timer {
        id: forget
        interval: 60000
        onTriggered: home.arrived = ""
    }

    // Un clic à côté replie les notifications
    MouseArea {
        anchors.fill: parent
        visible: home.unfolded
        onClicked: home.unfolded = false
    }

    Item {
        anchors.fill: parent
        visible: home.showContent

        // Les orbites, très pâles, seulement quand il y a du monde dessus
        Repeater {
            model: home.busy ? 3 : 0

            delegate: Shape {
                id: orbit

                required property int index

                preferredRendererType: Shape.CurveRenderer
                ShapePath {
                    strokeWidth: 1
                    strokeColor: Theme.withAlpha(Theme.accentColor, 0.13 - orbit.index * 0.028)
                    fillColor: "transparent"
                    PathAngleArc {
                        centerX: home.cx
                        centerY: home.cy
                        radiusX: home.orbits[orbit.index]
                        radiusY: home.orbits[orbit.index] * 0.52
                        sweepAngle: 360
                    }
                }
            }
        }

        // ====================================================
        // L'astre du moment : l'heure
        // ====================================================

        Shape {
            id: halo
            x: home.cx - width / 2
            y: home.cy - height / 2
            width: home.core * 5
            height: width
            ShapePath {
                strokeWidth: -1
                fillGradient: RadialGradient {
                    centerX: halo.width / 2
                    centerY: centerX
                    focalX: centerX
                    focalY: centerY
                    centerRadius: Math.max(1, halo.width / 2)
                    GradientStop { position: 0; color: Theme.withAlpha(Theme.accentColor, 0.18) }
                    GradientStop { position: 1; color: Theme.withAlpha(Theme.accentColor, 0) }
                }
                PathRectangle { width: halo.width; height: halo.height }
            }
        }
        Shape {
            x: home.cx
            y: home.cy
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                strokeWidth: 1.2
                strokeColor: Theme.withAlpha(Theme.accentColor, 0.45)
                fillGradient: RadialGradient {
                    centerX: 0
                    centerY: 0
                    focalX: -home.core * 0.3
                    focalY: -home.core * 0.4
                    centerRadius: Math.max(1, home.core)
                    GradientStop { position: 0; color: Theme.withAlpha(Theme.accentColor, 0.3) }
                    GradientStop { position: 0.7; color: Theme.withAlpha(Theme.accentColor, 0.11) }
                    GradientStop { position: 1; color: Theme.withAlpha(Theme.accentColor, 0.05) }
                }
                PathAngleArc { radiusX: home.core; radiusY: home.core; sweepAngle: 360 }
            }
            // L'arc des secondes
            ShapePath {
                strokeWidth: 2
                strokeColor: Theme.withAlpha(Theme.accentColor, 0.8)
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                PathAngleArc {
                    radiusX: home.core + 9
                    radiusY: home.core + 9
                    startAngle: -90
                    sweepAngle: home.now.getSeconds() * 6
                }
            }
        }
        Text {
            x: home.cx - width / 2
            y: home.cy - height / 2
            text: Qt.formatTime(home.now, "HH:mm")
            color: home.ink
            font { family: "Ubuntu"; weight: Font.ExtraLight; pixelSize: 62 * home.k }
        }
        Text {
            id: greeting
            x: home.cx - width / 2
            y: home.cy + home.core + 22
            textFormat: Text.PlainText
            text: home.salute.arg(HomeInfo.firstName)
            color: home.ink
            font { family: "Ubuntu"; weight: Font.Light; pixelSize: Math.max(18, 24 * home.k) }
        }
        Text {
            x: home.cx - width / 2
            anchors.top: greeting.bottom
            anchors.topMargin: 6
            width: Math.min(implicitWidth, home.width * 0.5)
            textFormat: Text.PlainText
            elide: Text.ElideRight
            text: home.context
            color: home.urgent ? (Theme.flowLight ? "#9a4d24" : "#ffc9a8") : home.softInk
            font { family: "Ubuntu"; pixelSize: Math.max(13, 14 * home.k) }
        }

        // ====================================================
        // Autour : ce qui se passe maintenant
        // ====================================================

        // Reprendre la dernière fenêtre
        HomePlanet {
            readonly property point place: home.spot(0, 196, 0)

            visible: home.lastWindow !== null
            x: place.x
            y: place.y
            radius: 24 * home.k
            tone: Theme.accentColor
            ink: home.ink
            soft: home.softInk
            side: "left"
            title: qsTr("Reprendre")
            detail: home.lastWindow ? home.lastWindow.title : ""
            hint: qsTr("Clique pour rouvrir")
            onClicked: TaskManager.restoreWindow(home.lastWindow.internalId)
        }

        // La musique : des ondes tant qu'elle joue
        HomePlanet {
            id: music

            readonly property point place: home.spot(0, -16, 2)

            visible: !!home.player.name
            x: place.x
            y: place.y
            radius: 22 * home.k
            tone: home.musicTone
            ink: home.ink
            soft: home.softInk
            side: "right"
            title: home.player.title || home.player.name || ""
            detail: home.player.playing ? (home.player.artist || home.player.name || "") : qsTr("En pause")
            hint: home.player.playing ? qsTr("Pause") : qsTr("Lire")
            onClicked: MediaControl.playPause()

            Repeater {
                model: music.visible && home.player.playing && home.moving ? 3 : 0

                delegate: Rectangle {
                    id: wave

                    required property int index
                    property real progress: 0

                    x: -width / 2
                    y: -height / 2
                    width: music.radius * 2 + progress * 68 * home.k
                    height: width
                    radius: width / 2
                    color: "transparent"
                    border { width: 1; color: Theme.withAlpha(home.musicTone, (1 - progress) * 0.45) }

                    SequentialAnimation on progress {
                        PauseAnimation { duration: wave.index * 740 }
                        NumberAnimation { from: 0; to: 1; duration: 2220; loops: Animation.Infinite }
                    }
                }
            }
        }

        // Le téléchargement : une comète, puis une planète quand il est arrivé
        HomePlanet {
            id: comet

            readonly property point place: home.spot(1, 24, 4)
            readonly property bool done: home.download === undefined

            visible: home.download !== undefined || home.arrived !== ""
            x: place.x
            y: place.y
            radius: 14 * home.k
            tone: done ? "#7fe0ae" : "#7fd4f5"
            ink: home.ink
            soft: home.softInk
            title: done ? home.arrived : home.download.name
            detail: done ? qsTr("Arrivé")
                : qsTr("%1 reçus").arg(Qt.locale().formattedDataSize(home.download.bytes))
            hint: qsTr("Ouvrir le dossier")
            onClicked: AppLauncher.openFile(HomeInfo.downloadsFolder)

            // La queue et l'anneau qui tourne : sa taille n'est pas connue
            Shape {
                visible: !comet.done
                z: -1
                preferredRendererType: Shape.CurveRenderer
                ShapePath {
                    strokeWidth: -1
                    fillGradient: LinearGradient {
                        x2: 120 * home.k
                        y2: -46 * home.k
                        GradientStop { position: 0; color: Theme.withAlpha(home.cometTone, 0.55) }
                        GradientStop { position: 1; color: Theme.withAlpha(home.cometTone, 0) }
                    }
                    startX: -2 * home.k
                    startY: -6 * home.k
                    PathLine { x: 120 * home.k; y: -46 * home.k }
                    PathLine { x: 3 * home.k; y: 6 * home.k }
                }
            }
            Shape {
                visible: !comet.done
                preferredRendererType: Shape.CurveRenderer
                ShapePath {
                    strokeWidth: 2.4
                    strokeColor: "#e6a0e6ff"
                    fillColor: "transparent"
                    capStyle: ShapePath.RoundCap
                    PathAngleArc {
                        radiusX: comet.radius + 9
                        radiusY: comet.radius + 9
                        startAngle: home.drift * 160
                        sweepAngle: 110
                    }
                }
            }
        }

        // Le rendez-vous : sa distance à l'heure, c'est le temps qui reste
        Item {
            id: meeting

            visible: home.hasEvent

            // De trois heures avant (au loin) à son début (contre l'heure)
            property real closeness: home.event.days === 0 && home.event.minutes >= 0
                ? Math.max(0, Math.min(1, 1 - home.event.minutes / 180)) : 0
            Behavior on closeness { NumberAnimation { duration: Theme.reduceMotion ? 0 : 1200 } }

            readonly property real farX: home.cx + Math.cos(-58 * Math.PI / 180) * home.orbits[2]
            readonly property real farY: home.cy + Math.sin(-58 * Math.PI / 180) * home.orbits[2] * 0.52
            readonly property real px: farX + (home.cx + home.core * 1.12 - farX) * closeness
            readonly property real py: farY + (home.cy - home.core * 0.92 - farY) * closeness

            Shape {
                preferredRendererType: Shape.CurveRenderer
                ShapePath {
                    strokeWidth: 1
                    strokeColor: Theme.withAlpha(home.meetingTone, 0.35)
                    strokeStyle: ShapePath.DashLine
                    dashPattern: [2, 7]
                    fillColor: "transparent"
                    startX: meeting.px
                    startY: meeting.py
                    PathLine {
                        x: home.cx + home.core * 0.74
                        y: home.cy - home.core * 0.68
                    }
                }
            }
            Repeater {
                model: home.urgent && home.moving ? 2 : 0

                delegate: Rectangle {
                    id: alert

                    required property int index
                    property real progress: 0

                    x: meeting.px - width / 2
                    y: meeting.py - height / 2
                    width: 36 * home.k + progress * 60 * home.k
                    height: width
                    radius: width / 2
                    color: "transparent"
                    border { width: 1; color: Theme.withAlpha(home.meetingTone, (1 - progress) * 0.7) }

                    SequentialAnimation on progress {
                        PauseAnimation { duration: alert.index * 700 }
                        NumberAnimation { from: 0; to: 1; duration: 1400; loops: Animation.Infinite }
                    }
                }
            }
            HomePlanet {
                x: meeting.px
                y: meeting.py
                radius: (13 + meeting.closeness * 8) * home.k
                tone: "#f2a870"
                ink: home.ink
                soft: home.softInk
                side: "right"
                title: home.event.title ?? ""
                detail: home.eventWhen()
                hint: qsTr("Ouvrir le calendrier")
                onClicked: AppLauncher.launch("org.nashi.Calendar")
            }
        }

        // Les notifications : de petites lunes autour d'une planète
        Item {
            id: inbox

            readonly property point place: home.spot(1, 158, 1)
            readonly property var shown: home.unfolded ? home.unread.slice(-4).reverse() : []

            visible: home.waiting > 0

            Repeater {
                model: Math.min(5, home.waiting)

                delegate: Rectangle {
                    required property int index
                    readonly property real angle: home.drift * 0.45
                        + index * Math.PI * 2 / Math.min(5, home.waiting)

                    x: inbox.place.x + Math.cos(angle) * 36 * home.k - width / 2
                    y: inbox.place.y + Math.sin(angle) * 20 * home.k - height / 2
                    width: 8 * home.k
                    height: width
                    radius: width / 2
                    color: Theme.accentTextColor
                }
            }

            HomePlanet {
                x: inbox.place.x
                y: inbox.place.y
                radius: 17 * home.k
                tone: "#b57cf0"
                ink: home.ink
                soft: home.softInk
                side: "left"
                title: home.unfolded ? "" : qsTr("%n notification(s)", "", home.waiting)
                detail: home.unfolded ? "" : qsTr("à lire")
                hint: home.unfolded ? qsTr("Replier") : qsTr("Déplier")
                onClicked: home.unfolded = !home.unfolded
            }

            // Dépliées : une étoile chacune, et le centre pour les autres
            Repeater {
                model: home.unfolded ? inbox.shown.length + 1 : 0

                delegate: Item {
                    id: leaf

                    required property int index
                    readonly property var note: inbox.shown[index]
                    readonly property bool more: note === undefined
                    readonly property real offset: index - inbox.shown.length / 2
                    readonly property bool opens: !more && note.actions.includes("default")
                    readonly property real sx: inbox.place.x - (92 - Math.abs(offset) * 14) * home.k
                    readonly property real sy: inbox.place.y + offset * 46

                    Rectangle {
                        readonly property real dx: leaf.sx - inbox.place.x
                        readonly property real dy: leaf.sy - inbox.place.y

                        x: inbox.place.x
                        y: inbox.place.y
                        width: Math.hypot(dx, dy)
                        height: 1
                        antialiasing: true
                        transformOrigin: Item.Left
                        rotation: Math.atan2(dy, dx) * 180 / Math.PI
                        color: Theme.withAlpha(Theme.accentColor, 0.3)
                    }
                    HomePlanet {
                        x: leaf.sx
                        y: leaf.sy
                        radius: 6
                        tone: Theme.accentColor
                        ink: home.ink
                        soft: home.softInk
                        side: "left"
                        title: leaf.more ? qsTr("Tout voir") : leaf.note.appName
                        detail: leaf.more ? "" : leaf.note.summary
                        hint: leaf.more ? "" : leaf.opens ? qsTr("Ouvrir") : qsTr("Marquer comme lue")
                        onClicked: {
                            if (leaf.more) {
                                home.unfolded = false
                                home.notificationsRequested()
                            } else if (leaf.opens) {
                                NotificationManager.invokeAction(leaf.note.id, "default")
                            } else {
                                NotificationManager.markAsRead(leaf.note.id)
                            }
                        }
                    }
                }
            }
        }
    }
}
