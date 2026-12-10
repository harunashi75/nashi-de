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

function releaseAsk() {
    const previous = beforeAsk

    if (previous && !previous.deleted && !previous.minimized
            && (previous.onAllDesktops
                || Array.from(previous.desktops).includes(workspace.currentDesktop)))
        workspace.activeWindow = previous
}

// Plus aucune fenêtre active (ou clic sur le fond) : la barre prend le
// clavier, pour écrire sans cliquer
function focusAskWhenIdle(window) {
    if (window && !window.desktopWindow)
        return

    const screen = workspace.activeScreen
    focusAsk(screen ? screen.name : "")
}

function runCommand(command) {
    if (command && command.action === "ask") {
        focusAsk(command.desktop || "")
        return
    }

    if (command && command.action === "askDone") {
        releaseAsk()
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

function syncWindows(excludedInternalId = "") {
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

        if (
            excludedInternalId !== "" &&
            internalId === excludedInternalId
        ) {
            continue
        }

        const isActive =
            activeInternalId !== "" &&
            internalId === activeInternalId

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
            height: window.frameGeometry.height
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

    window.minimizedChanged.connect(() => syncWindows())
    window.captionChanged.connect(() => syncWindows())
    window.desktopsChanged.connect(() => syncWindows())
    // Pas à chaque image d'un déplacement : seulement à la fin
    window.frameGeometryChanged.connect(() => {
        if (!window.move && !window.resize)
            syncWindows()
    })
    window.interactiveMoveResizeFinished.connect(() => syncWindows())
}

workspace.windowAdded.connect(function(window) {
    watchWindow(window)
    syncWindows()

    // La barre apparaît (démarrage du shell) sur un bureau vide
    if (window.dock)
        focusAskWhenIdle(workspace.activeWindow)
})

workspace.windowRemoved.connect(function(window) {
    syncWindows(
        String(window.internalId)
    )
})

workspace.windowActivated.connect(function(window) {
    if (window && window.normalWindow)
        beforeAsk = window

    syncWindows()
    focusAskWhenIdle(window)
})

const existingWindows = workspace.stackingOrder

for (const window of existingWindows) {
    watchWindow(window)
}

syncWindows()
if (workspace.activeWindow && workspace.activeWindow.normalWindow)
    beforeAsk = workspace.activeWindow

focusAskWhenIdle(workspace.activeWindow)
pollCommands()
