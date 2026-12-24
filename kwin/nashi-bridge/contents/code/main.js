// Pont vers le shell Nashi. Seul KWin a le droit d'appeler cette
// interface (vérifié côté Nashi). Format des messages :
// src/services/windowbridgelogic.h
const service = "org.nashi.Desktop"
const path = "/KWinBridge"
const iface = "org.nashi.KWinBridge"

function findWindow(internalId) {
    const windows = workspace.stackingOrder

    for (const window of windows) {
        if (String(window.internalId) === internalId)
            return window
    }

    return null
}

function minimizeWindow(internalId) {
    const window = findWindow(internalId)

    if (!window)
        return

    if (!window.minimizable)
        return

    window.minimized = true
}

function restoreWindow(internalId) {
    const window = findWindow(internalId)

    if (!window)
        return

    if (window.minimized)
        window.minimized = false

    const desktops = Array.from(window.desktops)

    if (desktops.length && !desktops.includes(workspace.currentDesktop))
        workspace.currentDesktop = desktops[0]

    workspace.activeWindow = window
}

function closeWindow(internalId) {
    const window = findWindow(internalId)

    if (!window)
        return

    if (!window.closeable)
        return

    window.closeWindow()
}

// Nashi Spatial
function placeWindow(command) {
    const window = findWindow(command.window)

    if (!window || window.fullScreen || !window.moveable || !window.resizeable)
        return

    // Une fenêtre maximisée garde sa géométrie tant qu'elle l'est
    window.setMaximize(false, false)
    window.tile = null
    window.frameGeometry = {
        x: command.x,
        y: command.y,
        width: command.width,
        height: command.height
    }
}

// Spatial retire la barre de titre, et la rend quand la fenêtre le quitte
function setNoBorder(internalId, noBorder) {
    const window = findWindow(internalId)

    if (window)
        window.noBorder = noBorder
}

// La barre « Demande » : le seul « dock » du shell Nashi
function askBar(screenName) {
    const bars = workspace.stackingOrder.filter(window => window.dock
        && !window.deleted
        && String(window.resourceClass).toLowerCase().includes("nashi"))

    return bars.find(window => window.output && window.output.name === screenName)
        || bars[0] || null
}

// Fenêtre à qui rendre le clavier quand la demande est finie
let beforeAsk = null

function focusAsk(screenName) {
    const bar = askBar(screenName)

    if (!bar)
        return

    workspace.activeWindow = bar
}

// Sur le bureau courant, ni réduite ni en train de se fermer (KWin garde
// celle-ci dans la pile le temps de l'animation)
function inSight(window) {
    return !window.deleted && !window.minimized && (window.onAllDesktops
        || Array.from(window.desktops).includes(workspace.currentDesktop))
}

function releaseAsk() {
    const previous = beforeAsk

    if (previous && inSight(previous))
        workspace.activeWindow = previous
}

// KWin active la ligne dès qu'elle apparaît. Si le shell revient d'une panne,
// ou qu'un écran est branché, la fenêtre où l'on écrivait garde le clavier
function keepKeyboard() {
    const active = workspace.activeWindow

    if (active && active.dock
            && String(active.resourceClass).toLowerCase().includes("nashi"))
        releaseAsk()
}

// Tab depuis la ligne : l'écran de repos garde le clavier, jusqu'à ce
// qu'une autre fenêtre (ou la ligne) le prenne
let restAsked = false

function focusRest(screenName) {
    const desk = workspace.windowList().find(window => window.desktopWindow
        && (screenName === "" || (window.output && window.output.name === screenName)))

    if (!desk)
        return

    restAsked = true
    workspace.activeWindow = desk
}

// Plus aucune fenêtre active (ou clic sur le fond) : la barre prend le
// clavier, pour écrire sans cliquer
function focusAskWhenIdle(window) {
    if (window && !window.desktopWindow) {
        restAsked = false
        return
    }
    if (restAsked)
        return

    const screen = workspace.activeScreen
    focusAsk(screen ? screen.name : "")
}

function runCommand(command) {
    if (command && command.action === "ask") {
        focusAsk(command.desktop || "")
        return
    }

    if (command && command.action === "rest") {
        focusRest(command.desktop || "")
        return
    }

    if (command && command.action === "askDone") {
        releaseAsk()
        return
    }

    if (command && command.action === "sync") {
        syncWindows()
        return
    }

    if (
        !command
        || typeof command.action !== "string"
        || typeof command.window !== "string"
    ) {
        return
    }

    switch (command.action) {
    case "minimize":
        minimizeWindow(command.window)
        break
    case "restore":
        restoreWindow(command.window)
        break
    case "close":
        closeWindow(command.window)
        break
    case "maximize": {
        const window = findWindow(command.window)

        if (window && window.maximizable)
            window.setMaximize(true, true)
        break
    }
    case "bare":
    case "release":
        setNoBorder(command.window, command.action === "bare")
        break
    case "place":
        placeWindow(command)
        break
    case "move": {
        const window = findWindow(command.window)
        const desktop = Array.from(workspace.desktops).find(d => d.id === command.desktop)

        if (window && desktop)
            window.desktops = [desktop]
        break
    }
    default:
        print("Nashi Bridge: action inconnue", command.action)
    }
}

function runCommands(json) {
    let commands

    try {
        commands = JSON.parse(json)
    } catch (error) {
        print("Nashi Bridge: commandes illisibles:", error)
        return
    }

    if (!Array.isArray(commands))
        return

    for (const command of commands)
        runCommand(command)
}

// Un script KWin ne peut pas recevoir d'appels D-Bus : il demande les
// commandes à Nashi, qui garde la réponse jusqu'à ce qu'il y en ait
// (ou répond [] au bout de 20 s), puis redemande aussitôt. Si Nashi
// disparaît, l'appel échoue et la boucle s'arrête d'elle-même (Nashi
// recharge le script à son démarrage).
function pollCommands() {
    callDBus(
        service,
        path,
        iface,
        "pollCommands",

        function(json) {
            if (typeof json !== "string")
                return

            try {
                runCommands(json)
            } catch (error) {
                print("Nashi Bridge: échec d'une commande:", error)
            }

            pollCommands()
        }
    )
}

function isUsableWindow(window) {
    // « deleted » : fermée, mais encore là le temps de son animation
    if (!window || window.deleted)
        return false

    if (!window.normalWindow)
        return false

    if (window.skipTaskbar)
        return false

    const desktopFileName =
        window.desktopFileName || ""

    const resourceClass =
        window.resourceClass || ""

    const caption =
        window.caption || ""

    if (
        desktopFileName === "" &&
        resourceClass === "" &&
        caption === ""
    ) {
        return false
    }

    return true
}

// Un titre qui défile, une fenêtre qui s'ouvre et prend le focus : les
// changements rapprochés partent en un seul envoi, au plus un toutes les 40 ms
const syncTimer = new QTimer()
syncTimer.singleShot = true
syncTimer.interval = 40
syncTimer.timeout.connect(() => syncWindows())

function scheduleSync() {
    // Sans le relancer : un titre qui change sans cesse le repousserait toujours
    if (!syncTimer.active)
        syncTimer.start()
}

function syncWindows() {
    const windows = workspace.stackingOrder

    let activeInternalId = ""

    for (let i = windows.length - 1; i >= 0; --i) {
        const window = windows[i]

        if (!isUsableWindow(window))
            continue

        if (!window.active)
            continue

        activeInternalId =
            String(window.internalId)

        break
    }
    
    const snapshot = []

    for (const window of windows) {
        if (!isUsableWindow(window))
            continue

        const internalId =
            String(window.internalId)

        const isActive =
            activeInternalId !== "" &&
            internalId === activeInternalId

        const area = workspace.clientArea(KWin.MaximizeArea, window)
        const frame = window.frameGeometry
        const client = window.clientGeometry
        const minimum = window.minSize

        snapshot.push({
            internalId: internalId,
            desktopFileName:
                window.desktopFileName || "",
            resourceClass:
                window.resourceClass || "",
            title:
                window.caption || "",
            pid:
                String(window.pid),
            active:
                isActive,
            minimized:
                window.minimized,
            desktops: Array.from(window.desktops, desktop => desktop.id),
            // Géométrie : pour le dock qui évite les fenêtres
            x: window.frameGeometry.x,
            y: window.frameGeometry.y,
            width: window.frameGeometry.width,
            height: window.frameGeometry.height,
            // Nashi Spatial
            screen: window.output ? window.output.name : "",
            areaX: Math.round(area.x),
            areaY: Math.round(area.y),
            areaWidth: Math.round(area.width),
            areaHeight: Math.round(area.height),
            // Taille minimale, décoration comprise
            minWidth: Math.ceil(minimum.width + frame.width - client.width),
            minHeight: Math.ceil(minimum.height + frame.height - client.height),
            // En plein écran, KWin la dit fixe : elle garde sa surface
            tileable: !window.transient && (window.fullScreen
                || (window.moveable && window.resizeable)),
            fullScreen: window.fullScreen,
            noBorder: window.noBorder,
            // Agrandie dans les deux sens : les barres s'effacent
            maximized: window.maximizeMode === 3
        })
    }

    callDBus(
        service,
        path,
        iface,
        "pushWindows",
        JSON.stringify(snapshot)
    )
}

function watchWindow(window) {
    if (!window)
        return

    window.minimizedChanged.connect(() => scheduleSync())
    window.captionChanged.connect(() => scheduleSync())
    window.desktopsChanged.connect(() => scheduleSync())
    // Pas à chaque image d'un déplacement : seulement à la fin
    window.frameGeometryChanged.connect(() => {
        if (!window.move && !window.resize)
            scheduleSync()
    })
    window.interactiveMoveResizeFinished.connect(() => scheduleSync())
    window.fullScreenChanged.connect(() => scheduleSync())
    window.maximizedChanged.connect(() => scheduleSync())
}

workspace.windowAdded.connect(function(window) {
    watchWindow(window)
    scheduleSync()

    // La barre apparaît (démarrage du shell) : sur un bureau vide, elle prend
    // le clavier
    if (window.dock) {
        keepKeyboard()
        focusAskWhenIdle(workspace.activeWindow)
    }
})

workspace.windowRemoved.connect(function(window) {
    if (window === beforeAsk)
        beforeAsk = null

    scheduleSync()
})

workspace.windowActivated.connect(function(window) {
    if (window && window.normalWindow)
        beforeAsk = window

    scheduleSync()
    focusAskWhenIdle(window)
})

const existingWindows = workspace.stackingOrder

for (const window of existingWindows) {
    watchWindow(window)
}

syncWindows()
// La fenêtre active, sinon la plus haute encore visible (retour d'une panne)
for (const window of existingWindows) {
    if (window.normalWindow && inSight(window))
        beforeAsk = window
}
if (workspace.activeWindow && workspace.activeWindow.normalWindow)
    beforeAsk = workspace.activeWindow

keepKeyboard()
focusAskWhenIdle(workspace.activeWindow)
pollCommands()
