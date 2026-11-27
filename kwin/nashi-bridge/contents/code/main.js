const service = "org.nashi.Desktop"
const path = "/TaskManager"
const iface = "org.nashi.TaskManager"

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

function processNashiWindowCommand() {
    callDBus(
        service,
        path,
        iface,
        "takeWindowCommand",

        function(command) {
            if (!command)
                return

            const separator =
                command.indexOf("|")

            if (separator === -1)
                return

            const action =
                command.substring(
                    0,
                    separator
                )

            const internalId =
                command.substring(
                    separator + 1
                )

            if (
                action === ""
                || internalId === ""
            ) {
                return
            }

            print(
                "Nashi Bridge: command =",
                action,
                "window =",
                internalId
            )

            if (action === "minimize") {
                minimizeWindow(internalId)
                return
            }

            if (action === "restore") {
                restoreWindow(internalId)
                return
            }

            if (action === "close") {
                closeWindow(internalId)
                return
            }
        }
    )
}

function isUsableWindow(window) {
    if (!window)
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
                window.minimized
        })
    }

    callDBus(
        service,
        path,
        iface,
        "updateWindowsSnapshot",
        JSON.stringify(snapshot)
    )
}

function toggleWindowById(internalId) {
    const windows = workspace.stackingOrder

    for (const window of windows) {
        if (String(window.internalId) !== internalId)
            continue

        if (window.minimized) {
            window.minimized = false
            workspace.activeWindow = window
            return
        }

        if (window.active) {
            window.minimized = true
            return
        }

        workspace.activeWindow = window
        return
    }
}

function watchWindow(window) {
    if (!window)
        return

    window.minimizedChanged.connect(syncWindows)
    window.captionChanged.connect(syncWindows)
}

workspace.windowAdded.connect(function(window) {
    watchWindow(window)
    syncWindows()
})

workspace.windowRemoved.connect(function(window) {
    syncWindows(
        String(window.internalId)
    )
})

workspace.windowActivated.connect(function(window) {
    syncWindows()
})

const existingWindows = workspace.stackingOrder

for (const window of existingWindows) {
    watchWindow(window)
}

registerShortcut(
    "Nashi Window Command",
    "Nashi Window Command",
    "",
    function() {
        processNashiWindowCommand()
    }
)

syncWindows()