pragma ComponentBehavior: Bound

import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiArchive
import NashiPlaces

// Lieux (design/calme/apps.html) : tes dossiers, tes archives, tes clés et
// tes disques, tous des lieux. Un fil d'Ariane en grand, une phrase qui dit
// où l'on est, puis des rangées : le nom, ce que c'est ; au survol, les
// verbes. Taper filtre ici même ; Retour arrière remonte.
NWindow {
    id: window

    required property url initialFolder
    property string initialThing: ""
    property string initialError: ""
    property string initialJob: ""
    property var initialJobFiles: []
    required property var disks
    required property var usb

    // « root », « folder », « archive » ou « drive »
    property string level: "root"
    // Où l'on est, pour « reprendre » l'activité (la corbeille ne se
    // rouvre pas depuis une adresse)
    readonly property var shown: level === "folder" && !directory.inTrash ? [directory.folder]
        : level === "archive" ? [archiveUrl] : []
    onShownChanged: OpenFiles.set(shown)
    readonly property DirectoryModel listing: directory
    // « » ou une page avancée : « disk » (partitions) ou « key » (clé)
    property string sheet: ""
    property string drivePath: ""
    property url archiveUrl
    property string filter: ""
    onFilterChanged: itemList.toTop()
    onLevelChanged: {
        itemList.toTop()
        if (level === "root")
            trashEmpty = FileActions.trashEmpty()
    }
    property var selectedRows: new Set()
    property int anchorRow: -1
    property string renamingUrl: ""
    // Le bloc à ouvrir dès qu'il sera monté, et ce qu'on y voulait
    property string pendingMount: ""
    // La rangée du clavier (-1 : aucune) ; ListView choisirait sinon la première
    property int cursorRow: -1

    property string notice: initialError
    property bool noticeIsError: initialError !== ""

    // Un dossier se montre en étalage, ou en rangées (« en liste ») ; la
    // corbeille et le réseau, sans vignettes, restent en rangées
    property bool asShelf: true
    // L'étalage suit le temps, ou la nature des choses (« par genre »)
    property bool byTime: true
    readonly property bool canShelve: level === "folder" && directory.local
    readonly property bool shelved: canShelve && asShelf
    readonly property var list: shelved ? shelfView : level === "folder" ? folderList
        : level === "root" ? homeView : itemList
    property bool trashEmpty: true
    // Le nombre de choses du dossier, quelle que soit la vue
    readonly property int folderCount: directory.count
    readonly property var selectedUrls: Array.from(selectedRows, row => directory.urlAt(row))
        .filter(url => url.toString() !== "")
    readonly property bool inTrash: level === "folder" && directory.inTrash
    readonly property bool fileFolder: level === "folder" && !directory.inTrash

    // ============================================================
    // Les mots
    // ============================================================

    function say(text, error) {
        notice = text
        noticeIsError = !!error
        dismissNotice.restart()
    }

    function isKey(drive) {
        return drive.removable === true
    }

    // Les lieux de tous les jours, sans les volumes que montre déjà la
    // rangée des disques
    readonly property var homePlaces: FileActions.places.filter(place => {
        if (place.udi)
            return false
        const icon = place.icon ?? ""
        return icon.startsWith("folder-") || icon.startsWith("user-") || place.url.toString() === "file:///"
    })

    // Les lieux qui commencent un chemin : dossiers de tous les jours et
    // volumes montés ; PlaceLogic y cherche le plus proche
    readonly property var knownPlaces: {
        const places = homePlaces.filter(place => place.url.toString() !== FileActions.trashUrl.toString())
            .map(place => ({ name: place.name, url: place.url }))
        for (const drive of disks.drives) {
            for (const volume of drive.volumes ?? []) {
                if (volume.mounted && volume.mountPoint && volume.mountPoint !== "/")
                    places.push({ name: volume.label || drive.name, url: PlaceLogic.fileUrl(volume.mountPoint) })
            }
        }
        return places
    }

    readonly property var shownDrives: disks.drives.filter(drive => drive.kind !== "loop"
        && (drive.mediaAvailable || isKey(drive)))

    // ============================================================
    // Où l'on est
    // ============================================================

    readonly property var crumbs: {
        const root = { name: qsTr("Lieux"), go: () => window.goRoot() }
        let trail = [root]
        if (level === "drive") {
            const drive = disks.drive(drivePath)
            trail.push({ name: drive.name || qsTr("Disque"), go: () => window.enterDrive(drivePath) })
        } else if (level === "folder" || level === "archive") {
            const folder = (level === "archive" ? PlaceLogic.parentOf(archiveUrl) : directory.folder).toString()
            if (directory.inTrash && level === "folder") {
                trail.push({ name: qsTr("Corbeille"), go: () => window.openFolder(FileActions.trashUrl) })
            } else if (folder.startsWith("file://")) {
                for (const step of PlaceLogic.trail(folder, knownPlaces)) {
                    const target = step.url
                    trail.push({ name: step.name, go: () => window.openFolder(target) })
                }
            } else {
                trail.push({ name: directory.title || folder, go: () => window.openFolder(folder) })
            }
            if (level === "archive") {
                trail.push({ name: PlaceLogic.nameOf(archiveUrl), go: () => browse.enter("") })
                const inner = browse.folder.split("/").filter(part => part !== "")
                for (let i = 0; i < inner.length; ++i) {
                    const path = inner.slice(0, i + 1).join("/")
                    trail.push({ name: inner[i], go: () => browse.enter(path) })
                }
            }
        }
        // Un chemin profond se replie : le lieu, « … », puis les deux derniers
        if (trail.length > 5) {
            const hidden = trail[trail.length - 3]
            trail = trail.slice(0, 2).concat([{ name: "…", go: hidden.go }], trail.slice(-2))
        }
        if (sheet === "disk")
            trail.push({ name: qsTr("partitions"), go: () => {} })
        else if (sheet === "key")
            trail.push({ name: keySheet.page === "format" ? qsTr("formater") : qsTr("graver une image"), go: () => {} })
        return trail
    }

    readonly property string whereText: {
        if (sheet === "disk")
            return qsTr("Les volumes du disque, tels qu’ils sont.")
        if (sheet === "key")
            return keySheet.page === "format" ? qsTr("Tout ce qui est sur la clé sera effacé.")
                : qsTr("Une image (ISO…) écrite sur la clé, pour démarrer dessus.")
        if (level === "root")
            return qsTr("Tes dossiers, tes archives, tes clés et tes disques : tous des lieux.")
        if (level === "archive") {
            if (browse.busy)
                return browse.busyText
            return qsTr("Une archive, mais on y entre comme dans un dossier.")
        }
        if (level === "drive") {
            const drive = disks.drive(drivePath)
            return (isKey(drive) ? qsTr("Une clé · %1") : qsTr("Un disque · %1")).arg(disks.formatSize(drive.size ?? 0))
        }
        if (directory.inTrash)
            return folderCount === 0 ? qsTr("La corbeille est vide.")
                : qsTr("%1 · « vide la corbeille » efface tout.").arg(PlaceWords.things(folderCount))
        const free = directory.local ? PlaceWords.free(directory.folder) : ""
        return [PlaceWords.things(folderCount), free].filter(part => part !== "").join(" · ")
    }

    title: crumbs.length > 1 ? qsTr("%1 — Lieux").arg(crumbs[crumbs.length - 1].name) : qsTr("Lieux")
    headerTitle: false
    iconSource: "qrc:/nashi/icons/org.nashi.Places.svg"
    width: 980
    height: 700
    minimumWidth: 520
    minimumHeight: 420
    visible: true

    // ============================================================
    // Aller quelque part
    // ============================================================

    function resetView() {
        filter = ""
        selectedRows = new Set()
        anchorRow = -1
        renamingUrl = ""
        sheet = ""
        cursorRow = -1
    }

    function goRoot() {
        resetView()
        if (level === "archive")
            browse.closeArchive()
        level = "root"
        surface.forceActiveFocus()
    }

    function openFolder(url) {
        resetView()
        if (level === "archive")
            browse.closeArchive()
        level = "folder"
        directory.openFolder(url)
        surface.forceActiveFocus()
    }

    // Une adresse tapée ; faux si elle ne mène nulle part
    function openPath(where) {
        resetView()
        level = "folder"
        return directory.openPath(where)
    }

    function enterArchive(url) {
        resetView()
        archiveUrl = url
        level = "archive"
        browse.open(url)
        surface.forceActiveFocus()
    }

    // Un disque : droit dans son volume s'il n'en a qu'un, sinon ses volumes
    function enterDrive(path) {
        const drive = disks.drive(path)
        const volumes = PlaceLogic.openableVolumes(drive)
        if (volumes.length === 1) {
            enterVolume(volumes[0])
            return
        }
        resetView()
        drivePath = path
        level = "drive"
        surface.forceActiveFocus()
    }

    function enterVolume(volume) {
        if (volume.mounted && volume.mountPoint) {
            openFolder(PlaceLogic.fileUrl(volume.mountPoint))
            return
        }
        pendingMount = volume.path
        disks.mount(volume.path)
        say(qsTr("J’ouvre %1…").arg(volume.label || volume.device))
    }

    function goUp() {
        if (sheet !== "") {
            sheet = ""
            return
        }
        if (level === "archive") {
            if (browse.folder !== "")
                browse.up()
            else
                openFolder(PlaceLogic.parentOf(archiveUrl))
        } else if (level === "folder") {
            if (directory.inTrash || PlaceLogic.placeFor(directory.folder, knownPlaces).atRoot)
                goRoot()
            else if (directory.canGoUp)
                directory.goUp()
            else
                goRoot()
        } else if (level === "drive") {
            goRoot()
        }
    }

    function openSheet(kind, path) {
        drivePath = path
        if (kind === "disk") {
            sheet = "disk"
        } else {
            keySheet.page = kind === "format" ? "format" : "write"
            keySheet.target = path
            usb.reset()
            sheet = "key"
        }
    }

    // ============================================================
    // Les choses de chaque lieu
    // ============================================================

    // Les rangées hors d'un dossier : lieux, disques, volumes, archive
    readonly property var items: {
        let rows = []
        if (level === "root") {
            for (const place of homePlaces) {
                const trash = place.url.toString() === FileActions.trashUrl.toString()
                const system = place.url.toString() === "file:///"
                const number = trash || system ? -1 : PlaceWords.count(place.url)
                rows.push({
                    type: trash ? "trash" : system ? "system" : "place", kind: "lieu", place: true,
                    name: place.name, url: place.url, number: number >= 0 ? String(number) : "",
                    info: trash ? (trashEmpty ? qsTr("la corbeille · vide") : qsTr("la corbeille"))
                        : system ? qsTr("le système · %1").arg(PlaceWords.free(place.url))
                        : PlaceWords.things(number),
                })
            }
            // Dans l'ordre où on les voit : les flèches suivent
            const order = ["place", "trash", "system"]
            rows.sort((a, b) => order.indexOf(a.type) - order.indexOf(b.type))
            for (const drive of shownDrives) {
                const key = isKey(drive)
                const free = PlaceLogic.driveFree(drive)
                const total = (drive.volumes ?? []).reduce((sum, volume) =>
                    sum + (volume.mounted && volume.total > 0 ? volume.total : 0), 0)
                rows.push({
                    type: "drive", kind: key ? "clé" : "disque", place: true,
                    name: drive.name || (key ? qsTr("Clé USB") : qsTr("Disque")), path: drive.path,
                    ejectable: drive.ejectable === true || drive.canPowerOff === true,
                    info: (key ? qsTr("une clé") : qsTr("un disque")) + " · "
                        + (free >= 0 ? qsTr("%1 libres sur %2").arg(disks.formatSize(free)).arg(disks.formatSize(total))
                            : (key ? qsTr("pas ouverte") + " · " : "") + disks.formatSize(drive.size)),
                    used: free >= 0 && total > 0 ? 1 - free / total : 0,
                })
            }
        } else if (level === "drive") {
            const drive = disks.drive(drivePath)
            for (const volume of PlaceLogic.openableVolumes(drive)) {
                rows.push({
                    type: "volume", kind: "volume", place: true, volume: volume,
                    name: volume.label || volume.device,
                    info: (volume.fs || volume.fsType) + " · "
                        + (volume.mounted && volume.total > 0
                            ? qsTr("%1 libres").arg(disks.formatSize(volume.total - volume.used))
                            : qsTr("pas ouvert")),
                })
            }
        } else if (level === "archive") {
            for (const entry of browse.rows) {
                rows.push({
                    type: "entry", kind: entry.isDir ? "lieu" : PlaceWords.kind(entry.name, false),
                    place: entry.isDir, name: entry.name, path: entry.path, isDir: entry.isDir,
                    info: entry.isDir ? entry.sizeText
                        : PlaceWords.kindWord(entry.name, false) + " · " + entry.sizeText,
                })
            }
        }
        if (filter !== "") {
            rows = rows.filter(row => PlaceLogic.matches(row.name, filter))
        }
        return rows
    }

    function verbsFor(thing) {
        if (inTrash)
            return [qsTr("restaure"), qsTr("supprime")]
        switch (thing.type) {
        case "place":
        case "system":
            return [qsTr("ouvre"), qsTr("ouvre à côté")]
        case "trash":
            return [qsTr("ouvre"), qsTr("vide la corbeille")]
        case "drive":
            return thing.kind === "clé"
                ? [qsTr("entre"), qsTr("éjecte"), qsTr("grave une image"), qsTr("formate")]
                : [qsTr("entre"), qsTr("partitions…")].concat(thing.ejectable ? [qsTr("éjecte")] : [])
        case "volume":
            return [qsTr("entre")]
                .concat(thing.volume.mounted && !thing.volume.system ? [qsTr("démonte")] : [])
                .concat([qsTr("vérifie"), qsTr("partitions…")])
        case "entry":
            return thing.isDir ? [qsTr("entre"), qsTr("extrais ici")] : [qsTr("extrais ici")]
        }
        // Une chose d'un dossier
        switch (thing.kind) {
        case "lieu":
            return [qsTr("ouvre"), qsTr("ouvre à côté"), qsTr("renomme"), qsTr("compresse"), qsTr("jette")]
        case "archive":
            return [qsTr("entre"), qsTr("extrais ici"), qsTr("renomme"), qsTr("jette")]
        case "page":
            return [qsTr("lis"), qsTr("renomme"), qsTr("compresse"), qsTr("jette")]
        case "image":
        case "film":
            return [qsTr("regarde"), qsTr("renomme"), qsTr("jette")]
        case "son":
            return [qsTr("écoute"), qsTr("renomme"), qsTr("jette")]
        case "code":
            return [qsTr("modifie"), qsTr("renomme"), qsTr("jette")]
        case "disque":
            return [qsTr("grave sur une clé"), qsTr("renomme"), qsTr("jette")]
        }
        return [qsTr("ouvre"), qsTr("ouvre avec…"), qsTr("renomme"), qsTr("jette")]
    }

    // Le clic droit ajoute ce qui ne tient pas dans la rangée
    function menuVerbsFor(thing) {
        let verbs = verbsFor(thing)
        if (thing.type === "file" && !inTrash) {
            verbs = verbs.concat([qsTr("copie"), qsTr("coupe")])
            if (thing.kind !== "lieu" && !verbs.includes(qsTr("ouvre avec…")))
                verbs.push(qsTr("ouvre avec…"))
            if (directory.local)
                verbs.push(qsTr("infos"))
        }
        return verbs
    }

    function open(thing) {
        switch (thing.type) {
        case "place":
        case "system":
        case "trash":
            openFolder(thing.url)
            return
        case "drive":
            enterDrive(thing.path)
            return
        case "volume":
            enterVolume(thing.volume)
            return
        case "entry":
            if (thing.isDir)
                browse.enter(thing.path)
            else
                act(qsTr("extrais ici"), thing)
            return
        }
        if (inTrash)
            return
        if (thing.kind === "lieu")
            openFolder(thing.url)
        else if (thing.kind === "archive" && directory.local)
            enterArchive(thing.url)
        else if (thing.kind === "disque") {
            usb.chooseImage(thing.url.toString())
            openSheet("write", "")
        } else
            FileActions.openFile(thing.url)
    }

    // Les choses visées : la sélection si la rangée en fait partie
    function targetsOf(thing) {
        if (thing.type !== "file")
            return []
        if (selectedRows.has(thing.index) && selectedRows.size > 1)
            return selectedUrls
        return [thing.url]
    }

    function act(word, thing) {
        const urls = targetsOf(thing)
        if (word === qsTr("ouvre") || word === qsTr("entre") || word === qsTr("lis") || word === qsTr("regarde")
                || word === qsTr("écoute") || word === qsTr("modifie")) {
            open(thing)
        } else if (word === qsTr("ouvre à côté")) {
            PlaceWords.openBeside(thing.url)
        } else if (word === qsTr("ouvre avec…")) {
            openWithDialog.show(thing.url, thing.name)
        } else if (word === qsTr("renomme")) {
            renamingUrl = thing.url.toString()
        } else if (word === qsTr("jette")) {
            FileActions.trash(urls)
            say(urls.length === 1 ? qsTr("« %1 » est à la corbeille. Ctrl+Z la rend.").arg(thing.name)
                : qsTr("%n chose(s) à la corbeille. Ctrl+Z les rend.", "", urls.length))
        } else if (word === qsTr("restaure")) {
            FileActions.restore(urls)
        } else if (word === qsTr("supprime")) {
            deleteDialog.ask(urls, thing.name)
        } else if (word === qsTr("vide la corbeille")) {
            emptyTrashDialog.open()
        } else if (word === qsTr("compresse")) {
            FileActions.compress(urls)
        } else if (word === qsTr("extrais ici")) {
            if (thing.type === "entry")
                browse.extract(PlaceLogic.parentOf(archiveUrl), [thing.path], false)
            else
                archiveJobs.extract(thing.url)
        } else if (word === qsTr("copie")) {
            FileActions.copyToClipboard(urls, false)
            say(qsTr("Copié. Colle-le où tu veux."))
        } else if (word === qsTr("coupe")) {
            FileActions.copyToClipboard(urls, true)
            say(qsTr("Coupé. Colle-le où tu veux."))
        } else if (word === qsTr("infos")) {
            propertiesDialog.show(urls)
        } else if (word === qsTr("éjecte")) {
            disks.eject(thing.path)
        } else if (word === qsTr("démonte")) {
            disks.unmount(thing.volume.path)
        } else if (word === qsTr("vérifie")) {
            disks.check(thing.volume.path)
        } else if (word === qsTr("partitions…")) {
            openSheet("disk", thing.type === "drive" ? thing.path : drivePath)
        } else if (word === qsTr("grave une image")) {
            openSheet("write", thing.path)
            if (!usb.hasImage)
                keySheet.chooseImage()
        } else if (word === qsTr("grave sur une clé")) {
            usb.chooseImage(PlaceLogic.pathOf(thing.url))
            openSheet("write", "")
        } else if (word === qsTr("formate")) {
            openSheet("format", thing.path)
        }
    }

    // ============================================================
    // Les archives qu'on crée ou qu'on extrait, sous leur rangée
    // ============================================================

    ArchiveJobs {
        id: archiveJobs

        onSaid: (message, error) => window.say(message, error)
        onPasswordRequested: job => passwordDialog.ask(job)
    }

    // ============================================================
    // Les modèles
    // ============================================================

    Settings {
        category: "view"
        property alias shelf: window.asShelf
        property alias byTime: window.byTime
    }

    DirectoryModel {
        id: directory

        onLocationChanged: {
            window.selectedRows = new Set()
            window.anchorRow = -1
            window.cursorRow = -1
            folderList.positionViewAtBeginning()
        }
        onModelReset: window.selectedRows = new Set()
        onRowsAboutToBeInserted: {
            // Resté en haut : les nouvelles rangées du haut se montrent
            if (folderList.atYBeginning)
                Qt.callLater(folderList.positionViewAtBeginning)
        }
        onRowsInserted: (parent, first, last) => window.shiftRows(first, last - first + 1)
        onRowsRemoved: (parent, first, last) => window.shiftRows(first, first - last - 1)
        onFailed: message => window.say(message, true)
    }

    ArchiveSession {
        id: browse

        onFailed: message => window.say(message, true)
        onPasswordRequested: passwordDialog.ask(browse)
        onDone: (message, folder) => window.say(message, false)
    }

    Binding {
        target: directory
        property: "search"
        value: window.level === "folder" ? window.filter : ""
    }

    Connections {
        target: FileActions

        function onFailed(message) { window.say(message, true) }
        function onFinished(message) { window.say(message, false) }
        function onMountRemoved(folder) {
            if (window.level === "folder")
                directory.forgetMount(folder, FileActions.home)
        }
        function onTrashChanged() {
            window.trashEmpty = FileActions.trashEmpty()
            if (window.inTrash)
                directory.reload()
        }
        function onArchiveRequested(mode, urls) {
            if (mode === "compress")
                archiveJobs.compress(urls)
            else
                archiveJobs.extract(urls[0])
        }
    }

    Connections {
        target: window.disks

        function onFailed(message) { window.say(message, true) }
        function onDone(message) { window.say(message, false) }
        function onDrivesChanged() {
            if (window.pendingMount !== "") {
                for (const drive of window.disks.drives) {
                    for (const volume of drive.volumes ?? []) {
                        if (volume.path === window.pendingMount && volume.mounted && volume.mountPoint) {
                            window.pendingMount = ""
                            window.openFolder(PlaceLogic.fileUrl(volume.mountPoint))
                            return
                        }
                    }
                }
            }
            // Un disque retiré pendant qu'on y était
            if (window.level === "drive" && window.disks.drive(window.drivePath).path === undefined)
                window.goRoot()
        }
    }

    Connections {
        target: window.usb

        function onStateChanged() {
            if (window.sheet !== "key" && (window.usb.state === "done" || window.usb.state === "failed"))
                window.say(window.usb.message, window.usb.state === "failed")
        }
    }

    Timer {
        id: dismissNotice

        interval: 5500
        onTriggered: window.notice = ""
    }

    Component.onCompleted: {
        if (initialJob === "compress") {
            openFolder(initialFolder)
            archiveJobs.compress(initialJobFiles)
        } else if (initialJob === "extract") {
            openFolder(initialFolder)
            if (initialJobFiles.length > 0)
                archiveJobs.extract(initialJobFiles[0])
        } else if (initialThing !== "") {
            openFolder(initialFolder)
            const thing = PlaceLogic.fileUrl(initialThing)
            if (PlaceWords.isArchive(initialThing)) {
                enterArchive(thing)
            } else if (PlaceWords.kind(initialThing, false) === "disque") {
                usb.chooseImage(initialThing)
                openSheet("write", "")
            }
        } else if (initialFolder.toString() !== "" && initialFolder.toString() !== FileActions.home.toString()) {
            openFolder(initialFolder)
        } else {
            goRoot()
        }
    }

    // ============================================================
    // La sélection (dans un dossier)
    // ============================================================

    function pick(row, modifiers) {
        const extend = (modifiers & Qt.ShiftModifier) !== 0
        const toggle = (modifiers & Qt.ControlModifier) !== 0
        // Maj prend tout ce qui est entre deux choses : dans l'ordre où on les voit
        const order = shelved ? shelfView.order : null
        const place = row => order ? order.indexOf(row) : row
        const picked = PlaceLogic.pick(Array.from(selectedRows, place), anchorRow < 0 ? -1 : place(anchorRow),
            place(row), extend, toggle)
        anchorRow = order ? order[picked.anchor] ?? -1 : picked.anchor
        cursorRow = row
        selectedRows = new Set(order ? Array.from(picked.rows, at => order[at]) : picked.rows)
        surface.forceActiveFocus()
    }

    // Des rangées arrivent ou partent : la sélection suit ses fichiers
    function shiftRows(first, count) {
        const moved = row => PlaceLogic.shifted([row], first, count)[0] ?? -1
        selectedRows = new Set(PlaceLogic.shifted(Array.from(selectedRows), first, count))
        anchorRow = moved(anchorRow)
        cursorRow = moved(cursorRow)
    }

    function selectAll() {
        const selection = new Set()
        for (let i = 0; i < folderCount; ++i)
            selection.add(i)
        selectedRows = selection
    }

    function clearSelection() {
        selectedRows = new Set()
        cursorRow = -1
        surface.forceActiveFocus()
    }

    // La chose d'une rangée du dossier, dessinée ou non
    function folderThing(row) {
        const entry = directory.entryAt(row)
        return {
            type: "file", index: row, url: entry.url ?? "", name: entry.name ?? "",
            kind: PlaceWords.kind(entry.name ?? "", entry.isDirectory ?? false), isDir: entry.isDirectory ?? false,
        }
    }

    function finishRename(url, before, after) {
        if (renamingUrl === "")
            return
        renamingUrl = ""
        if (after.trim() !== "" && after !== before)
            FileActions.rename(url, after.trim())
        surface.forceActiveFocus()
    }

    // La chose sous le curseur clavier, ou la seule sélectionnée
    function currentThing() {
        if (level === "folder")
            return cursorRow >= 0 && cursorRow < folderCount ? folderThing(cursorRow) : null
        return items[cursorRow] ?? null
    }

    Item {
        id: dragger

        Drag.dragType: Drag.Automatic
        Drag.supportedActions: Qt.CopyAction | Qt.MoveAction
        Drag.onDragFinished: dragger.Drag.mimeData = ({})
    }

    function startDrag(thing) {
        if (dragger.Drag.active || !FileActions.canStartTransfer)
            return
        const urls = targetsOf(thing)
        if (urls.length === 0)
            return
        dragger.Drag.mimeData = { "text/uri-list": FileActions.uriList(urls) }
        dragger.Drag.active = true
    }

    // ============================================================
    // Le clavier
    // ============================================================

    readonly property bool typingElsewhere: renamingUrl !== "" || sheet !== ""
        || propertiesDialog.visible || openWithDialog.visible || deleteDialog.visible
        || emptyTrashDialog.visible || goDialog.visible || serverDialog.visible || nameDialog.visible
        || passwordDialog.visible

    Shortcut { sequences: [StandardKey.Back, "Alt+Left"]; enabled: !window.typingElsewhere; onActivated: window.level === "folder" ? directory.goBack() : window.goUp() }
    Shortcut { sequences: [StandardKey.Forward, "Alt+Right"]; enabled: window.level === "folder" && !window.typingElsewhere; onActivated: directory.goForward() }
    Shortcut { sequence: "Alt+Up"; onActivated: window.goUp() }
    Shortcut { sequence: "Alt+Home"; onActivated: window.openFolder(FileActions.home) }
    Shortcut { sequence: "Ctrl+L"; onActivated: goDialog.open() }
    Shortcut { sequences: [StandardKey.Refresh]; onActivated: { directory.reload(); window.disks.refresh() } }
    Shortcut {
        sequence: "Ctrl+H"
        enabled: window.level === "folder"
        onActivated: directory.showHidden = !directory.showHidden
    }
    Shortcut {
        sequence: "Ctrl+Shift+N"
        enabled: window.fileFolder && !FileActions.busy
        onActivated: nameDialog.ask("folder", directory.folder, "")
    }
    Shortcut {
        sequences: [StandardKey.SelectAll]
        enabled: window.level === "folder" && !window.typingElsewhere
        onActivated: window.selectAll()
    }
    Shortcut {
        sequence: "F2"
        enabled: window.fileFolder && !window.typingElsewhere && !!window.currentThing()
        onActivated: window.renamingUrl = window.currentThing().url.toString()
    }
    Shortcut {
        sequences: ["Alt+Return", "Alt+Enter"]
        enabled: window.level === "folder" && directory.local && !window.typingElsewhere && window.selectedUrls.length > 0
        onActivated: propertiesDialog.show(window.selectedUrls)
    }
    Shortcut {
        sequence: "Delete"
        enabled: window.level === "folder" && window.selectedUrls.length > 0 && !FileActions.busy && !window.typingElsewhere
        onActivated: {
            const thing = window.currentThing() ?? { type: "file", url: window.selectedUrls[0], name: "", index: -1 }
            window.act(window.inTrash ? qsTr("supprime") : qsTr("jette"), thing)
        }
    }
    Shortcut {
        sequence: "Shift+Delete"
        enabled: window.level === "folder" && window.selectedUrls.length > 0 && !FileActions.busy && !window.typingElsewhere
        onActivated: deleteDialog.ask(window.selectedUrls, window.selectedUrls.length === 1 ? PlaceLogic.nameOf(window.selectedUrls[0]) : "")
    }
    Shortcut {
        sequences: [StandardKey.Undo]
        enabled: FileActions.canUndo && !window.typingElsewhere
        onActivated: FileActions.undo()
    }
    Shortcut {
        sequences: [StandardKey.Copy]
        enabled: window.fileFolder && window.selectedUrls.length > 0 && !window.typingElsewhere
        onActivated: { FileActions.copyToClipboard(window.selectedUrls, false); window.say(qsTr("Copié. Colle-le où tu veux.")) }
    }
    Shortcut {
        sequences: [StandardKey.Cut]
        enabled: window.fileFolder && window.selectedUrls.length > 0 && !window.typingElsewhere
        onActivated: { FileActions.copyToClipboard(window.selectedUrls, true); window.say(qsTr("Coupé. Colle-le où tu veux.")) }
    }
    Shortcut {
        sequences: [StandardKey.Paste]
        enabled: window.fileFolder && FileActions.canPaste && FileActions.canStartTransfer && !window.typingElsewhere
        onActivated: FileActions.paste(directory.folder)
    }
    Shortcut { sequence: "Ctrl+N"; onActivated: PlaceWords.openBeside(window.level === "folder" ? directory.folder : FileActions.home) }
    Shortcut { sequences: [StandardKey.Quit, StandardKey.Close]; onActivated: window.close() }

    // ============================================================
    // « menu » : ce qui ne sert pas à chaque rangée
    // ============================================================

    headerItems: [
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu de Lieux")
            onClicked: appMenu.visible ? appMenu.close() : appMenu.popup(menuButton, width - appMenu.width, height + 8)
        }
    ]

    PlacesMenu {
        id: appMenu

        listing: directory
        inFolder: window.level === "folder"
        fileFolder: window.fileFolder
        shelved: window.shelved
        byTime: window.byTime
        onByTimeRequested: byTime => window.byTime = byTime
        onNewThing: kind => nameDialog.ask(kind, directory.folder, "")
        onGoRequested: goDialog.open()
        onServerRequested: serverDialog.open()
        onTransfersRequested: transfersDialog.open()
        onEmptyTrashRequested: emptyTrashDialog.open()
    }

    ThingMenu {
        id: thingMenu

        parent: window.contentItem
        onChosen: (word, thing) => thing ? window.act(word, thing) : window.backgroundAct(word)
    }

    function showMenu(thing, x, y, source) {
        thingMenu.show(thing, thing ? menuVerbsFor(thing) : backgroundVerbs(), x, y, source)
    }

    function backgroundVerbs() {
        if (level !== "folder")
            return level === "archive" ? [qsTr("extrais tout ici")] : [qsTr("actualise")]
        if (inTrash)
            return [qsTr("vide la corbeille")]
        return [qsTr("nouveau dossier"), qsTr("colle"),
            shelved ? byTime ? qsTr("range par genre") : qsTr("range par date")
                : directory.sortColumn === DirectoryModel.Modified ? qsTr("trie par nom") : qsTr("trie par date"),
            qsTr("ouvre un terminal ici")]
    }

    function backgroundAct(word) {
        if (word === qsTr("nouveau dossier"))
            nameDialog.ask("folder", directory.folder, "")
        else if (word === qsTr("colle"))
            FileActions.paste(directory.folder)
        else if (word === qsTr("range par genre") || word === qsTr("range par date"))
            byTime = !byTime
        else if (word === qsTr("trie par date"))
            directory.sortBy(DirectoryModel.Modified, true)
        else if (word === qsTr("trie par nom"))
            directory.sortBy(DirectoryModel.Name, false)
        else if (word === qsTr("ouvre un terminal ici"))
            FileActions.openTerminal(directory.folder)
        else if (word === qsTr("vide la corbeille"))
            emptyTrashDialog.open()
        else if (word === qsTr("extrais tout ici"))
            browse.extractHere()
        else if (word === qsTr("actualise"))
            window.disks.refresh()
    }

    // ============================================================
    // La surface
    // ============================================================

    FocusScope {
        id: surface

        anchors.fill: parent
        focus: true

        Keys.onPressed: event => {
            if (event.key === Qt.Key_Escape && window.sheet !== "") {
                window.sheet = ""
                event.accepted = true
                return
            }
            if (window.typingElsewhere)
                return
            const view = window.list
            const arrows = { [Qt.Key_Left]: [-1, 0], [Qt.Key_Right]: [1, 0], [Qt.Key_Up]: [0, -1], [Qt.Key_Down]: [0, 1] }
            if (window.shelved && window.sheet === "" && arrows[event.key]
                    && !(event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))) {
                const next = shelfView.neighbour(window.cursorRow, ...arrows[event.key])
                if (next >= 0) {
                    window.pick(next, event.modifiers & Qt.ShiftModifier)
                    shelfView.reveal(next)
                }
                event.accepted = true
                return
            }
            if (window.level === "root" && window.sheet === "" && arrows[event.key]
                    && !(event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))) {
                window.cursorRow = homeView.neighbour(window.cursorRow, ...arrows[event.key])
                homeView.positionViewAtIndex(window.cursorRow)
                event.accepted = true
                return
            }
            if (event.key === Qt.Key_Down || event.key === Qt.Key_Up) {
                const step = event.key === Qt.Key_Down ? 1 : -1
                const next = Math.max(0, Math.min(view.count - 1, window.cursorRow + step))
                if (window.level === "folder")
                    window.pick(next, event.modifiers & Qt.ShiftModifier)
                else
                    window.cursorRow = next
                view.positionViewAtIndex(next, ListView.Contain)
                event.accepted = true
            } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                const thing = window.currentThing()
                if (thing)
                    window.open(thing)
                event.accepted = true
            } else if (event.key === Qt.Key_Menu || (event.key === Qt.Key_F10 && (event.modifiers & Qt.ShiftModifier))) {
                // Les verbes de la rangée, sans souris
                const row = window.shelved ? shelfView.itemFor(window.cursorRow) : view.itemAtIndex(window.cursorRow)
                window.showMenu(row ? window.currentThing() : null, 40, row ? row.height : 40, row ?? surface)
                event.accepted = true
            } else if (event.key === Qt.Key_Escape) {
                if (window.sheet !== "")
                    window.sheet = ""
                else if (window.filter !== "")
                    window.filter = ""
                else
                    window.selectedRows = new Set()
                event.accepted = true
            } else if (event.key === Qt.Key_Backspace) {
                if (window.filter !== "")
                    window.filter = window.filter.slice(0, -1)
                else
                    window.goUp()
                event.accepted = true
            } else if (event.text.length === 1 && event.text >= " "
                    && !(event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))) {
                // Taper filtre ici même, sans viser la ligne
                window.filter += event.text
                window.cursorRow = -1
                event.accepted = true
            }
        }

        // Clic droit et clic dans le vide
        TapHandler {
            acceptedButtons: Qt.RightButton
            onTapped: eventPoint => {
                const under = window.shelved ? shelfView.itemUnder(surface, eventPoint.position.x, eventPoint.position.y)
                    : window.level === "root" ? homeView.itemUnder(surface, eventPoint.position.x, eventPoint.position.y) : null
                if (!under)
                    window.showMenu(null, eventPoint.position.x, eventPoint.position.y, surface)
            }
        }
        TapHandler {
            acceptedButtons: Qt.LeftButton
            onTapped: eventPoint => {
                if (window.shelved && shelfView.itemUnder(surface, eventPoint.position.x, eventPoint.position.y))
                    return
                window.selectedRows = new Set()
                surface.forceActiveFocus()
            }
        }

        DropArea {
            anchors.fill: parent
            enabled: window.fileFolder && FileActions.canStartTransfer
            onEntered: event => {
                event.accepted = event.hasUrls && FileActions.canDrop(event.urls, directory.folder)
            }
            onDropped: event => {
                if (FileActions.drop(event.urls, directory.folder, event.proposedAction))
                    event.acceptProposedAction()
            }
        }

        ColumnLayout {
            anchors {
                top: parent.top
                bottom: parent.bottom
                horizontalCenter: parent.horizontalCenter
                topMargin: 24
                bottomMargin: 18
            }
            width: window.pageWidth
            spacing: 0

            PlaceTrail {
                Layout.fillWidth: true
                Layout.bottomMargin: 4
                steps: window.crumbs
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.bottomMargin: window.filter !== "" ? 6 : 26
                spacing: 24

                Text {
                    Layout.fillWidth: true
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    text: window.whereText
                    color: Theme.mutedTextColor
                    font.pixelSize: Theme.fontBody
                }
                Text {
                    visible: window.shelved && window.sheet === ""
                    text: window.byTime ? qsTr("par genre") : qsTr("par date")
                    color: timePress.lit ? Theme.textColor : Theme.mutedTextColor
                    font.pixelSize: Theme.fontBody

                    NPress {
                        id: timePress
                        onClicked: {
                            window.byTime = !window.byTime
                            surface.forceActiveFocus()
                        }
                    }
                }
                Text {
                    visible: window.canShelve && window.sheet === ""
                    text: window.asShelf ? qsTr("en liste") : qsTr("en étalage")
                    color: viewPress.lit ? Theme.textColor : Theme.mutedTextColor
                    font.pixelSize: Theme.fontBody

                    NPress {
                        id: viewPress
                        onClicked: {
                            window.asShelf = !window.asShelf
                            surface.forceActiveFocus()
                        }
                    }
                }
            }

            Text {
                Layout.fillWidth: true
                Layout.bottomMargin: 12
                visible: window.filter !== "" && window.sheet === ""
                textFormat: Text.PlainText
                text: qsTr("« %1 »  · Échap pour tout revoir").arg(window.filter)
                color: Theme.accentColor
                font.pixelSize: Theme.fontSmall
            }

            Item {
            id: rowsArea

            Layout.fillWidth: true
            Layout.fillHeight: true

            // Un dossier en étalage, sur toute la largeur de la fenêtre
            ShelfView {
                id: shelfView

                x: -(window.width - parent.width) / 2
                width: window.width
                height: parent.height
                visible: shown && window.sheet === ""
                shown: window.shelved
                byTime: window.byTime
                directory: window.listing
                host: window
                jobs: archiveJobs
            }

            // Les rangées d'un dossier
            ListView {
                id: folderList

                width: parent.width
                height: parent.height
                leftMargin: 8
                visible: window.level === "folder" && !window.shelved && window.sheet === ""
                clip: true
                model: window.level === "folder" && !window.shelved ? directory : null
                // Le clavier a sa rangée (cursorRow) : la vue n'en suit pas d'autre
                currentIndex: -1
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: NScrollBar {}

                delegate: PlaceRow {
                    id: fileRow

                    required property int index
                    required property string fileName
                    required property url fileUrl
                    required property bool isDirectory
                    required property var modified
                    required property var bytes
                    required property var filePreview

                    readonly property string kind: PlaceWords.kind(fileName, isDirectory)
                    readonly property var thing: ({
                        type: "file", index: index, url: fileUrl, name: fileName,
                        kind: kind, isDir: isDirectory,
                    })

                    width: ListView.view.width - 24
                    name: fileName
                    place: isDirectory
                    info: {
                        if (isDirectory)
                            // « modified » : recompter quand le dossier change
                            return directory.local && modified ? PlaceWords.things(PlaceWords.count(fileUrl)) : ""
                        let words = PlaceWords.kindWord(fileName, false)
                        if (kind === "archive" || kind === "disque" || kind === "autre")
                            words += " · " + PlaceWords.size(bytes)
                        const when = PlaceWords.when(modified)
                        return when !== "" ? words + " · " + when : words
                    }
                    verbs: window.verbsFor(thing)
                    selected: window.selectedRows.has(index)
                    current: index === window.cursorRow
                    dimmed: fileName.startsWith(".")
                    progress: archiveJobs.progressFor(fileUrl)
                    renaming: window.renamingUrl === fileUrl.toString()
                    gutter: directory.hasPictures
                    picture: directory.hasPictures && kind === "image"
                    preview: filePreview

                    // La vignette n'est préparée que pour les rangées affichées
                    Component.onCompleted: if (picture) directory.requestPreview(fileUrl)
                    onPictureChanged: if (picture) directory.requestPreview(fileUrl)
                    onModifiedChanged: if (picture) directory.requestPreview(fileUrl)
                    onBytesChanged: if (picture) directory.requestPreview(fileUrl)
                    Component.onDestruction: directory.cancelPreviewRequest(fileUrl)

                    onOpened: window.open(thing)
                    onPicked: modifiers => window.pick(index, modifiers)
                    onVerb: word => window.act(word, thing)
                    onMenuRequested: (x, y) => {
                        if (!window.selectedRows.has(index))
                            window.pick(index, Qt.NoModifier)
                        window.showMenu(thing, x, y, fileRow)
                    }
                    onDragRequested: {
                        if (!window.selectedRows.has(index))
                            window.pick(index, Qt.NoModifier)
                        window.startDrag(thing)
                    }
                    onRenamed: text => window.finishRename(fileUrl, fileName, text)
                    onRenameCancelled: window.finishRename(fileUrl, fileName, "")

                    // Déposer sur un dossier : dedans
                    DropArea {
                        anchors.fill: parent
                        enabled: fileRow.isDirectory && FileActions.canStartTransfer && !window.inTrash
                        onEntered: event => {
                            event.accepted = event.hasUrls && FileActions.canDrop(event.urls, fileRow.fileUrl)
                        }
                        onDropped: event => {
                            if (FileActions.drop(event.urls, fileRow.fileUrl, event.proposedAction))
                                event.acceptProposedAction()
                        }
                    }
                }
            }

            // L'accueil : les dossiers en mots, les disques et ce qui y est pris
            HomeView {
                id: homeView

                x: -(window.width - parent.width) / 2
                width: window.width
                height: parent.height
                visible: window.level === "root" && window.sheet === ""
                host: window
                rows: window.level === "root" ? window.items : []
            }

            // Les rangées des autres lieux : un disque, une archive
            NList {
                id: itemList

                width: parent.width
                height: parent.height
                leftMargin: 8
                visible: window.level !== "folder" && window.level !== "root" && window.sheet === ""
                clip: true
                rows: window.level !== "root" ? window.items : []
                currentIndex: -1
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: NScrollBar {}

                delegate: PlaceRow {
                    id: itemRow

                    required property int index
                    required property var modelData
                    readonly property var thing: modelData

                    width: ListView.view.width - 24
                    name: modelData.name
                    info: modelData.info
                    place: modelData.place
                    verbs: window.verbsFor(modelData)
                    current: index === window.cursorRow

                    onOpened: window.open(modelData)
                    onPicked: window.cursorRow = index
                    onVerb: word => window.act(word, modelData)
                    onMenuRequested: (x, y) => window.showMenu(modelData, x, y, itemRow)
                }
            }

            // Rien ici
            Text {
                width: parent.width
                visible: window.sheet === ""
                    && (window.level === "folder" ? window.folderCount : window.items.length) === 0
                    && !(window.level === "archive" && browse.busy)
                topPadding: 14
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                text: window.filter !== ""
                    ? qsTr("Rien ici. Airi peut chercher partout : « trouve %1 ».").arg(window.filter)
                    : qsTr("Vide.")
                color: Theme.subtleTextColor
                font.pixelSize: Theme.fontBody
            }

            DiskSheet {
                anchors.fill: parent
                visible: window.sheet === "disk"
                client: window.disks
                drivePath: window.drivePath
            }

            KeySheet {
                id: keySheet

                anchors.fill: parent
                visible: window.sheet === "key"
                client: window.disks
                session: window.usb
            }
            }

            // Ce qui est choisi dans l'étalage, et ses verbes
            Flow {
                id: chosen

                readonly property bool several: window.selectedRows.size > 1
                readonly property var thing: {
                    window.folderCount
                    const rows = window.selectedRows
                    return window.shelved && rows.size > 0
                        ? window.folderThing(rows.has(window.cursorRow) ? window.cursorRow : Array.from(rows)[0]) : null
                }

                Layout.fillWidth: true
                Layout.topMargin: 12
                visible: thing !== null && window.sheet === ""
                spacing: 18

                Text {
                    width: Math.min(implicitWidth, chosen.width * 0.5)
                    textFormat: Text.PlainText
                    elide: Text.ElideMiddle
                    text: chosen.several ? PlaceWords.things(window.selectedRows.size) : chosen.thing?.name ?? ""
                    color: Theme.subtleTextColor
                    font.pixelSize: Theme.fontSmall
                }
                Repeater {
                    model: !chosen.thing ? []
                        : chosen.several ? [qsTr("copie"), qsTr("coupe"), qsTr("compresse"), qsTr("jette")]
                        : window.verbsFor(chosen.thing).concat([qsTr("copie")])

                    delegate: Text {
                        id: verb

                        required property string modelData

                        text: modelData
                        color: verbPress.lit ? Theme.textColor : Theme.mutedTextColor
                        font.pixelSize: Theme.fontSmall

                        NPress {
                            id: verbPress
                            onClicked: window.act(verb.modelData, chosen.thing)
                        }
                    }
                }
            }

            // Ce que Lieux vient de faire
            Text {
                Layout.fillWidth: true
                Layout.topMargin: 10
                textFormat: Text.PlainText
                elide: Text.ElideRight
                opacity: window.notice !== "" ? 1 : 0
                text: window.notice
                color: window.noticeIsError ? Theme.dangerColor : Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall

                Behavior on opacity {
                    NumberAnimation { duration: Theme.motionNormal }
                }
            }
        }
    }

    // ============================================================
    // Les dialogues
    // ============================================================

    OpenWithDialog { id: openWithDialog }

    PropertiesDialog { id: propertiesDialog }

    ConflictDialog { id: conflictDialog }

    NameDialog {
        id: nameDialog

        onClosed: surface.forceActiveFocus()
    }

    GoDialog {
        id: goDialog

        here: window.level !== "folder" ? "" : directory.local ? directory.path : directory.folder.toString()
        onChosen: where => {
            if (!window.openPath(where))
                window.say(qsTr("Impossible d’ouvrir « %1 ».").arg(where), true)
        }
        onClosed: surface.forceActiveFocus()
    }

    ServerDialog {
        id: serverDialog

        onChosen: location => window.openPath(location)
        onRefused: message => window.say(message, true)
        onClosed: surface.forceActiveFocus()
    }

    ArchivePasswordDialog {
        id: passwordDialog

        browsed: browse
        onClosed: surface.forceActiveFocus()
    }

    DeleteDialog {
        id: deleteDialog

        onClosed: surface.forceActiveFocus()
    }

    EmptyTrashDialog {
        id: emptyTrashDialog

        onClosed: surface.forceActiveFocus()
    }

    TransfersDialog { id: transfersDialog }
}
