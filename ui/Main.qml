import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

import NashiUI
import NashiKit

// Calme : le bureau de Nashi. Presque rien.
//  - au repos, l'heure, la date et une ligne pour ce qui compte (RestScreen) ;
//  - toujours, la ligne d'intention et la lumière d'Airi (AskWindow) ;
//  - au travail, les fenêtres, et dans les coins du bas l'heure et ce qui
//    mérite d'être dit (CornersWindow) ; le bord du haut se révèle au
//    pointeur (EdgeWindow) ;
//  - un contrôle n'apparaît que le temps d'en avoir besoin (EphemeralWindow) ;
//  - une notification s'écrit un instant au-dessus de la ligne (NoteLine) ;
//    ensuite le halo d'Airi reste chaud, et l'écran de repos en montre une ligne.
// Voir design/calme/index.html.
Window {
    id: rootWindow

    // Écran principal choisi dans Réglages › Affichage (sinon le premier).
    // main.cpp recrée l'interface quand il change ou quand un écran
    // apparaît ou disparaît.
    readonly property var primaryScreen:
        screenNamed(ScreenOrder.primaryName) ?? Qt.application.screens[0] ?? null

    function screenNamed(name) {
        const screens = Qt.application.screens
        for (let i = 0; i < screens.length; ++i) {
            if (name && screens[i].name === name)
                return screens[i]
        }
        return null
    }

    function secondaryScreens() {
        const screens = Qt.application.screens
        const result = []
        for (let i = 0; i < screens.length; ++i) {
            if (primaryScreen && screens[i].name !== primaryScreen.name)
                result.push(screens[i])
        }
        return result
    }

    // QScreen d'un écran de Qt.application.screens, pour layer-shell :
    // c'est lui qui choisit la sortie de la surface
    function layerScreen(screen) {
        return screen ? ScreenOrder.screen(screen.name) : null
    }

    screen: primaryScreen
    LayerShell.Window.screen: layerScreen(primaryScreen)
    width: screen ? screen.width : 800
    height: screen ? screen.height : 600
    visible: true
    title: "Nashi Desktop"
    color: Calme.bg

    flags: Qt.Window | Qt.FramelessWindowHint

    // Le fond : surface layer-shell plein écran sur la couche « Background »,
    // sous toutes les fenêtres. « desktop » : KWin lui donne le clavier quand
    // aucune fenêtre n'est active, pour écrire directement dans la ligne
    LayerShell.Window.scope: "desktop"
    LayerShell.Window.layer: LayerShell.Window.LayerBackground
    LayerShell.Window.anchors:
        LayerShell.Window.AnchorTop
        | LayerShell.Window.AnchorBottom
        | LayerShell.Window.AnchorLeft
        | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity:
        LayerShell.Window.KeyboardInteractivityOnDemand

    RestScreen {
        id: rest

        anchors.fill: parent
        screenName: rootWindow.primaryScreen ? rootWindow.primaryScreen.name : ""
        shellMood: rootWindow.auraMood

        onAskTyped: text => ask.type(text)
        onAskRequested: text => ask.open(text)
    }

    // Les autres écrans : le fond seul
    Instantiator {
        model: rootWindow.secondaryScreens()

        delegate: BackgroundWindow {
            required property var modelData

            screenInfo: modelData
            transientParent: null
            screen: modelData
            LayerShell.Window.screen: rootWindow.layerScreen(modelData)
        }
    }

    // ============================================================
    // La ligne d'intention et la lumière d'Airi
    // ============================================================

    AskWindow {
        id: ask

        screenInfo: rootWindow.primaryScreen
        transientParent: null
        screen: rootWindow.primaryScreen
        LayerShell.Window.screen: rootWindow.layerScreen(rootWindow.primaryScreen)
        pleased: pleasedTimer.running
        failed: failedTimer.running

        // Au repos, l'écran ; au travail ou s'il n'y a rien à toucher, le bord
        onLeaveRequested: {
            if (ask.windowed || !rest.reachable) {
                edge.open()
            } else {
                TaskManager.focusRest(ask.screenName)
                rest.takeFocus()
            }
        }
    }

    // Au travail : l'heure en bas à droite, ce qui mérite d'être dit à gauche
    CornersWindow {
        id: corners

        screenInfo: rootWindow.primaryScreen
        line: ask
        offline: companion.offline
        transientParent: null
        screen: rootWindow.primaryScreen
        LayerShell.Window.screen: rootWindow.layerScreen(rootWindow.primaryScreen)
    }

    // Airi remarque l'appareil qu'on branche, le chargeur, le réseau…
    Companion {
        id: companion

        line: ask
        corner: corners
    }

    // Nashi Aura : Airi écoute pendant qu'on écrit dans la ligne, exécute
    // pendant qu'elle travaille ; une surface éphémère la fait s'effacer
    readonly property string auraMood: AiriRemote.thinking || NashiCore.working || executingTimer.running ? "executing"
        : ask.opened ? "listening"
        : ephemeral.shown || journalScreen.shown ? "activity"
        : "rest"

    Timer {
        id: executingTimer
        interval: 2400
    }

    // Airi se réjouit d'une action réussie, s'éteint un instant sur un échec
    Timer {
        id: pleasedTimer
        interval: 1400
    }

    Timer {
        id: failedTimer
        interval: 1400
    }

    // Nashi Core annonce chaque résultat : la réponse s'écrit au-dessus de
    // la ligne, et un réglage montre son contrôle éphémère
    Connections {
        target: NashiCore

        function onResponded(kind, ok, message) {
            executingTimer.restart()
            if (ok)
                pleasedTimer.restart()
            else
                failedTimer.restart()
            // Un réglage réussi montre son contrôle ; s'il vient du contrôle
            // déjà là, celui-ci reste simplement ouvert
            const control = ok ? NashiCore.controlFor(kind) : ""
            // Le journal se montre en entier : rien à dire au-dessus de la ligne
            if (ok && kind === "journal.show")
                return
            if (control === "")
                ask.say(message)
            else if (ephemeral.shown && ephemeral.handles(kind))
                ephemeral.keep()
            else
                ephemeral.show(control)
        }

        // Le résultat viendra plus tard (le Store cherche) : de quoi patienter
        function onWaiting(kind, message) {
            ask.say(message)
        }

        // « son », « bluetooth », « wifi »… : le contrôle demandé, au clavier
        function onControlRequested(name) {
            ephemeral.show(name, true)
        }
    }

    Connections {
        target: AiriRemote

        function onOpened() {
            pleasedTimer.restart()
        }
    }

    // Une notification s'écrit un instant au-dessus de la ligne, sauf en mode
    // calme ; au repos, l'écran la dit déjà sous l'heure. Le halo d'Airi reste
    // chaud tant qu'elle attend (AskBar)
    Connections {
        target: NotificationManager

        function onNotificationAdded(notification) {
            rest.notify()
            if (notification && !ThemeManager.doNotDisturb && (ask.windowed || notification.urgency === 2))
                ask.notify(notification)
        }
    }

    // Une frappe arrivée ailleurs (script KWin) continue dans la ligne
    Connections {
        target: TaskManager

        function onAskTyped(text) {
            ask.type(text)
        }
    }

    // ============================================================
    // Le bord du haut et le contrôle éphémère
    // ============================================================

    EdgeWindow {
        id: edge

        screenInfo: rootWindow.primaryScreen
        transientParent: null
        screen: rootWindow.primaryScreen
        LayerShell.Window.screen: rootWindow.layerScreen(rootWindow.primaryScreen)

        onAskRequested: text => ask.open(text)
    }

    EphemeralWindow {
        id: ephemeral

        transientParent: null
        screen: rootWindow.primaryScreen
        LayerShell.Window.screen: rootWindow.layerScreen(rootWindow.primaryScreen)

        onPasswordRequested: ssid => ask.password(ssid)
    }

    // Le journal de confiance (« qu'as-tu fait ? »)
    JournalWindow {
        id: journalScreen

        transientParent: null
        screen: rootWindow.primaryScreen
        LayerShell.Window.screen: rootWindow.layerScreen(rootWindow.primaryScreen)
    }

    Connections {
        target: Journal
        function onShown(from, to) { journalScreen.show(from, to) }
    }

    Connections {
        target: DisplayControl
        function onBrightnessIndicator(level) { ephemeral.show("lumière") }
    }

    Connections {
        target: AudioControl
        function onMicrophoneToggled(muted) { ephemeral.show("micro") }
    }

    // ============================================================
    // Raccourcis globaux
    // ============================================================

    Connections {
        target: Shortcuts

        // Meta : la ligne d'intention
        function onLauncherRequested() {
            ask.toggle()
        }

        function onClipboardRequested() {
            ask.open(qsTr("presse-papiers"))
        }

        // Touches de volume du clavier (composant KDE « kmix »)
        function onVolumeStepRequested(step) {
            // Monter le son le rétablit, comme sous Plasma
            if (step > 0 && AudioControl.muted)
                AudioControl.setMuted(false)
            AudioControl.setVolume(Math.max(0, Math.min(100, AudioControl.volume + step)))
            ephemeral.show("volume")
        }

        function onMuteToggleRequested() {
            AudioControl.toggleMute()
            ephemeral.show("volume")
        }
    }

    // ============================================================
    // Nashi Spatial et Nashi Core
    // ============================================================

    // Les contrôles de chaque surface visible, à la place des barres de
    // titre. Le modèle est un texte pour que les délégués ne soient pas
    // recréés à chaque changement de titre ou de géométrie
    readonly property string surfaceKeys: {
        if (!TaskManager.spatialEnabled)
            return ""
        const here = TaskManager.windows.filter(window => !!window.spatial
            && window.spatial !== "dormant" && !window.minimized && !window.fullScreen
            && Calme.inSpace(window))
        // En Focus, les autres surfaces de l'écran sont derrière
        const focused = here.filter(window => window.spatial === "focus").map(window => window.screen)
        return here.filter(window => window.spatial === "focus" || !focused.includes(window.screen))
            .map(window => window.internalId + "|" + window.screen).join(",")
    }

    Instantiator {
        model: rootWindow.surfaceKeys === "" ? [] : rootWindow.surfaceKeys.split(",")

        delegate: SurfaceControls {
            required property string modelData
            readonly property var output: Qt.application.screens.find(
                screen => screen.name === modelData.split("|")[1]) ?? rootWindow.primaryScreen

            surfaceId: modelData.split("|")[0]
            screenInfo: output
            transientParent: null
            screen: output
            LayerShell.Window.screen: rootWindow.layerScreen(output)
        }
    }

    // Un autre programme demande une action sensible à Nashi Core
    PermissionPrompt {
        transientParent: null
        screen: rootWindow.primaryScreen
        LayerShell.Window.screen: rootWindow.layerScreen(rootWindow.primaryScreen)
    }

    // Mode auto : l'heure change le thème sans action de l'utilisateur ;
    // le shell le reporte alors sur les applications
    Connections {
        target: ThemeManager

        function onDarkChanged() {
            if (ThemeManager.mode === "auto")
                ThemeManager.applyNashiThemeToApps()
        }
    }

    Component.onCompleted: {
        if (ThemeManager.mode === "auto")
            ThemeManager.applyNashiThemeToApps()
    }
}
