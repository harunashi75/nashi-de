#include "fileactions.h"
#include "collation.h"
#include "fileactions_p.h"
#include "filelocation.h"

#include <KApplicationTrader>
#include <KConfig>
#include <KService>
#include <KIO/ApplicationLauncherJob>
#include <KIO/CopyJob>
#include <KIO/DeleteJob>
#include <KIO/EmptyTrashJob>
#include <KIO/FileUndoManager>
#include <KIO/JobUiDelegate>
#include <KIO/MkdirJob>
#include <KIO/OpenUrlJob>
#include <KIO/RestoreJob>
#include <KIO/StoredTransferJob>
#include <Solid/DeviceNotifier>

#include <QClipboard>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMimeDatabase>
#include <QRegularExpression>
#include <QProcess>
#include <QPointer>
#include <QSet>
#include <QStandardPaths>

#include <algorithm>
#include <utility>

namespace {

// KIO doit avoir une extension pour l’annulation. Files gère lui-même le
// presse-papiers pour conserver les éléments qu’un déplacement a ignorés.
class ClipboardNeutralDelegate final : public KIO::JobUiDelegate
{
public:
    KIO::ClipboardUpdater *createClipboardUpdater(KIO::Job *, ClipboardUpdaterMode) override { return nullptr; }
    void updateUrlInClipboard(const QUrl &, const QUrl &) override {}
};

class UndoFeedback final : public KIO::FileUndoManager::UiInterface
{
public:
    explicit UndoFeedback(std::function<void(const QString &)> report) : m_report(std::move(report))
    {
        setShowProgressInfo(false);
    }

    void jobError(KIO::Job *job) override { m_report(job->errorString()); }

private:
    std::function<void(const QString &)> m_report;
};

}

FileActions::FileActions(QObject *parent)
    : QObject(parent)
    , m_conflicts(new FileConflicts(this))
{
    static auto *clipboardDelegate = new ClipboardNeutralDelegate;
    clipboardDelegate->setParent(qApp);
    KIO::setDefaultJobUiDelegateExtension(clipboardDelegate);
    auto *undoManager = KIO::FileUndoManager::self();
    connect(undoManager, &KIO::FileUndoManager::undoTextChanged, this, &FileActions::undoChanged);
    connect(undoManager, &KIO::FileUndoManager::undoJobFinished, this, [this] {
        if (!m_undoing)
            return;
        m_undoing = false;
        emit busyChanged();
        emit undoChanged();
        emit trashChanged();
    });
    connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, this, [this] {
        ++m_clipboardRevision;
        emit clipboardChanged();
    });
    auto *devices = Solid::DeviceNotifier::instance();
    connect(devices, &Solid::DeviceNotifier::deviceAdded, this, &FileActions::refreshPlaces);
    connect(devices, &Solid::DeviceNotifier::deviceRemoved, this, &FileActions::refreshPlaces);
    m_configWatcher = KConfigWatcher::create(filesConfig());
    connect(m_configWatcher.data(), &KConfigWatcher::configChanged, this, &FileActions::readAutoMount);
    readAutoMount();
    refreshPlaces();
}

QUrl FileActions::home() const
{
    return QUrl::fromLocalFile(QDir::homePath());
}

QUrl FileActions::trashUrl() const
{
    return QUrl(QStringLiteral("trash:/"));
}

FileConflicts *FileActions::conflicts() const { return m_conflicts; }

// Conflits et erreurs passent par la boîte de dialogue de Files.
void FileActions::setJobDelegate(KJob *job) const
{
    job->setUiDelegate(m_conflicts->createJobDelegate());
}

bool FileActions::canUndo() const
{
    const auto *manager = KIO::FileUndoManager::self();
    return !busy() && manager->isUndoAvailable() && !m_nonReversible.contains(manager->currentCommandSerialNumber());
}

void FileActions::undo()
{
    if (!canUndo())
        return;
    auto *manager = KIO::FileUndoManager::self();
    manager->setUiInterface(new UndoFeedback([guard = QPointer<FileActions>(this)](const QString &error) {
        if (!guard)
            return;
        QMetaObject::invokeMethod(guard, [guard, error] {
            if (!guard)
                return;
            guard->m_undoing = false;
            emit guard->busyChanged();
            emit guard->undoChanged();
            emit guard->failed(error);
        }, Qt::QueuedConnection);
    }));
    m_undoing = true;
    emit busyChanged();
    emit undoChanged();
    manager->undo();
}

void FileActions::openFile(const QUrl &url)
{
    if (!isFileLocation(url) && url.scheme() != trashUrl().scheme())
        return;
    auto *job = new KIO::OpenUrlJob(url);
    job->setRunExecutables(false);
    connect(job, &KJob::result, this, [this](KJob *completed) {
        if (completed->error())
            emit failed(completed->errorString());
    });
    job->start();
}

QVariantList FileActions::applicationsFor(const QUrl &url) const
{
    QVariantList applications;
    QSet<QString> seen;
    const auto add = [&](const KService::Ptr &service, bool recommended) {
        if (!service->isApplication() || service->noDisplay() || seen.contains(service->storageId()))
            return;
        seen.insert(service->storageId());
        applications.append(QVariantMap {
            { QStringLiteral("id"), service->storageId() },
            { QStringLiteral("name"), service->name() },
            { QStringLiteral("icon"), service->icon() },
            { QStringLiteral("recommended"), recommended },
        });
    };
    const auto offers = KApplicationTrader::queryByMimeType(QMimeDatabase().mimeTypeForUrl(url).name());
    for (const auto &service : offers)
        add(service, true);

    auto others = KService::allServices();
    std::sort(others.begin(), others.end(), [](const KService::Ptr &a, const KService::Ptr &b) {
        return Nashi::compareNames(a->name(), b->name()) < 0;
    });
    for (const auto &service : std::as_const(others))
        add(service, false);
    return applications;
}

void FileActions::openWith(const QUrl &url, const QString &application, bool remember)
{
    if (!url.isLocalFile() && url.scheme() != trashUrl().scheme())
        return;
    const auto service = KService::serviceByStorageId(application);
    if (!service) {
        emit failed(tr("Cette application n’est plus disponible."));
        return;
    }
    if (remember)
        rememberApplication(url, application);
    auto *job = new KIO::ApplicationLauncherJob(service, this);
    job->setUrls({url});
    connect(job, &KJob::result, this, [this](KJob *completed) {
        if (completed->error() && completed->error() != KIO::ERR_USER_CANCELED
            && completed->error() != KJob::KilledJobError) {
            emit failed(completed->errorString());
        }
    });
    job->start();
}

// Association écrite comme dans Réglages > Applications par défaut
void FileActions::rememberApplication(const QUrl &url, const QString &application)
{
    const QString desktop = qEnvironmentVariable("XDG_CURRENT_DESKTOP").section(QLatin1Char(':'), 0, 0).toLower();
    static const QRegularExpression valid(QStringLiteral("^[a-z0-9_-]+$"));
    const QString file = valid.match(desktop).hasMatch() ? desktop + QStringLiteral("-mimeapps.list")
                                                         : QStringLiteral("mimeapps.list");
    KConfig config(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QLatin1Char('/') + file,
                   KConfig::SimpleConfig);
    auto defaults = config.group(QStringLiteral("Default Applications"));
    const QString type = QMimeDatabase().mimeTypeForUrl(url).name();
    auto values = defaults.readXdgListEntry(type);
    values.removeAll(application);
    values.prepend(application);
    defaults.writeXdgListEntry(type, values);
    if (defaults.isEntryImmutable(type) || !config.syncNow()) {
        config.markAsClean();
        emit failed(tr("Impossible d’enregistrer l’application par défaut."));
        return;
    }
    QProcess::startDetached(QStringLiteral("kbuildsycoca6"), {});
}

void FileActions::openTerminal(const QUrl &folder)
{
    if (!folder.isLocalFile() || !QFileInfo(folder.toLocalFile()).isDir())
        return;
    const QDir executableDir(QCoreApplication::applicationDirPath());
    QString program = executableDir.filePath(QStringLiteral("nashi-terminal"));
    if (!QFileInfo(program).isExecutable())
        program = executableDir.filePath(QStringLiteral("../terminal/nashi-terminal"));
    if (!QFileInfo(program).isExecutable())
        program = QStringLiteral(NASHI_TERMINAL_BIN);
    if (!QProcess::startDetached(program, { QStringLiteral("--workdir"), folder.toLocalFile() }))
        emit failed(tr("Impossible d’ouvrir Nashi Terminal."));
}

bool FileActions::validName(const QString &name)
{
    return !name.trimmed().isEmpty() && name != QStringLiteral(".") && name != QStringLiteral("..")
        && !name.contains(QLatin1Char('/')) && !name.contains(QChar::Null);
}

void FileActions::createFolder(const QUrl &folder, const QString &name)
{
    if (busy() || !isFileLocation(folder))
        return;
    if (!validName(name)) {
        emit failed(tr("Ce nom de dossier est invalide."));
        return;
    }
    const auto destination = fileChild(folder, name);
    auto *job = KIO::mkdir(destination);
    KIO::FileUndoManager::self()->recordJob(KIO::FileUndoManager::Mkdir, {}, destination, job);
    track(job, tr("Dossier créé."));
}

void FileActions::createFile(const QUrl &folder, const QString &name)
{
    if (busy() || !isFileLocation(folder))
        return;
    if (!validName(name)) {
        emit failed(tr("Ce nom de fichier est invalide."));
        return;
    }
    const auto destination = fileChild(folder, name);
    auto *job = KIO::storedPut(QByteArray(), destination, -1, KIO::HideProgressInfo);
    setJobDelegate(job);
    KIO::FileUndoManager::self()->recordJob(KIO::FileUndoManager::Put, {}, destination, job);
    track(job, tr("Fichier créé."));
}

void FileActions::rename(const QUrl &url, const QString &name)
{
    if (busy() || !isFileLocation(url))
        return;
    if (!validName(name)) {
        emit failed(tr("Ce nom est invalide."));
        return;
    }
    if (url.fileName() == name)
        return;
    const QUrl destination = fileChild(url.adjusted(QUrl::RemoveFilename), name);
    auto *job = KIO::moveAs(url, destination, KIO::HideProgressInfo);
    recordTransfer(job);
    track(job, tr("Élément renommé."));
}

void FileActions::trash(const QList<QUrl> &urls)
{
    const auto sources = fileSources(urls, true);
    if (busy() || sources.isEmpty())
        return;
    auto *job = KIO::trash(sources, KIO::HideProgressInfo);
    setJobDelegate(job);
    KIO::FileUndoManager::self()->recordJob(KIO::FileUndoManager::Trash, sources, trashUrl(), job);
    connect(job, &KJob::result, this, &FileActions::trashChanged);
    track(job, sources.size() == 1 ? tr("Élément mis à la corbeille.")
                                   : tr("%n élément(s) mis à la corbeille.", "", int(sources.size())));
}

void FileActions::deletePermanently(const QList<QUrl> &urls)
{
    const auto deletable = [](const QUrl &url) {
        return (isFileLocation(url) || (url.scheme() == QStringLiteral("trash") && url.authority().isEmpty()
            && !url.hasQuery() && !url.hasFragment())) && url.isValid()
            && url.path().startsWith(QLatin1Char('/')) && QDir::cleanPath(url.path()) != QStringLiteral("/");
    };
    if (busy() || urls.isEmpty() || !std::all_of(urls.cbegin(), urls.cend(), deletable))
        return;
    auto *job = KIO::del(urls, KIO::HideProgressInfo);
    setJobDelegate(job);
    connect(job, &KJob::result, this, &FileActions::trashChanged);
    track(job, urls.size() == 1 ? tr("Élément supprimé définitivement.")
                                : tr("Éléments supprimés définitivement."));
}

void FileActions::restore(const QList<QUrl> &urls)
{
    if (busy() || urls.isEmpty())
        return;
    const auto topLevelTrashItem = [this](const QUrl &url) {
        const QString path = url.path();
        return url.scheme() == trashUrl().scheme() && path.startsWith(QLatin1Char('/'))
            && path.size() > 1 && !path.mid(1).contains(QLatin1Char('/'));
    };
    if (!std::all_of(urls.cbegin(), urls.cend(), topLevelTrashItem))
        return;
    auto *job = KIO::restoreFromTrash(urls, KIO::HideProgressInfo);
    setJobDelegate(job);
    connect(job, &KJob::result, this, &FileActions::trashChanged);
    track(job, urls.size() == 1 ? tr("Élément restauré.") : tr("Éléments restaurés."));
}

bool FileActions::trashEmpty()
{
    return KConfig(QStringLiteral("trashrc"), KConfig::SimpleConfig)
        .group(QStringLiteral("Status")).readEntry("Empty", true);
}

void FileActions::emptyTrash()
{
    if (busy())
        return;
    auto *job = KIO::emptyTrash();
    connect(job, &KJob::result, this, &FileActions::trashChanged);
    track(job, tr("Corbeille vidée."));
}

bool FileActions::isArchive(const QUrl &url) const
{
    if (!url.isLocalFile())
        return false;
    static const QSet<QString> types {
        QStringLiteral("application/zip"), QStringLiteral("application/x-7z-compressed"),
        QStringLiteral("application/vnd.rar"), QStringLiteral("application/x-rar"),
        QStringLiteral("application/x-tar"), QStringLiteral("application/x-compressed-tar"),
        QStringLiteral("application/x-bzip-compressed-tar"), QStringLiteral("application/x-xz-compressed-tar"),
        QStringLiteral("application/x-zstd-compressed-tar"), QStringLiteral("application/x-lzma-compressed-tar"),
        QStringLiteral("application/x-cpio"), QStringLiteral("application/gzip"),
        QStringLiteral("application/x-bzip"), QStringLiteral("application/x-xz"),
    };
    return types.contains(QMimeDatabase().mimeTypeForFile(url.toLocalFile(), QMimeDatabase::MatchExtension).name());
}

void FileActions::extractArchive(const QUrl &url)
{
    if (isArchive(url))
        emit archiveRequested(QStringLiteral("extract"), {url});
}

void FileActions::compress(const QList<QUrl> &urls)
{
    const auto sources = fileSources(urls, true);
    if (!sources.isEmpty())
        emit archiveRequested(QStringLiteral("compress"), sources);
}

void FileActions::track(KJob *job, const QString &message)
{
    m_busy = true;
    connect(job, &KJob::result, this, [this, message](KJob *completed) {
        m_busy = false;
        emit busyChanged();
        emit undoChanged();
        reportResult(completed, message);
    });
    emit busyChanged();
    emit undoChanged();
}

void FileActions::reportResult(KJob *job, const QString &message)
{
    if (job->error() == KJob::KilledJobError || job->error() == KIO::ERR_USER_CANCELED)
        emit finished(tr("Opération annulée."));
    else if (job->error())
        emit failed(job->errorString());
    else
        emit finished(message);
}
