#include "fileactions.h"

// Copier, couper, coller, déposer : les transferts en cours et leur suite

#include "collation.h"
#include "filelocation.h"
#include "fileactions_p.h"

#include <KIO/AskUserActionInterface>
#include <KIO/CopyJob>
#include <KIO/FileUndoManager>
#include <KIO/JobUiDelegateFactory>
#include <KIO/StatJob>

#include <QClipboard>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMimeData>
#include <QSet>

#include <algorithm>
#include <memory>
#include <utility>

namespace {
const auto CutSelection = QStringLiteral("application/x-kde-cutselection");

bool sameFileSystem(const QUrl &a, const QUrl &b)
{
    const int defaultPort = a.scheme() == QStringLiteral("sftp") ? 22 : 445;
    return a.scheme() == b.scheme() && a.host() == b.host() && a.port(defaultPort) == b.port(defaultPort);
}

QUrl canonicalFolder(const QUrl &url)
{
    const QString path = url.isLocalFile() ? QFileInfo(url.toLocalFile()).canonicalFilePath() : QString();
    return path.isEmpty() ? url : QUrl::fromLocalFile(path);
}

QString comparablePath(const QUrl &url)
{
    if (url.isLocalFile()) {
        const QFileInfo info(url.toLocalFile());
        if (info.isSymLink())
            return QDir(info.dir().canonicalPath()).filePath(info.fileName());
        const QString canonical = info.canonicalFilePath();
        return canonical.isEmpty() ? QDir::cleanPath(url.toLocalFile()) : canonical;
    }
    const QString path = QDir::cleanPath(url.path().isEmpty() ? QStringLiteral("/") : url.path());
    return url.scheme() == QStringLiteral("smb") ? path.toCaseFolded() : path;
}

bool containsPath(const QString &parent, const QString &child)
{
    return parent == child || child.startsWith(parent.endsWith(QLatin1Char('/')) ? parent : parent + QLatin1Char('/'));
}
}

bool FileActions::canPaste() const
{
    const auto *mime = QGuiApplication::clipboard()->mimeData();
    return mime && mime->hasUrls();
}

bool FileActions::busy() const { return m_busy || m_undoing || !m_transfers.isEmpty(); }
bool FileActions::canStartTransfer() const { return !m_busy && !m_undoing; }

QVariantList FileActions::transfers() const
{
    QVariantList result;
    for (auto it = m_transfers.cbegin(); it != m_transfers.cend(); ++it) {
        const auto *job = it->job;
        const bool knownSize = job->totalAmount(KJob::Bytes) || job->totalAmount(KJob::Files)
            || job->totalAmount(KJob::Directories);
        result.append(QVariantMap {
            { QStringLiteral("id"), it.key() },
            { QStringLiteral("label"), it->label },
            { QStringLiteral("percent"), knownSize ? int(job->percent()) : -1 },
            { QStringLiteral("cancellable"), job->capabilities().testFlag(KJob::Killable) },
        });
    }
    return result;
}

void FileActions::cancelTransfer(int id)
{
    const auto it = m_transfers.constFind(id);
    if (it != m_transfers.cend() && it->job->capabilities().testFlag(KJob::Killable))
        it->job->kill(KJob::EmitResult);
}

void FileActions::copyToClipboard(const QList<QUrl> &urls, bool cut)
{
    const auto sources = fileSources(urls);
    if (sources.isEmpty())
        return;
    auto *mime = new QMimeData;
    mime->setUrls(sources);
    mime->setData(CutSelection, cut ? "1" : "0");
    QGuiApplication::clipboard()->setMimeData(mime);
    if (sources.size() == 1)
        emit finished(cut ? tr("Élément coupé.") : tr("Élément copié."));
    else
        emit finished(cut ? tr("%n élément(s) coupé(s).", "", int(sources.size()))
                          : tr("%n élément(s) copié(s).", "", int(sources.size())));
}

void FileActions::paste(const QUrl &folder)
{
    if (!canStartTransfer() || !isFileLocation(folder) || !canPaste())
        return;

    const auto *mime = QGuiApplication::clipboard()->mimeData();
    const auto sources = fileSources(mime->urls());
    if (sources.isEmpty()) {
        emit failed(tr("Seuls les fichiers locaux et les partages SMB ou SFTP sont pris en charge."));
        return;
    }
    const bool cut = mime->data(CutSelection) == "1";
    startTransfer(sources, folder, cut, cut ? std::optional<quint64>(m_clipboardRevision) : std::nullopt);
}

void FileActions::updateCutClipboard(const QList<QUrl> &sources, quint64 revision)
{
    if (revision != m_clipboardRevision)
        return;

    struct Check {
        QSet<QUrl> moved;
        int pending = 0;
    };
    const auto check = std::make_shared<Check>();
    const auto finish = [this, check, sources, revision] {
        if (check->pending || check->moved.isEmpty() || revision != m_clipboardRevision)
            return;
        QList<QUrl> remaining;
        for (const auto &url : sources) {
            if (!check->moved.contains(url))
                remaining.append(url);
        }
        auto *clipboard = QGuiApplication::clipboard();
        if (remaining.isEmpty()) {
            clipboard->clear();
        } else {
            auto *mime = new QMimeData;
            mime->setUrls(remaining);
            mime->setData(CutSelection, "1");
            clipboard->setMimeData(mime);
        }
    };

    for (const auto &url : sources) {
        if (url.isLocalFile()) {
            const QFileInfo info(url.toLocalFile());
            if (!info.exists() && !info.isSymLink())
                check->moved.insert(url);
        } else {
            ++check->pending;
            auto *stat = KIO::stat(url, KIO::StatJob::SourceSide, KIO::StatBasic, KIO::HideProgressInfo);
            stat->addMetaData(QStringLiteral("no-auth-prompt"), QStringLiteral("true"));
            connect(stat, &KJob::result, this, [check, finish, url](KJob *job) {
                if (job->error() == KIO::ERR_DOES_NOT_EXIST)
                    check->moved.insert(url);
                --check->pending;
                finish();
            });
        }
    }
    finish();
}

QByteArray FileActions::uriList(const QList<QUrl> &urls) const
{
    QMimeData mime;
    mime.setUrls(fileSources(urls));
    return mime.data(QStringLiteral("text/uri-list"));
}

bool FileActions::canDrop(const QList<QUrl> &urls, const QUrl &folder) const
{
    if (!canStartTransfer() || !isFileLocation(folder) || fileSources(urls).isEmpty())
        return false;
    if (folder.isLocalFile() && !QFileInfo(folder.toLocalFile()).isDir())
        return false;
    const QUrl target = canonicalFolder(folder);
    const QString destination = comparablePath(target);
    for (const auto &url : urls) {
        if (!sameFileSystem(url, folder))
            continue;
        const QString path = comparablePath(url);
        if (path == comparablePath(fileChild(target, url.fileName())) || containsPath(path, destination))
            return false;
    }
    return !transferOverlaps(urls, folder);
}

bool FileActions::drop(const QList<QUrl> &urls, const QUrl &folder, Qt::DropAction action)
{
    if (action != Qt::CopyAction && action != Qt::MoveAction)
        return false;
    const auto sources = fileSources(urls);
    return canDrop(sources, folder) && startTransfer(sources, folder, action == Qt::MoveAction);
}

bool FileActions::transferOverlaps(const QList<QUrl> &sources, const QUrl &folder) const
{
    auto paths = sources;
    paths.append(canonicalFolder(folder));
    for (const auto &transfer : std::as_const(m_transfers)) {
        for (const auto &path : paths) {
            for (const auto &active : transfer.paths) {
                if (!sameFileSystem(path, active))
                    continue;
                const QString a = comparablePath(path);
                const QString b = comparablePath(active);
                if (containsPath(a, b) || containsPath(b, a))
                    return true;
            }
        }
    }
    return false;
}

bool FileActions::startTransfer(const QList<QUrl> &sources, const QUrl &folder, bool move,
                                std::optional<quint64> clipboardRevision)
{
    if (transferOverlaps(sources, folder)) {
        emit failed(tr("Un transfert utilise déjà ce dossier ou ces éléments."));
        return false;
    }
    if (folder.isLocalFile() && !QFileInfo(folder.toLocalFile()).isDir()) {
        emit failed(tr("Le dossier de destination n’est plus accessible."));
        return false;
    }
    const QUrl target = canonicalFolder(folder);
    const QString destination = comparablePath(target);
    if (std::any_of(sources.cbegin(), sources.cend(), [&](const QUrl &source) {
            return sameFileSystem(source, folder) && containsPath(comparablePath(source), destination);
        })) {
        emit failed(tr("Un dossier ne peut pas être transféré dans lui-même."));
        return false;
    }
    const int id = ++m_nextTransfer;
    auto paths = sources;
    paths.append(target);
    const QString label = move ? tr("Déplacement vers %1") : tr("Copie vers %1");
    m_transfers.insert(id, {nullptr, std::move(paths), label.arg(folder.toDisplayString(QUrl::PreferLocalFile))});

    if (folder.isLocalFile()) {
        performTransfer(id, sources, folder, move, clipboardRevision);
    } else {
        auto *stat = KIO::stat(folder, KIO::StatJob::DestinationSide, KIO::StatBasic, KIO::HideProgressInfo);
        setJobDelegate(stat);
        m_transfers[id].job = stat;
        connect(stat, &KJob::result, this, [this, stat, id, sources, folder, move, clipboardRevision] {
            if (stat->error()) {
                removeTransfer(id);
                reportResult(stat, {});
            } else if (!stat->statResult().isDir()) {
                removeTransfer(id);
                emit failed(tr("La destination n’est pas un dossier."));
            } else {
                performTransfer(id, sources, folder, move, clipboardRevision);
                emit transfersChanged();
            }
        });
    }
    emit busyChanged();
    emit undoChanged();
    emit transfersChanged();
    return true;
}

void FileActions::performTransfer(int id, const QList<QUrl> &sources, const QUrl &folder, bool move,
                                   std::optional<quint64> clipboardRevision)
{
    auto *job = move ? KIO::move(sources, folder, KIO::HideProgressInfo)
                     : KIO::copy(sources, folder, KIO::HideProgressInfo);
    recordTransfer(job);
    m_transfers[id].job = job;
    connect(job, &KJob::percentChanged, this, &FileActions::transfersChanged);
    connect(job, &KJob::totalAmountChanged, this, &FileActions::transfersChanged);
    connect(job, &KJob::result, this, [this, id, move, sources, clipboardRevision](KJob *completed) {
        if (clipboardRevision)
            updateCutClipboard(sources, *clipboardRevision);
        removeTransfer(id);
        reportResult(completed, move ? tr("Déplacement terminé.") : tr("Copie terminée."));
    });
}

void FileActions::removeTransfer(int id)
{
    m_transfers.remove(id);
    emit transfersChanged();
    emit busyChanged();
    emit undoChanged();
}

void FileActions::recordTransfer(KIO::CopyJob *job)
{
    setJobDelegate(job);
    auto *manager = KIO::FileUndoManager::self();
    // Le gestionnaire KIO ne conserve pas le contenu remplacé par un écrasement.
    if (auto *handler = KIO::delegateExtension<KIO::AskUserActionInterface *>(job)) {
        connect(handler, &KIO::AskUserActionInterface::askUserRenameResult, job,
                [job](KIO::RenameDialog_Result result, const QUrl &, KJob *requester) {
            if (requester == job && (result == KIO::Result_Overwrite || result == KIO::Result_OverwriteAll
                    || result == KIO::Result_OverwriteWhenOlder))
                job->setProperty("replacedDestination", true);
        });
    }
    const auto previous = std::make_shared<quint64>();
    connect(job, &KJob::result, this, [manager, previous] { *previous = manager->currentCommandSerialNumber(); });
    manager->recordCopyJob(job);
    connect(job, &KJob::result, this, [this, manager, previous](KJob *completed) {
        const auto serial = manager->currentCommandSerialNumber();
        if (serial != *previous && completed->property("replacedDestination").toBool())
            m_nonReversible.insert(serial);
    });
}
