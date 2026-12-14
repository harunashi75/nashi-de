pragma ComponentBehavior: Bound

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
    // « » ou une page avancée : « disk » (partitions) ou « key » (clé)
    property string sheet: ""
    property string drivePath: ""
    property url archiveUrl
    property string filter: ""
    property var selectedRows: new Set()
    property int anchorRow: -1
    property string renamingUrl: ""
    // Le bloc à ouvrir dès qu'il sera monté, et ce qu'on y voulait
    property string pendingMount: ""
    // La rangée du clavier (-1 : aucune) ; ListView choisirait sinon la première
    property int cursorRow: -1

    property string notice: initialError
    property bool noticeIsError: initialError !== ""

    readonly property var list: level === "folder" ? folderList : itemList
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

    function fold(text) {
        return text.normalize("NFD").replace(/[̀-ͯ]/g, "").toLowerCase()
    }

    function nameOf(url) {
        const text = decodeURIComponent(url.toString().replace(/\/$/, ""))
        return text.slice(text.lastIndexOf("/") + 1)
    }

    function parentOf(url) {
        const text = url.toString().replace(/\/$/, "")
        return text.slice(0, text.lastIndexOf("/")) || "file:///"
    }

    function pathOf(url) {
        return decodeURIComponent(url.toString().replace(/^file:\/\//, ""))
    }

    // Une adresse file:// sûre pour un chemin (espaces, accents, #…)
    function fileUrl(path) {
        return "file://" + path.split("/").map(part => encodeURIComponent(part)).join("/")
    }

    // Pour comparer deux adresses, quel que soit leur encodage
    function plain(url) {
        return decodeURIComponent(url.toString()).replace(/\/$/, "")
    }

    // Ce qu'un disque a de libre : la somme de ses volumes ouverts
    function driveFree(drive) {
        let free = 0
        let known = false
        for (const volume of drive.volumes ?? []) {
            if (volume.mounted && volume.total > 0) {
                free += volume.total - volume.used
                known = true
            }
        }
        return known ? free : -1
    }

    function isKey(drive) {
        return drive.removable === true
    }

    // Les volumes d'un disque où l'on peut entrer
    function openableVolumes(drive) {
        return (drive.volumes ?? []).filter(volume => volume.hasFilesystem && !volume.hidden
            && volume.usage === "filesystem")
    }

    // Les lieux de tous les jours, sans les volumes que montre déjà la
    // rangée des disques
    readonly property var homePlaces: FileActions.places.filter(place => {
        if (place.udi)
            return false
        const icon = place.icon ?? ""
        return icon.startsWith("folder-") || icon.startsWith("user-") || place.url.toString() === "file:///"
    })

    readonly property var shownDrives: disks.drives.filter(drive => drive.kind !== "loop"
        && (drive.mediaAvailable || isKey(drive)))

    // Le lieu le plus proche qui contient `path` : un dossier de tous les
    // jours, ou un volume monté
    function placeFor(url) {
        const text = plain(url)
        let best = null
        const consider = (name, base) => {
            const root = plain(base)
            if ((text === root || text.startsWith(root + "/") || root === "file://")
                    && (!best || root.length > best.root.length))
                best = { name: name, root: root }
        }
        for (const place of homePlaces) {
            if (place.url.toString() !== FileActions.trashUrl.toString())
                consider(place.name, place.url)
        }
        for (const drive of disks.drives) {
            for (const volume of drive.volumes ?? []) {
                if (volume.mounted && volume.mountPoint && volume.mountPoint !== "/")
                    consider(volume.label || drive.name, fileUrl(volume.mountPoint))
            }
        }
        return best
    }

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
            const folder = level === "archive" ? parentOf(archiveUrl) : directory.folder.toString()
            if (directory.inTrash && level === "folder") {
                trail.push({ name: qsTr("Corbeille"), go: () => window.openFolder(FileActions.trashUrl) })
            } else if (folder.startsWith("file://")) {
                const place = placeFor(folder)
                let base = "file://"
                if (place) {
                    base = place.root
                    const root = fileUrl(place.root.slice(7) || "/")
                    trail.push({ name: place.name, go: () => window.openFolder(root) })
                }
                const rest = plain(folder).slice(base.length).split("/").filter(part => part !== "")
                let walked = base.slice(7)
                for (const part of rest) {
                    walked += "/" + part
                    const target = fileUrl(walked)
                    trail.push({ name: part, go: () => window.openFolder(target) })
                }
            } else {
                trail.push({ name: directory.title || folder, go: () => window.openFolder(folder) })
            }
            if (level === "archive") {
                trail.push({ name: nameOf(archiveUrl), go: () => browse.enter("") })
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
            return folderList.count === 0 ? qsTr("La corbeille est vide.")
                : qsTr("%1 · « vide la corbeille » efface tout.").arg(PlaceWords.things(folderList.count))
        const free = directory.local ? PlaceWords.free(directory.folder) : ""
        return [PlaceWords.things(folderList.count), free].filter(part => part !== "").join(" · ")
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
        const volumes = openableVolumes(drive)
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
            openFolder(fileUrl(volume.mountPoint))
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
                openFolder(parentOf(archiveUrl))
        } else if (level === "folder") {
            const place = placeFor(directory.folder)
            if (directory.inTrash || (place && plain(directory.folder) === place.root))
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
                rows.push({
                    type: trash ? "trash" : "place", kind: "lieu", place: true,
                    name: place.name, url: place.url,
                    info: trash ? qsTr("la corbeille")
                        : place.url.toString() === "file:///" ? qsTr("le système · %1").arg(PlaceWords.free(place.url))
                        : PlaceWords.things(PlaceWords.count(place.url)),
                })
            }
            for (const drive of shownDrives) {
                const key = isKey(drive)
                const free = driveFree(drive)
                rows.push({
                    type: "drive", kind: key ? "clé" : "disque", place: true,
                    name: drive.name || (key ? qsTr("Clé USB") : qsTr("Disque")), path: drive.path,
                    ejectable: drive.ejectable === true || drive.canPowerOff === true,
                    info: (key ? qsTr("une clé") : qsTr("un disque")) + " · "
                        + (free >= 0 ? qsTr("%1 libres").arg(disks.formatSize(free))
                            : key ? qsTr("pas ouverte") : disks.formatSize(drive.size)),
                })
            }
        } else if (level === "drive") {
            const drive = disks.drive(drivePath)
            for (const volume of openableVolumes(drive)) {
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
            const wanted = fold(filter)
            rows = rows.filter(row => fold(row.name).includes(wanted))
        }
        return rows
    }

    function verbsFor(thing) {
        if (inTrash)
            return [qsTr("restaure"), qsTr("supprime")]
        switch (thing.type) {
        case "place":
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
                browse.extract(parentOf(archiveUrl), [thing.path], false)
            else
                startExtract(thing.url)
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
            usb.chooseImage(pathOf(thing.url))
            openSheet("write", "")
        } else if (word === qsTr("formate")) {
            openSheet("format", thing.path)
        }
    }

    // ============================================================
    // Les archives qu'on crée ou qu'on extrait, sous leur rangée
    // ============================================================

    property var jobs: ({})
    property int jobTick: 0

    function progressFor(url) {
        jobTick
        const job = jobs[url.toString()]
        return job ? Math.max(0.03, job.progress) : -1
    }

    function track(key, job) {
        const next = Object.assign({}, jobs)
        next[key] = job
        jobs = next
        job.progressChanged.connect(() => ++jobTick)
        job.done.connect((message, folder) => finishJob(key, message, false))
        job.failed.connect(message => finishJob(key, message, true))
    }

    function finishJob(key, message, error) {
        const job = jobs[key]
        const next = Object.assign({}, jobs)
        delete next[key]
        jobs = next
        say(message, error)
        if (job)
            job.destroy(500)
    }

    function startCompress(urls) {
        if (urls.length === 0)
            return
        const job = jobComponent.createObject(window)
        job.stage(urls)
        const folder = parentOf(urls[0])
        const name = PlaceWords.freeName(folder, job.suggestedName(), ".zip")
        track(urls[0].toString(), job)
        job.createArchive(folder, name, "zip")
        say(qsTr("Je compresse %1…").arg(urls.length === 1 ? nameOf(urls[0]) : qsTr("%n chose(s)", "", urls.length)))
    }

    function startExtract(url) {
        const job = jobComponent.createObject(window)
        track(url.toString(), job)
        job.archiveChanged.connect(() => {
            if (job.hasArchive && !job.busy)
                job.extractHere()
        })
        job.passwordRequested.connect(() => passwordDialog.ask(job))
        job.open(url)
        say(qsTr("J’extrais %1…").arg(nameOf(url)))
    }

    Component {
        id: jobComponent

        ArchiveSession {}
    }

    // ============================================================
    // Les modèles
    // ============================================================

    DirectoryModel {
        id: directory

        onLocationChanged: {
            window.selectedRows = new Set()
            window.anchorRow = -1
            window.cursorRow = -1
            folderList.positionViewAtBeginning()
        }
        onModelReset: window.selectedRows = new Set()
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
            if (window.inTrash)
                directory.reload()
        }
        function onArchiveRequested(mode, urls) {
            if (mode === "compress")
                window.startCompress(urls)
            else
                window.startExtract(urls[0])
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
                            window.openFolder(window.fileUrl(volume.mountPoint))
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
            startCompress(initialJobFiles)
        } else if (initialJob === "extract") {
            openFolder(initialFolder)
            if (initialJobFiles.length > 0)
                startExtract(initialJobFiles[0])
        } else if (initialThing !== "") {
            openFolder(initialFolder)
            const thing = fileUrl(initialThing)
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
        const selection = new Set(toggle ? selectedRows : [])
        if (extend) {
            if (anchorRow < 0)
                anchorRow = row
            for (let i = Math.min(anchorRow, row); i <= Math.max(anchorRow, row); ++i)
                selection.add(i)
        } else {
            anchorRow = row
            if (toggle && selection.has(row))
                selection.delete(row)
            else
                selection.add(row)
        }
        cursorRow = row
        selectedRows = selection
        surface.forceActiveFocus()
    }

    function selectAll() {
        const selection = new Set()
        for (let i = 0; i < folderList.count; ++i)
            selection.add(i)
        selectedRows = selection
    }

    // La chose sous le curseur clavier, ou la seule sélectionnée
    function currentThing() {
        const item = cursorRow >= 0 ? list.itemAtIndex(cursorRow) : null
        return item ? item.thing : null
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
        onActivated: deleteDialog.ask(window.selectedUrls, window.selectedUrls.length === 1 ? window.nameOf(window.selectedUrls[0]) : "")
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

    NMenu {
        id: appMenu

        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        NMenuItem {
            text: qsTr("Nouveau dossier")
            enabled: window.fileFolder && !FileActions.busy
            onTriggered: nameDialog.ask("folder", directory.folder, "")
        }
        NMenuItem {
            text: qsTr("Nouveau fichier")
            enabled: window.fileFolder && !FileActions.busy
            onTriggered: nameDialog.ask("file", directory.folder, "")
        }
        NMenuItem {
            text: qsTr("Coller")
            enabled: window.fileFolder && FileActions.canPaste && FileActions.canStartTransfer
            onTriggered: FileActions.paste(directory.folder)
        }
        NMenuItem {
            text: qsTr("Annuler la dernière action")
            enabled: FileActions.canUndo
            onTriggered: FileActions.undo()
        }
        NMenuItem {
            text: qsTr("Trier par date")
            enabled: window.level === "folder"
            checkable: true
            checked: directory.sortColumn === DirectoryModel.Modified
            onTriggered: directory.sortBy(checked ? DirectoryModel.Modified : DirectoryModel.Name, checked)
        }
        NMenuItem {
            text: qsTr("Montrer les fichiers cachés")
            enabled: window.level === "folder"
            checkable: true
            checked: directory.showHidden
            onTriggered: directory.showHidden = checked
        }
        NMenuItem {
            text: qsTr("Aller à…")
            onTriggered: goDialog.open()
        }
        NMenuItem {
            text: qsTr("Se connecter à un serveur…")
            onTriggered: serverDialog.open()
        }
        NMenuItem {
            text: qsTr("Ouvrir un terminal ici")
            enabled: window.level === "folder" && directory.local
            onTriggered: FileActions.openTerminal(directory.folder)
        }
        NMenuItem {
            text: qsTr("Transferts en cours (%1)").arg(FileActions.transfers.length)
            visible: FileActions.transfers.length > 0
            height: visible ? implicitHeight : 0
            onTriggered: transfersDialog.open()
        }
        NMenuItem {
            text: qsTr("Ouvrir les clés en les branchant")
            checkable: true
            checked: FileActions.autoMount
            onTriggered: FileActions.autoMount = checked
        }
        NMenuItem {
            text: qsTr("Vider la corbeille")
            onTriggered: emptyTrashDialog.open()
        }
    }

    // Le clic droit : le nom de la chose, puis ses verbes
    Popup {
        id: thingMenu

        property var thing: null
        property var words: []

        function show(thing, x, y, source) {
            this.thing = thing
            words = thing ? window.menuVerbsFor(thing) : window.backgroundVerbs()
            const at = source.mapToItem(window.contentItem, x, y)
            this.x = Math.min(at.x, window.contentItem.width - width - 8)
            this.y = Math.min(at.y, window.contentItem.height - implicitHeight - 8)
            open()
        }

        parent: window.contentItem
        width: 220
        padding: 8
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        background: Rectangle {
            radius: Theme.radiusMenu
            color: Theme.panelColor
            border.color: Theme.lineColor
        }

        contentItem: Column {
            spacing: 0

            Text {
                width: parent.width
                leftPadding: 8
                rightPadding: 8
                bottomPadding: 6
                textFormat: Text.PlainText
                elide: Text.ElideMiddle
                text: thingMenu.thing ? thingMenu.thing.name : qsTr("ici")
                color: Theme.subtleTextColor
                font.pixelSize: Theme.fontSmall
            }

            Repeater {
                model: thingMenu.words

                delegate: NMenuItem {
                    required property string modelData

                    width: parent.width
                    text: modelData
                    onClicked: {
                        thingMenu.close()
                        if (thingMenu.thing)
                            window.act(modelData, thingMenu.thing)
                        else
                            window.backgroundAct(modelData)
                    }
                }
            }
        }
    }

    function backgroundVerbs() {
        if (level !== "folder")
            return level === "archive" ? [qsTr("extrais tout ici")] : [qsTr("actualise")]
        if (inTrash)
            return [qsTr("vide la corbeille")]
        return [qsTr("nouveau dossier"), qsTr("colle"),
            directory.sortColumn === DirectoryModel.Modified ? qsTr("trie par nom") : qsTr("trie par date"),
            qsTr("ouvre un terminal ici")]
    }

    function backgroundAct(word) {
        if (word === qsTr("nouveau dossier"))
            nameDialog.ask("folder", directory.folder, "")
        else if (word === qsTr("colle"))
            FileActions.paste(directory.folder)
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
            onTapped: eventPoint => thingMenu.show(null, eventPoint.position.x, eventPoint.position.y, surface)
        }
        TapHandler {
            acceptedButtons: Qt.LeftButton
            onTapped: {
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
            anchors.fill: parent
            anchors.leftMargin: window.width < 700 ? 28 : 56
            anchors.rightMargin: window.width < 700 ? 28 : 56
            anchors.topMargin: 24
            anchors.bottomMargin: 18
            spacing: 0

            // Le fil d'Ariane, en grand : les lieux traversés pâlissent
            Flow {
                Layout.fillWidth: true
                Layout.bottomMargin: 4
                spacing: 0

                Repeater {
                    model: window.crumbs

                    delegate: Row {
                        id: crumb

                        required property var modelData
                        required property int index
                        readonly property bool last: index === window.crumbs.length - 1

                        Text {
                            visible: crumb.index > 0
                            anchors.baseline: crumbName.baseline
                            text: "  ›  "
                            color: Theme.subtleTextColor
                            font.pixelSize: 18
                        }
                        Text {
                            id: crumbName

                            textFormat: Text.PlainText
                            text: crumb.modelData.name
                            color: crumb.last ? Theme.textColor
                                : crumbHover.hovered ? Theme.mutedTextColor : Theme.subtleTextColor
                            font.pixelSize: 30
                            font.weight: Font.Light

                            Behavior on color {
                                ColorAnimation { duration: Theme.motionNormal }
                            }

                            HoverHandler {
                                id: crumbHover
                                enabled: !crumb.last
                                cursorShape: Qt.PointingHandCursor
                            }
                            TapHandler {
                                enabled: !crumb.last
                                onTapped: crumb.modelData.go()
                            }
                        }
                    }
                }
            }

            Text {
                Layout.fillWidth: true
                Layout.bottomMargin: window.filter !== "" ? 6 : 26
                textFormat: Text.PlainText
                elide: Text.ElideRight
                text: window.whereText
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontBody
            }

            Text {
                Layout.fillWidth: true
                Layout.bottomMargin: 12
                visible: window.filter !== "" && window.sheet === ""
                textFormat: Text.PlainText
                text: qsTr("« %1 »  · Échap pour tout revoir").arg(window.filter)
                color: Theme.accentColor
                font.pixelSize: Theme.fontSmall + 1
            }

            Item {
            id: rowsArea

            Layout.fillWidth: true
            Layout.fillHeight: true

            // Les rangées d'un dossier
            ListView {
                id: folderList

                width: Math.min(parent.width, 840)
                height: parent.height
                leftMargin: 8
                visible: window.level === "folder" && window.sheet === ""
                clip: true
                model: window.level === "folder" ? directory : null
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
                            return directory.local ? PlaceWords.things(PlaceWords.count(fileUrl)) : ""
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
                    progress: window.progressFor(fileUrl)
                    renaming: window.renamingUrl === fileUrl.toString()
                    gutter: directory.hasPictures
                    picture: directory.hasPictures && kind === "image"
                    preview: filePreview

                    // La vignette n'est préparée que pour les rangées affichées
                    Component.onCompleted: if (picture) directory.requestPreview(fileUrl)
                    onPictureChanged: if (picture) directory.requestPreview(fileUrl)
                    Component.onDestruction: directory.cancelPreviewRequest(fileUrl)

                    onOpened: window.open(thing)
                    onPicked: modifiers => window.pick(index, modifiers)
                    onVerb: word => window.act(word, thing)
                    onMenuRequested: (x, y) => {
                        if (!window.selectedRows.has(index))
                            window.pick(index, Qt.NoModifier)
                        thingMenu.show(thing, x, y, fileRow)
                    }
                    onDragRequested: {
                        if (!window.selectedRows.has(index))
                            window.pick(index, Qt.NoModifier)
                        window.startDrag(thing)
                    }
                    onRenamed: text => {
                        window.renamingUrl = ""
                        if (text.trim() !== "" && text !== fileName)
                            FileActions.rename(fileUrl, text.trim())
                        surface.forceActiveFocus()
                    }
                    onRenameCancelled: {
                        window.renamingUrl = ""
                        surface.forceActiveFocus()
                    }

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

            // Les rangées des autres lieux : racine, disque, archive
            ListView {
                id: itemList

                width: Math.min(parent.width, 840)
                height: parent.height
                leftMargin: 8
                visible: window.level !== "folder" && window.sheet === ""
                clip: true
                model: window.items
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
                    onMenuRequested: (x, y) => thingMenu.show(modelData, x, y, itemRow)
                }
            }

            // Rien ici
            Text {
                width: Math.min(parent.width, 840)
                visible: window.sheet === "" && window.list.count === 0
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

            // Ce que Lieux vient de faire
            Text {
                Layout.fillWidth: true
                Layout.topMargin: 10
                textFormat: Text.PlainText
                elide: Text.ElideRight
                opacity: window.notice !== "" ? 1 : 0
                text: window.notice
                color: window.noticeIsError ? Theme.dangerColor : Theme.mutedTextColor
                font.pixelSize: Theme.fontSmall + 1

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

    NDialog {
        id: nameDialog

        property string operation: "folder"
        property url target

        function ask(operation, target, name) {
            this.operation = operation
            this.target = target
            nameField.text = name
            open()
        }

        anchors.centerIn: parent
        width: Math.min(parent.width - 28, 385)
        modal: true
        title: operation === "file" ? qsTr("Nouveau fichier") : qsTr("Nouveau dossier")
        standardButtons: Dialog.Ok | Dialog.Cancel
        onOpened: {
            nameField.forceActiveFocus()
            nameField.selectAll()
        }
        onAccepted: {
            if (operation === "file")
                FileActions.createFile(target, nameField.text)
            else
                FileActions.createFolder(target, nameField.text)
        }
        onClosed: surface.forceActiveFocus()
        contentItem: NTextField {
            id: nameField

            placeholderText: qsTr("Nom")
            Accessible.name: placeholderText
            onAccepted: nameDialog.accept()
        }
    }

    NDialog {
        id: goDialog

        anchors.centerIn: parent
        width: Math.min(parent.width - 28, 450)
        modal: true
        title: qsTr("Aller à…")
        standardButtons: Dialog.Open | Dialog.Cancel
        onOpened: {
            goField.text = window.level === "folder" ? (directory.local ? directory.path : directory.folder.toString()) : ""
            goField.forceActiveFocus()
            goField.selectAll()
        }
        onAccepted: {
            const where = goField.text.trim()
            if (where === "")
                return
            window.resetView()
            window.level = "folder"
            if (!directory.openPath(where))
                window.say(qsTr("Impossible d’ouvrir « %1 ».").arg(where), true)
        }
        onClosed: surface.forceActiveFocus()
        contentItem: NTextField {
            id: goField

            placeholderText: qsTr("/chemin, ~/Documents, smb://…")
            Accessible.name: qsTr("Adresse")
            onAccepted: goDialog.accept()
        }
    }

    NDialog {
        id: serverDialog

        anchors.centerIn: parent
        width: Math.min(parent.width - 28, 450)
        modal: true
        title: qsTr("Se connecter à un serveur")
        standardButtons: Dialog.Open | Dialog.Cancel
        onOpened: serverField.forceActiveFocus()
        onAccepted: {
            const location = serverField.text.trim()
            serverField.clear()
            if (/^(smb|sftp):\/\//i.test(location)) {
                window.resetView()
                window.level = "folder"
                directory.openPath(location)
            } else {
                window.say(qsTr("Saisissez une adresse qui commence par smb:// ou sftp://."), true)
            }
        }
        onClosed: surface.forceActiveFocus()
        contentItem: NTextField {
            id: serverField

            placeholderText: "smb://serveur/partage"
            Accessible.name: qsTr("Adresse SMB ou SFTP")
            onAccepted: serverDialog.accept()
        }
    }

    NDialog {
        id: passwordDialog

        property var session: null

        function ask(session) {
            this.session = session
            passwordField.text = ""
            open()
        }

        anchors.centerIn: parent
        width: Math.min(parent.width - 28, 385)
        modal: true
        title: qsTr("Archive protégée")
        standardButtons: Dialog.Ok | Dialog.Cancel
        onOpened: passwordField.forceActiveFocus()
        onAccepted: session?.retryWithPassword(passwordField.text)
        onRejected: {
            if (session && session !== browse)
                session.cancel()
        }
        onClosed: surface.forceActiveFocus()
        contentItem: NTextField {
            id: passwordField

            echoMode: TextInput.Password
            placeholderText: qsTr("Mot de passe")
            Accessible.name: placeholderText
            onAccepted: passwordDialog.accept()
        }
    }

    NDialog {
        id: deleteDialog

        property var targets: []
        property string itemName

        function ask(urls, name) {
            if (urls.length === 0)
                return
            targets = urls
            itemName = name
            open()
        }

        anchors.centerIn: parent
        width: Math.min(parent.width - 28, 420)
        modal: true
        title: qsTr("Supprimer définitivement")
        standardButtons: Dialog.Ok | Dialog.Cancel
        onOpened: {
            standardButton(Dialog.Ok).text = qsTr("Supprimer")
            standardButton(Dialog.Cancel).forceActiveFocus()
        }
        onAccepted: {
            const urls = targets
            targets = []
            FileActions.deletePermanently(urls)
        }
        onRejected: targets = []
        onClosed: surface.forceActiveFocus()
        // Mesuré une fois ouvert : fermé, sa largeur nulle ferait boucler la hauteur
        contentItem: Item {
            implicitHeight: deleteDialog.visible ? deleteText.implicitHeight : 0

            Text {
                id: deleteText

                width: parent.width
                textFormat: Text.PlainText
                text: deleteDialog.targets.length === 1
                    ? qsTr("Supprimer définitivement « %1 » ? Cette action est irréversible.").arg(deleteDialog.itemName)
                    : qsTr("Supprimer définitivement %n élément(s) ? Cette action est irréversible.", "", deleteDialog.targets.length)
                color: Theme.textColor
                wrapMode: Text.WordWrap
            }
        }
    }

    NDialog {
        id: emptyTrashDialog

        anchors.centerIn: parent
        width: Math.min(parent.width - 28, 385)
        modal: true
        title: qsTr("Vider la corbeille")
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: FileActions.emptyTrash()
        onClosed: surface.forceActiveFocus()
        // Mesuré une fois ouvert : fermé, sa largeur nulle ferait boucler la hauteur
        contentItem: Item {
            implicitHeight: emptyTrashDialog.visible ? emptyText.implicitHeight : 0

            Text {
                id: emptyText

                width: parent.width
                text: qsTr("Supprimer définitivement tous les éléments de la corbeille ?")
                color: Theme.textColor
                wrapMode: Text.WordWrap
            }
        }
    }

    NDialog {
        id: transfersDialog

        anchors.centerIn: parent
        width: Math.min(parent.width - 28, 540)
        modal: true
        title: qsTr("Transferts en cours")
        standardButtons: Dialog.Close

        Connections {
            target: FileActions
            function onTransfersChanged() {
                if (FileActions.transfers.length === 0)
                    transfersDialog.close()
            }
        }
        contentItem: ListView {
            id: transferList

            implicitHeight: Math.min(contentHeight, 220)
            clip: true
            spacing: 12
            model: FileActions.transfers.length
            ScrollBar.vertical: NScrollBar {}
            delegate: RowLayout {
                id: transferRow

                required property int index
                readonly property var transfer: FileActions.transfers[index]
                width: transferList.width
                spacing: 12

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Text {
                        Layout.fillWidth: true
                        text: transferRow.transfer?.label ?? ""
                        textFormat: Text.PlainText
                        color: Theme.textColor
                        elide: Text.ElideMiddle
                    }
                    ProgressBar {
                        Layout.fillWidth: true
                        to: 100
                        value: Math.max(0, transferRow.transfer?.percent ?? 0)
                        indeterminate: (transferRow.transfer?.percent ?? -1) < 0
                        Accessible.name: transferRow.transfer?.label ?? ""
                    }
                }
                NButton {
                    text: qsTr("annuler")
                    enabled: transferRow.transfer?.cancellable ?? false
                    Accessible.name: qsTr("Annuler %1").arg(transferRow.transfer?.label ?? "")
                    onClicked: FileActions.cancelTransfer(transferRow.transfer.id)
                }
            }
        }
    }
}
