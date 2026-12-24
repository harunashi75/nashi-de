import QtQuick
import NashiArchive
import NashiPlaces

// Les archives qu'on crée ou qu'on extrait, sous leur rangée : on continue à se
// promener pendant ce temps
Item {
    id: archives

    signal said(string message, bool error)
    signal passwordRequested(var job)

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
        said(message, error)
        if (job)
            job.destroy(500)
    }

    function compress(urls) {
        if (urls.length === 0)
            return
        const job = jobComponent.createObject(archives)
        job.stage(urls)
        const folder = PlaceLogic.parentOf(urls[0])
        const name = PlaceWords.freeName(folder, job.suggestedName(), ".zip")
        track(urls[0].toString(), job)
        job.createArchive(folder, name, "zip")
        said(qsTr("Je compresse %1…").arg(urls.length === 1 ? PlaceLogic.nameOf(urls[0]) : qsTr("%n chose(s)", "", urls.length)), false)
    }

    function extract(url) {
        const job = jobComponent.createObject(archives)
        track(url.toString(), job)
        job.archiveChanged.connect(() => {
            if (job.hasArchive && !job.busy)
                job.extractHere()
        })
        job.passwordRequested.connect(() => passwordRequested(job))
        job.open(url)
        said(qsTr("J’extrais %1…").arg(PlaceLogic.nameOf(url)), false)
    }

    Component {
        id: jobComponent

        ArchiveSession {}
    }
}
