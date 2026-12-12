import QtQuick
import QtQuick.Window

import org.kde.layershell 1.0 as LayerShell

import NashiUI
import NashiKit

Window {
    id: rootWindow

    // Écran principal choisi dans Réglages › Affichage (sinon le premier).
    // main.cpp recrée l'interface quand il change ou quand un écran
    // apparaît ou disparaît.
    readonly property var primaryScreen:
        screenNamed(ScreenOrder.primaryName) ?? Qt.application.screens[0] ?? null

    // Écran où s'ouvrent les panneaux passagers : celui de la barre ou du
    // dock cliqué, ou l'écran actif pour un raccourci clavier
    property var panelScreen: primaryScreen

    // Le dock de l'écran des panneaux reste sorti pendant ces panneaux
    readonly property bool dockHeld: statusPanel.page === "dock" || windowPicker.visible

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

    function isPanelScreen(screen) {
        return panelScreen !== null && screen !== null && panelScreen.name === screen.name
    }

    // Déplace les panneaux sur screen (fermés d'abord : une surface
    // layer-shell ne change pas d'écran une fois ouverte)
    function useScreen(screen) {
        if (!screen || isPanelScreen(screen))
            return
        closeTransientSurfaces()
        popups.dismissToast()
        windowPicker.close()
        panelScreen = screen
    }

    // Écran actif selon KWin : là où s'ouvrent les panneaux appelés au
    // clavier
    function activeScreen() {
        return screenNamed(ScreenOrder.activeName()) ?? primaryScreen
    }

    screen: primaryScreen
    LayerShell.Window.screen: layerScreen(primaryScreen)
    width: screen ? screen.width : 800
    height: screen ? screen.height : 600
    visible: true
    title: "Nashi Desktop"
    color: "transparent"

    flags: Qt.Window | Qt.FramelessWindowHint

    // Fond d'écran : surface layer-shell plein écran sur la couche
    // "Background" (sous toutes les fenêtres). L'exclusion zone à -1
    // lui fait ignorer les zones réservées par le panneau et le dock.
    // « desktop » : KWin lui donne le clavier quand aucune fenêtre n'est
    // active, pour écrire directement dans la barre « Demande »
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

    // Fond du bureau (couleurs : Theme, voir Theme.qml)
    DesktopBackground {
        anchors.fill: parent
    }

    // Clic droit sur le bureau : menu rapide
    MouseArea {
        anchors.fill: parent

        acceptedButtons: Qt.RightButton

        onPressed: mouse => rootWindow.openDesktopMenu(mouse.x, mouse.y, rootWindow.primaryScreen)
    }

    // ============================================================
    // Widgets du bureau (couche Background, sous les fenêtres)
    // ============================================================

    // Accueil (maquette Nashi Vision). L'heure et les cartes sont masquées
    // par « Interface calme » (Réglages > Accessibilité), pas la barre.
    HomeView {
        anchors.fill: parent
        showContent: ThemeManager.desktopClock && !Theme.calmInterface
        showBar: ThemeManager.bottomStyle === "bar"
        typeToAsk: ThemeManager.bottomStyle === "bar"

        bottomOffset: rootWindow.askOffset

        onAskRequested: text => rootWindow.openLauncher(text, rootWindow.primaryScreen)
        onAskTyped: text => rootWindow.typeAhead(text, rootWindow.primaryScreen)
        onNotificationsRequested: rootWindow.openNotificationsPanel(rootWindow.primaryScreen)
    }

    // ============================================================
    // Nashi Shell : surfaces layer-shell séparées
    // ============================================================

    // Barre « Demande » (accueil et lanceur) : en bas de l'écran, ou
    // au-dessus du dock quand il reste affiché
    readonly property int askOffset:
        mainDock.mode === "autohide" || mainDock.mode === "hidden" ? 28 : mainDock.reservedZone + 8

    // Ferme les panneaux passagers (avant d'en ouvrir un autre)
    function closeTransientSurfaces() {
        desktopMenu.close()
        trayPopup.closeTray()
        statusPanel.close()
        popups.closeAll()
        launcherWindow.close()
        closeAskBars()
    }

    // Déclencheurs de la barre du haut : un seul panneau à la fois.
    // screen : écran de la barre cliquée (principal par défaut).
    function toggleStatusPanel(page, screen) {
        useScreen(screen ?? primaryScreen)
        desktopMenu.close()
        trayPopup.closeTray()
        popups.closeAll()
        popups.dismissToast()
        launcherWindow.close()
        closeAskBars()
        statusPanel.toggle(page)
    }

    function openNotificationsPanel(screen) {
        useScreen(screen ?? primaryScreen)
        trayPopup.closeTray()
        statusPanel.close()
        launcherWindow.close()
        closeAskBars()
        popups.toggleNotifications()
    }

    function toggleLauncher(screen) {
        useScreen(screen ?? primaryScreen)
        trayPopup.closeTray()
        statusPanel.close()
        popups.closeAll()
        if (ThemeManager.bottomStyle === "bar")
            askBarFor(panelScreen)?.toggle()
        else
            launcherWindow.toggle()
    }

    // Frappe arrivée sur le fond d'écran (le clavier est d'ordinaire
    // directement dans la barre)
    function typeAhead(text, screen) {
        useScreen(screen ?? primaryScreen)
        askBarFor(panelScreen)?.type(text)
    }

    // Depuis la barre de l'accueil, avec une suggestion déjà écrite
    function openLauncher(text, screen) {
        useScreen(screen ?? primaryScreen)
        trayPopup.closeTray()
        statusPanel.close()
        popups.closeAll()
        if (ThemeManager.bottomStyle === "bar")
            askBarFor(panelScreen)?.open(text)
        else
            launcherWindow.open()
    }

    function toggleTrayOverflow(screen) {
        useScreen(screen ?? primaryScreen)
        trayPopup.toggleItems()
    }

    function openDesktopMenu(x, y, screen) {
        useScreen(screen ?? primaryScreen)
        closeTransientSurfaces()
        desktopMenu.openAt(x, y)
    }

    function openDockMenu(app, screen) {
        useScreen(screen ?? primaryScreen)
        closeTransientSurfaces()
        statusPanel.openDockMenu(app)
    }

    function openWindowPicker(windows, appName, appIcon, desktopId, screen) {
        useScreen(screen ?? primaryScreen)
        windowPicker.open(windows, appName, appIcon, desktopId)
    }

    // Écrans secondaires : fond, barre et dock (ScreenDesktop.qml).
    // Les fenêtres placées sur un écran précis n'ont pas de parent
    // transitoire : Qt leur imposerait l'écran de celle-ci.
    Instantiator {
        model: rootWindow.secondaryScreens()

        delegate: ScreenDesktop {
            required property var modelData

            desktop: rootWindow
            screenInfo: modelData
        }
    }

    // Haut : barre en pilule (bureaux, date et heure, notifications,
    // paramètres rapides)
    TopWindow {
        id: topBar

        shell: rootWindow
        transientParent: null
        screen: rootWindow.primaryScreen
        LayerShell.Window.screen: rootWindow.layerScreen(rootWindow.primaryScreen)

        onOpenPanel: page => toggleStatusPanel(page)
        onOpenNotifications: openNotificationsPanel()
        onShowTrayOverflow: toggleTrayOverflow()
    }

    TrayPopupWindow {
        id: trayPopup
        transientParent: null
        screen: rootWindow.panelScreen
        LayerShell.Window.screen: rootWindow.layerScreen(rootWindow.panelScreen)
        topOffset: topBar.barBottom + 14
        overflowItems: topBar.trayOverflow
        suppressed: statusPanel.page === "quick"
        onOpened: {
            statusPanel.close()
            popups.closeAll()
            popups.dismissToast()
            launcherWindow.close()
        }
    }

    // Notifications : sous la barre, à droite
    PopupsWindow {
        id: popups
        transientParent: null
        screen: rootWindow.panelScreen
        LayerShell.Window.screen: rootWindow.layerScreen(rootWindow.panelScreen)

        topOffset: topBar.barBottom + 14
        rightOffset: topBar.sideGap
        toast: toastWindow
        airi: airiBubble
    }

    AiriBubbleWindow {
        id: airiBubble

        screenInfo: rootWindow.panelScreen
        screen: rootWindow.panelScreen
        LayerShell.Window.screen: rootWindow.layerScreen(rootWindow.panelScreen)
        robotShown: airiWindow.visible && rootWindow.panelScreen === rootWindow.primaryScreen
        robotX: airiWindow.robotX
        robotSize: airiWindow.robotSize
        robotMargin: airiWindow.baseMargin

        onCenterRequested: rootWindow.openNotificationsPanel(rootWindow.panelScreen)
    }

    // Les réglages qu'Airi propose quand on clique sur elle
    function airiMenu() {
        if (airiBubble.message?.type === "menu") {
            airiBubble.close()
            return
        }
        const choices = [{ label: qsTr("Écrire…"), run: () => askWithAiri("") }]
        if (NetworkControl && NetworkControl.wifiAvailable)
            choices.push({ label: qsTr("Wi-Fi"), run: () => askWithAiri("wifi") })
        if (BluetoothControl.bluetoothAvailable)
            choices.push({ label: qsTr("Bluetooth"), run: () => askWithAiri("bluetooth") })
        choices.push({ label: qsTr("Apparence"), run: () => askWithAiri(qsTr("apparence")) })
        choices.push({ label: qsTr("Son"), run: () => askWithAiri(qsTr("son")) })
        airiBubble.ask(airiCompanion.greeting(), choices)
    }

    // La barre « Demande » avec la demande déjà écrite
    function askWithAiri(text) {
        openLauncher(text, rootWindow.primaryScreen)
    }

    AiriCompanion {
        id: airiCompanion

        bubble: airiBubble
        busy: statusPanel.open || trayPopup.visible || TaskManager.windows.some(
            window => window.fullScreen && !window.minimized)
        onAskRequested: text => rootWindow.askWithAiri(text)
    }

    ToastWindow {
        id: toastWindow
        transientParent: null
        screen: rootWindow.panelScreen
        LayerShell.Window.screen: rootWindow.layerScreen(rootWindow.panelScreen)
    }

    Connections {
        target: NotificationManager

        // Pas de bulle si « Ne pas déranger » ou si « Paramètres
        // rapides » occupe déjà sa place : la notification reste dans
        // le centre (pastille sur la cloche)
        function onNotificationAdded(notification) {
            if (!ThemeManager.doNotDisturb && ThemeManager.notificationBanners
                && !statusPanel.open && !trayPopup.visible)
                popups.showNotification(notification)
        }
    }

    // Mode auto : l'heure change le thème sans action de l'utilisateur ;
    // le shell le reporte alors sur les applications KDE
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

    Connections {
        target: ThemeManager

        function onDoNotDisturbChanged() {
            if (ThemeManager.doNotDisturb)
                popups.dismissToast()
        }

        function onNotificationBannersChanged() {
            if (!ThemeManager.notificationBanners)
                popups.dismissToast()
        }
    }

    // Nashi Spatial : les contrôles de chaque surface visible, à la place
    // des barres de titre. Le modèle est un texte pour que les délégués ne
    // soient pas recréés à chaque changement de titre ou de géométrie
    readonly property string surfaceKeys: {
        if (!TaskManager.spatialEnabled)
            return ""
        const desktop = WorkspaceControl.desktopIds[WorkspaceControl.currentIndex]
        const here = TaskManager.windows.filter(window => !!window.spatial
            && window.spatial !== "dormant" && !window.minimized && !window.fullScreen
            && (!desktop || window.desktops.length === 0 || window.desktops.includes(desktop)))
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

    // La barre « Demande », sur chaque écran qui a la barre du haut
    Instantiator {
        id: askBars

        model: ThemeManager.bottomStyle !== "bar" ? []
            : ThemeManager.allScreens
                ? [rootWindow.primaryScreen].concat(rootWindow.secondaryScreens())
                : [rootWindow.primaryScreen]

        delegate: AskWindow {
            required property var modelData

            screenInfo: modelData
            transientParent: null
            screen: modelData
            LayerShell.Window.screen: rootWindow.layerScreen(modelData)
            bottomOffset: rootWindow.askOffset

            onPulseRequested: rootWindow.toggleStatusPanel("quick", modelData)
            onAiriTrick: name => rootWindow.airiTrick(name)
        }
    }

    // « /danse » et les autres tours. Le hasard se joue dans la bulle
    function airiTrick(name) {
        if (name === "coin") {
            airiWindow.perform("spin")
            airiBubble.say(Math.random() < 0.5 ? qsTr("Pile !") : qsTr("Face !"), "")
        } else if (name === "dice") {
            airiWindow.perform("jump")
            airiBubble.say(qsTr("Le dé dit… %1 !").arg(1 + Math.floor(Math.random() * 6)), "")
        } else {
            airiWindow.perform(name)
        }
    }

    // Airi, à droite de la barre de l'écran principal
    AiriWindow {
        id: airiWindow

        // (count : l'Instantiator crée les barres après coup)
        readonly property var askWindow: askBars.count >= 0 ? rootWindow.askBarFor(rootWindow.primaryScreen) : null

        // Pas de barre (dock) : pas de robot
        visible: askWindow !== null && shown
        screenInfo: rootWindow.primaryScreen
        bar: askWindow ?? stubBar
        transientParent: null
        screen: rootWindow.primaryScreen
        LayerShell.Window.screen: rootWindow.layerScreen(rootWindow.primaryScreen)
        bottomOffset: rootWindow.askOffset
        overlaid: statusPanel.open
        pleased: pleasedTimer.running
        failed: failedTimer.running

        onClicked: {
            pleasedTimer.restart()
            rootWindow.airiMenu()
        }
        onPetted: pleasedTimer.restart()

        // Remplace la barre quand il n'y en a pas
        QtObject {
            id: stubBar

            readonly property bool windowed: false
            readonly property bool opened: false
            readonly property bool searching: false
            readonly property real reveal: 0
            readonly property real barWidth: 0
        }
    }

    // Airi se réjouit d'une action réussie ou d'une notification
    Timer {
        id: pleasedTimer

        interval: 1800
    }

    Timer {
        id: failedTimer

        interval: 1800
    }

    // Nashi Core annonce chaque résultat à Airi
    Connections {
        target: NashiCore

        function onResponded(kind, ok, message) {
            if (ok)
                pleasedTimer.restart()
            else
                failedTimer.restart()
        }
    }

    Connections {
        target: AiriRemote

        function onOpened() {
            pleasedTimer.restart()
        }
    }

    Connections {
        target: NotificationManager

        function onNotificationAdded() {
            pleasedTimer.restart()
        }
    }

    Connections {
        target: TaskManager

        function onAskTyped(text) {
            if (ThemeManager.bottomStyle === "bar")
                rootWindow.typeAhead(text, rootWindow.activeScreen())
        }
    }

    // La barre de cet écran, sinon celle de l'écran principal
    function askBarFor(screen) {
        for (let i = 0; i < askBars.count; ++i) {
            if (askBars.objectAt(i).screenInfo === screen)
                return askBars.objectAt(i)
        }
        return askBars.objectAt(0)
    }

    function closeAskBars() {
        for (let i = 0; i < askBars.count; ++i)
            askBars.objectAt(i).close()
    }

    // Lanceur : au-dessus du dock (maquette : bottom 90px)
    LauncherWindow {
        id: launcherWindow
        transientParent: null
        screen: rootWindow.panelScreen
        LayerShell.Window.screen: rootWindow.layerScreen(rootWindow.panelScreen)

        bottomOffset: rootWindow.askOffset
    }

    // Raccourci global (KWin) : ouvre / ferme le lanceur
    Connections {
        target: Shortcuts

        function onClipboardRequested() {
            rootWindow.toggleStatusPanel("clipboard", rootWindow.activeScreen())
        }

        function onBottomStyleToggleRequested() {
            rootWindow.closeTransientSurfaces()
            ThemeManager.bottomStyle = ThemeManager.bottomStyle === "bar" ? "dock" : "bar"
        }

        function onTopStyleToggleRequested() {
            rootWindow.closeTransientSurfaces()
            ThemeManager.topStyle = ThemeManager.topStyle === "vision" ? "classic" : "vision"
        }

        function onSpaceRequested(index) {
            WorkspaceControl.activate(index)
        }

        function onPulseRequested() {
            rootWindow.toggleStatusPanel("quick", rootWindow.activeScreen())
        }

        function onLauncherRequested() {
            rootWindow.toggleLauncher(rootWindow.activeScreen())
        }

        // Touches de volume du clavier (composant KDE « kmix »)
        function onVolumeStepRequested(step) {
            // Monter le son le rétablit, comme sous Plasma
            if (step > 0 && AudioControl.muted)
                AudioControl.setMuted(false)

            AudioControl.setVolume(
                Math.max(0, Math.min(100, AudioControl.volume + step))
            )
            hardwareOsd.show("volume")
        }

        function onMuteToggleRequested() {
            AudioControl.toggleMute()
            hardwareOsd.show("volume")
        }
    }

    Connections {
        target: DisplayControl
        function onBrightnessIndicator(level) { hardwareOsd.show("brightness", level) }
    }

    Connections {
        target: AudioControl
        function onMicrophoneToggled(muted) { hardwareOsd.show("microphone", muted ? 0 : 1) }
    }

    HardwareOsdWindow {
        id: hardwareOsd
        transientParent: null
        screen: rootWindow.primaryScreen
        LayerShell.Window.screen: rootWindow.layerScreen(rootWindow.primaryScreen)

        // Au-dessus de la barre de l'accueil quand il n'y a pas de dock
        bottomOffset: ThemeManager.bottomStyle === "bar"
            ? rootWindow.askOffset + 72 : mainDock.reservedZone
    }

    // Menu du clic droit sur le bureau
    DesktopMenuWindow {
        id: desktopMenu
        transientParent: null
        screen: rootWindow.panelScreen
        LayerShell.Window.screen: rootWindow.layerScreen(rootWindow.panelScreen)

        onRefreshRequested: AppListModel.loadApplications()
    }

    PickerWindow {
        id: windowPicker
        transientParent: null
        screen: rootWindow.panelScreen
        LayerShell.Window.screen: rootWindow.layerScreen(rootWindow.panelScreen)
    }

    // Un autre programme demande une action sensible à Nashi Core
    PermissionPrompt {
        transientParent: null
        screen: rootWindow.panelScreen
        LayerShell.Window.screen: rootWindow.layerScreen(rootWindow.panelScreen)
    }

    // Paramètres rapides (bouton d'état de la barre du haut)
    StatusPanelWindow {
        id: statusPanel
        transientParent: null
        screen: rootWindow.panelScreen
        LayerShell.Window.screen: rootWindow.layerScreen(rootWindow.panelScreen)

        topOffset: topBar.barBottom + 14

        bottomOffset: mainDock.reservedZone + 8

        onNotificationsRequested: rootWindow.openNotificationsPanel(rootWindow.panelScreen)
    }

    // Dock : ◉ (lanceur), apps épinglées, Paramètres
    DockWindow {
        id: mainDock

        shell: rootWindow
        transientParent: null
        screen: rootWindow.primaryScreen
        LayerShell.Window.screen: rootWindow.layerScreen(rootWindow.primaryScreen)
        holdOpen: rootWindow.dockHeld && rootWindow.isPanelScreen(rootWindow.primaryScreen)

        onToggleLauncher: rootWindow.toggleLauncher()

        onContextRequested: app => rootWindow.openDockMenu(app)

        onWindowPickerRequested: (windows, appName, appIcon, desktopId) =>
            rootWindow.openWindowPicker(windows, appName, appIcon, desktopId)
    }
}
