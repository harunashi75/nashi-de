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

// Une fenêtre neuve reste invisible jusqu'à ce que Spatial l'ait mise à sa
// place : sinon elle apparaît au centre, puis saute. Jamais plus longtemps
// que RevealAfter, si l'application tarde ou refuse la taille.
const RevealAfter = 400
// LibreOffice montre une fenêtre sans titre un dixième de seconde avant celle
// du document : la compter ferait bouger les autres pour rien
const UnnamedFor = 1000
let spatialOn = false
// Identifiant -> { opacity, unnamed, target, timer }
const newcomers = new Map()

function isUnnamed(window) {
    return window.caption === "soffice.bin"
}

function isWithheld(window) {
    const newcomer = newcomers.get(String(window.internalId))
    return newcomer !== undefined && newcomer.unnamed
}

function reveal(window) {
    const id = String(window.internalId)
    const newcomer = newcomers.get(id)

    if (!newcomer)
        return

    newcomer.timer.stop()
    newcomers.delete(id)
    window.opacity = newcomer.opacity
    if (newcomer.unnamed)
        scheduleSync()
}

function hideNewcomer(window) {
    if (!spatialOn || !window.normalWindow || window.transient || window.fullScreen || window.minimized)
        return

    const unnamed = isUnnamed(window)
    if (!unnamed && (!isUsableWindow(window) || !window.moveable || !window.resizeable
            || window.desktops.length !== 1))
        return

    const timer = new QTimer()
    timer.singleShot = true
    timer.interval = unnamed ? UnnamedFor : RevealAfter
    timer.timeout.connect(() => reveal(window))
    newcomers.set(String(window.internalId),
        { opacity: window.opacity, unnamed: unnamed, target: null, timer: timer })
    window.opacity = 0
    timer.start()

    window.captionChanged.connect(() => {
        const newcomer = newcomers.get(String(window.internalId))
        if (!newcomer || !newcomer.unnamed || isUnnamed(window))
            return
        newcomer.unnamed = false
        newcomer.timer.interval = RevealAfter
        newcomer.timer.start()
        scheduleSync()
    })
    window.frameGeometryChanged.connect(() => revealInPlace(window))
    window.fullScreenChanged.connect(() => reveal(window))
}

function revealInPlace(window) {
    const newcomer = newcomers.get(String(window.internalId))
    if (!newcomer || !newcomer.target)
        return

    const frame = window.frameGeometry
    const target = newcomer.target
    const arrived = ["x", "y", "width", "height"].every(side => Math.abs(frame[side] - target[side]) <= 2)
    if (!arrived)
        return

    // Au tour suivant : nashi-morph voit d'abord qu'elle est invisible, et ne
    // la fait pas glisser
    newcomer.timer.interval = 1
    newcomer.timer.start()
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

    const newcomer = newcomers.get(command.window)
    if (newcomer) {
        newcomer.target = { x: command.x, y: command.y, width: command.width, height: command.height }
        revealInPlace(window)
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

// Les espaces, à la volée : il n'y a jamais d'espace vide, sauf celui où
// l'on est. Aller après le dernier en ouvre un ; le quitter vide l'efface.
// Seulement dans la session Nashi : ailleurs, les bureaux sont à Plasma
let ownSpaces = false

function occupants(desktop) {
    return workspace.windowList().filter(window => !window.deleted && !window.specialWindow
        && !window.onAllDesktops && Array.from(window.desktops).includes(desktop))
}

function sweepSpaces() {
    if (!ownSpaces)
        return

    for (const desktop of Array.from(workspace.desktops)) {
        if (desktop !== workspace.currentDesktop && occupants(desktop).length === 0)
            workspace.removeDesktop(desktop)
    }
}

// Après le glissement d'un espace à l'autre, pas pendant
const sweepTimer = new QTimer()
sweepTimer.singleShot = true
sweepTimer.interval = 400
sweepTimer.timeout.connect(() => sweepSpaces())

// Le nom d'origine de KWin, en anglais : Nashi montre « Espace N »
function newSpace() {
    const count = workspace.desktops.length
    workspace.createDesktop(count, "Desktop " + (count + 1))
    return workspace.desktops.length > count ? workspace.desktops[count] : null
}

function enterSpace(desktop, window) {
    workspace.currentDesktop = desktop

    if (window) {
        workspace.activeWindow = window
        return
    }

    // La ligne est de tous les espaces : si elle avait le clavier, KWin le
    // lui laisse. La fenêtre du dessus le reprend ; sans fenêtre, la ligne
    const active = workspace.activeWindow
    if (active && active.normalWindow && inSight(active))
        return
    const top = Array.from(workspace.stackingOrder).reverse()
        .find(other => isUsableWindow(other) && inSight(other))
    if (top)
        workspace.activeWindow = top
    else
        focusAskWhenIdle(null)
}

// Une fenêtre part avec ses dialogues
function carryWindow(window, desktop) {
    for (const other of workspace.windowList()) {
        if (other === window || (other.transient && other.transientFor === window))
            other.desktops = [desktop]
    }
    if (window.minimized)
        window.minimized = false
    enterSpace(desktop, window)
}

function stepSpace(step, carry) {
    const desktops = Array.from(workspace.desktops)
    const here = workspace.currentDesktop
    const to = desktops.indexOf(here) + step
    let window = null

    if (to < 0)
        return

    if (carry) {
        window = workspace.activeWindow
        // La ligne a le clavier : la fenêtre d'avant
        if (!window || !window.normalWindow)
            window = beforeAsk && inSight(beforeAsk) ? beforeAsk : null
        while (window && window.transientFor)
            window = window.transientFor
        if (!window || window.onAllDesktops)
            return
    }

    let desktop = desktops[to]
    if (!desktop) {
        // Rien à laisser derrière soi : on est déjà dans le dernier espace
        const staying = occupants(here).filter(other => !carry
            || (other !== window && other.transientFor !== window))
        if (!ownSpaces || staying.length === 0)
            return
        desktop = newSpace()
        if (!desktop)
            return
    }

    if (carry)
        carryWindow(window, desktop)
    else
        enterSpace(desktop, null)
}

// Le point d'une fenêtre, glissé vers un autre espace ; sans espace, vers un
// nouveau
function sendToSpace(internalId, desktopId) {
    const window = findWindow(internalId)
    if (!window)
        return

    let desktop = null
    if (desktopId) {
        desktop = Array.from(workspace.desktops).find(d => d.id === desktopId)
    } else if (ownSpaces) {
        // Seule dans le dernier espace : elle y est déjà
        const last = workspace.desktops[workspace.desktops.length - 1]
        const alone = occupants(last).every(other => other === window || other.transientFor === window)
        desktop = alone && Array.from(window.desktops).includes(last) ? last : newSpace()
    }
    if (desktop)
        carryWindow(window, desktop)
}

// Début de session : un seul espace, sans nom. Après une panne du bureau,
// les espaces occupés restent
function startSpaces() {
    ownSpaces = true
    sweepSpaces()
    if (workspace.desktops.length === 1 && occupants(workspace.desktops[0]).length === 0)
        workspace.desktops[0].name = "Desktop 1"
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

    const steps = { spaceLeft: [-1, false], spaceRight: [1, false], carryLeft: [-1, true], carryRight: [1, true] }
    if (command && steps[command.action]) {
        stepSpace(steps[command.action][0], steps[command.action][1])
        return
    }

    if (command && command.action === "spaces") {
        startSpaces()
        return
    }

    if (command && (command.action === "spatialOn" || command.action === "spatialOff")) {
        spatialOn = command.action === "spatialOn"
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
    case "carry":
        sendToSpace(command.window, command.desktop || "")
        break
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

    if (window.skipTaskbar || isWithheld(window))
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

let lastActiveId = ""

function syncWindows() {
    const windows = workspace.stackingOrder

    let activeInternalId = ""
    // Une fenêtre encore tue a le clavier : l'active reste celle d'avant
    if (workspace.activeWindow && isWithheld(workspace.activeWindow))
        activeInternalId = lastActiveId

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
    
    lastActiveId = activeInternalId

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
    window.desktopsChanged.connect(() => {
        scheduleSync()
        sweepTimer.start()
    })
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
    hideNewcomer(window)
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

    const newcomer = newcomers.get(String(window.internalId))
    if (newcomer) {
        newcomer.timer.stop()
        newcomers.delete(String(window.internalId))
    }

    scheduleSync()
    sweepTimer.start()
})

workspace.currentDesktopChanged.connect(() => sweepTimer.start())

workspace.windowActivated.connect(function(window) {
    if (window && window.normalWindow)
        beforeAsk = window

    scheduleSync()
    focusAskWhenIdle(window)
})

const existingWindows = workspace.stackingOrder

for (const window of existingWindows) {
    // Restée invisible : le shell s'est arrêté pendant qu'elle s'ouvrait
    if (window.normalWindow && window.opacity === 0)
        window.opacity = 1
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
