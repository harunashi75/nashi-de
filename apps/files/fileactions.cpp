#include "fileactions.h"
#include "collation.h"
#include "filelocation.h"

#include <KApplicationTrader>
#include <KConfig>
#include <KConfigGroup>
#include <KService>
#include <KSharedConfig>
#include <KIO/ApplicationLauncherJob>
#include <KIO/AskUserActionInterface>
#include <KIO/CopyJob>
#include <KIO/DeleteJob>
#include <KIO/EmptyTrashJob>
#include <KIO/FileUndoManager>
#include <KIO/JobUiDelegate>
#include <KIO/JobUiDelegateExtension>
#include <KIO/JobUiDelegateFactory>
#include <KIO/MkdirJob>
#include <KIO/OpenUrlJob>
#include <KIO/RestoreJob>
#include <KIO/StatJob>
#include <KIO/StoredTransferJob>
#include <Solid/Device>
#include <Solid/DeviceNotifier>
#include <Solid/GenericInterface>
#include <Solid/OpticalDrive>
#include <Solid/StorageAccess>
#include <Solid/StorageVolume>

#include <QApplication>
#include <QClipboard>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMimeDatabase>
#include <QRegularExpression>
#include <QMimeData>
#include <QProcess>
#include <QPointer>
#include <QSet>
#include <QStandardPaths>

#include <algorithm>
#include <memory>
#include <utility>

namespace {
const auto CutSelection = QStringLiteral("application/x-kde-cutselection");
const auto UDisks = QStringLiteral("org.freedesktop.UDisks2");
const auto BlockPath = QStringLiteral("/org/freedesktop/UDisks2/block_devices/");
const auto DrivePath = QStringLiteral("/org/freedesktop/UDisks2/drives/");

KSharedConfig::Ptr filesConfig()
{
    return KSharedConfig::openConfig(QStringLiteral("nashifilesrc"), KConfig::SimpleConfig);
}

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

QString ejectMethod(const Solid::Device &drive)
{
    const auto *properties = drive.as<Solid::GenericInterface>();
    if (!properties || !drive.udi().startsWith(DrivePath))
        return {};
    const bool ejectable = properties->property(QStringLiteral("Ejectable")).toBool();
    if (drive.is<Solid::OpticalDrive>()
        || (ejectable && properties->property(QStringLiteral("MediaRemovable")).toBool()))
        return QStringLiteral("Eject");
    if (properties->property(QStringLiteral("CanPowerOff")).toBool())
        return QStringLiteral("PowerOff");
    if (ejectable)
        return QStringLiteral("Eject");
    return {};
}

QList<QUrl> fileSources(const QList<QUrl> &urls, bool localOnly = false)
{
    QList<QUrl> sources;
    QSet<QUrl> seen;
    for (const QUrl &url : urls) {
        if (!isFileLocation(url) || (localOnly && !url.isLocalFile()))
            return {};
        if (!seen.contains(url)) {
            seen.insert(url);
            sources.append(url);
        }
    }
    return sources;
}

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

QVariantList FileActions::places() const { return m_places; }
bool FileActions::storageBusy() const { return m_storageBusy; }
bool FileActions::autoMount() const { return m_autoMount; }

void FileActions::readAutoMount()
{
    const bool enabled = KConfigGroup(filesConfig(), "Devices").readEntry("AutoMount", false);
    if (m_autoMount != enabled) {
        m_autoMount = enabled;
        emit autoMountChanged();
    }
}

void FileActions::setAutoMount(bool enabled)
{
    if (autoMount() == enabled)
        return;
    const auto config = filesConfig();
    KConfigGroup group(config, "Devices");
    group.writeEntry("AutoMount", enabled, KConfig::Persistent | KConfig::Notify);
    if (group.isEntryImmutable("AutoMount") || !group.sync()) {
        config->markAsClean();
        config->reparseConfiguration();
        emit autoMountChanged();
        emit failed(tr("Impossible d’enregistrer le montage automatique."));
    }
    readAutoMount();
}

void FileActions::startAutoMountMonitor()
{
    m_newDeviceTimer.setSingleShot(true);
    m_newDeviceTimer.setInterval(350);
    auto *notifier = Solid::DeviceNotifier::instance();
    connect(notifier, &Solid::DeviceNotifier::deviceAdded, this, [this](const QString &udi) {
        if (m_autoMount && udi.startsWith(BlockPath)) {
            m_newDevices.insert(udi);
            m_newDeviceTimer.start();
        }
    });
    connect(notifier, &Solid::DeviceNotifier::deviceRemoved, this, [this](const QString &udi) {
        m_newDevices.remove(udi);
    });
    connect(&m_newDeviceTimer, &QTimer::timeout, this, &FileActions::autoMountNewDevices);
}

void FileActions::autoMountNewDevices()
{
    const auto added = std::exchange(m_newDevices, {});
    if (!m_autoMount)
        return;
    refreshPlaces();
    for (const auto &entry : std::as_const(m_places)) {
        const auto place = entry.toMap();
        const QString udi = place.value(QStringLiteral("udi")).toString();
        if (added.contains(udi) && !place.value(QStringLiteral("mounted")).toBool()) {
            callStorage(udi, QStringLiteral("Filesystem"), QStringLiteral("Mount"),
                        [](const QDBusMessage &reply) {
                if (reply.type() == QDBusMessage::ErrorMessage)
                    qWarning().noquote() << "Nashi Files:" << reply.errorMessage();
            }, false);
        }
    }
}

void FileActions::refreshPlaces()
{
    QVariantList places;
    QSet<QUrl> seen;
    auto addUrl = [&](const QString &name, const QString &icon, const QUrl &url) {
        if (seen.contains(url))
            return;
        seen.insert(url);
        places.append(QVariantMap {
            { QStringLiteral("name"), name },
            { QStringLiteral("icon"), icon },
            { QStringLiteral("url"), url },
        });
    };
    const auto add = [&](const QString &name, const QString &icon, const QString &path) {
        if (QFileInfo(path).isDir())
            addUrl(name, icon, QUrl::fromLocalFile(QDir::cleanPath(path)));
    };
    add(tr("Accueil"), QStringLiteral("user-home-symbolic"), QDir::homePath());
    add(tr("Documents"), QStringLiteral("folder-documents-symbolic"), QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation));
    add(tr("Images"), QStringLiteral("folder-pictures-symbolic"), QStandardPaths::writableLocation(QStandardPaths::PicturesLocation));
    add(tr("Musique"), QStringLiteral("folder-music-symbolic"), QStandardPaths::writableLocation(QStandardPaths::MusicLocation));
    add(tr("Téléchargements"), QStringLiteral("folder-download-symbolic"), QStandardPaths::writableLocation(QStandardPaths::DownloadLocation));
    add(tr("Bureau"), QStringLiteral("user-desktop-symbolic"), QStandardPaths::writableLocation(QStandardPaths::DesktopLocation));
    add(tr("Vidéos"), QStringLiteral("folder-videos-symbolic"), QStandardPaths::writableLocation(QStandardPaths::MoviesLocation));
    add(tr("Système de fichiers"), QStringLiteral("drive-harddisk-symbolic"), QDir::rootPath());
    addUrl(tr("Corbeille"), QStringLiteral("user-trash-symbolic"), trashUrl());

    QSet<QUrl> mountedPaths;
    const auto devices = Solid::Device::listFromType(Solid::DeviceInterface::StorageAccess);
    for (const auto &device : devices) {
        const auto *access = device.as<Solid::StorageAccess>();
        if (!access)
            continue;
        connect(access, &Solid::StorageAccess::accessibilityChanged, this, &FileActions::refreshPlaces,
                Qt::UniqueConnection);
        const auto *volume = device.as<Solid::StorageVolume>();
        const auto *properties = device.as<Solid::GenericInterface>();
        const auto parent = device.parent();
        const auto *drive = parent.as<Solid::StorageDrive>();
        const QString path = access->filePath();
        const bool mounted = access->isAccessible() && !path.isEmpty();
        const bool external = drive && (drive->isRemovable() || drive->isHotpluggable());
        // isIgnored() also considers the mount path, which is empty before mounting.
        const bool managed = device.udi().startsWith(BlockPath) && external && properties && volume
            && volume->usage() == Solid::StorageVolume::FileSystem
            && !properties->property(QStringLiteral("HintIgnore")).toBool()
            && !properties->property(QStringLiteral("UserspaceMountOptions")).toStringList().contains(QStringLiteral("x-gdu.hide"))
            && (!mounted || (path != QDir::rootPath()
                && (!properties->property(QStringLiteral("HintSystem")).toBool() || !access->isIgnored())));
        const QString label = volume && !volume->label().isEmpty() ? volume->label() : device.description();
        if (!managed) {
            if (mounted && !access->isIgnored())
                add(label.isEmpty() ? path : label, device.icon(), path);
            continue;
        }

        const QUrl url = mounted ? QUrl::fromLocalFile(QDir::cleanPath(path)) : QUrl();
        if (mounted)
            mountedPaths.insert(url);
        places.append(QVariantMap {
            { QStringLiteral("name"), label.isEmpty() ? tr("Volume amovible") : label },
            { QStringLiteral("icon"), device.icon() },
            { QStringLiteral("url"), url },
            { QStringLiteral("udi"), device.udi() },
            { QStringLiteral("drive"), parent.udi() },
            { QStringLiteral("mounted"), mounted },
            { QStringLiteral("ejectMethod"), ejectMethod(parent) },
        });
    }
    if (m_places != places) {
        const auto previous = std::exchange(m_places, std::move(places));
        emit placesChanged();
        for (const auto &entry : previous) {
            const auto place = entry.toMap();
            const auto url = place.value(QStringLiteral("url")).toUrl();
            if (place.value(QStringLiteral("mounted")).toBool() && !mountedPaths.contains(url))
                emit mountRemoved(url);
        }
    }
}

void FileActions::callStorage(const QString &path, const QString &interface, const QString &method,
                             std::function<void(const QDBusMessage &)> done, bool interactive)
{
    // Le démontage Solid peut aussi couper le disque après avoir démonté un volume.
    auto request = QDBusMessage::createMethodCall(UDisks, path, UDisks + QLatin1Char('.') + interface, method);
    request.setInteractiveAuthorizationAllowed(interactive);
    QVariantMap options;
    if (!interactive)
        options.insert(QStringLiteral("auth.no_user_interaction"), true);
    request << options;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(request), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [watcher, done = std::move(done)] {
        watcher->deleteLater();
        done(watcher->reply());
    });
}

void FileActions::finishDeviceAction(const QString &error)
{
    refreshPlaces();
    m_storageBusy = false;
    emit storageBusyChanged();
    if (!error.isEmpty())
        emit failed(error);
}

void FileActions::manageDevice(const QString &udi, DeviceAction action)
{
    if (m_storageBusy || udi.isEmpty())
        return;
    if (action != MountDevice && busy()) {
        emit failed(tr("Attendez la fin des opérations de fichiers avant de retirer le support."));
        return;
    }
    refreshPlaces();
    const auto entry = std::find_if(m_places.cbegin(), m_places.cend(), [&](const QVariant &place) {
        return place.toMap().value(QStringLiteral("udi")).toString() == udi;
    });
    if (entry == m_places.cend()) {
        emit failed(tr("Ce volume n’est plus disponible."));
        return;
    }
    const auto place = entry->toMap();
    const QString name = place.value(QStringLiteral("name")).toString();
    const QString drive = place.value(QStringLiteral("drive")).toString();
    const QString eject = place.value(QStringLiteral("ejectMethod")).toString();
    const bool mounted = place.value(QStringLiteral("mounted")).toBool();
    if (action == MountDevice && mounted) {
        emit deviceMounted(place.value(QStringLiteral("url")).toUrl());
        return;
    }
    if ((action == UnmountDevice && !mounted) || (action == EjectDevice && eject.isEmpty()))
        return;

    m_storageBusy = true;
    emit storageBusyChanged();
    if (action == EjectDevice) {
        QList<QVariantMap> mountedVolumes;
        for (const auto &entry : std::as_const(m_places)) {
            const auto volume = entry.toMap();
            if (volume.value(QStringLiteral("drive")).toString() == drive
                && volume.value(QStringLiteral("mounted")).toBool())
                mountedVolumes.append(volume);
        }
        // Démonter les montages imbriqués avant leur parent.
        std::sort(mountedVolumes.begin(), mountedVolumes.end(), [](const QVariantMap &a, const QVariantMap &b) {
            return a.value(QStringLiteral("url")).toUrl().path().size() > b.value(QStringLiteral("url")).toUrl().path().size();
        });
        QStringList volumes;
        for (const auto &volume : std::as_const(mountedVolumes))
            volumes.append(volume.value(QStringLiteral("udi")).toString());
        ejectDevice(drive, eject, volumes, name);
        return;
    }

    const bool mount = action == MountDevice;
    callStorage(udi, QStringLiteral("Filesystem"), mount ? QStringLiteral("Mount") : QStringLiteral("Unmount"),
                [this, mount, name](const QDBusMessage &reply) {
        if (reply.type() == QDBusMessage::ErrorMessage) {
            finishDeviceAction((mount ? tr("Impossible de monter « %1 » (%2).")
                                      : tr("Impossible de démonter « %1 » (%2).")).arg(name, reply.errorMessage()));
            return;
        }
        if (mount) {
            const QString path = reply.arguments().value(0).toString();
            finishDeviceAction(path.isEmpty() ? tr("Le point de montage de « %1 » est introuvable.").arg(name) : QString());
            if (!path.isEmpty())
                emit deviceMounted(QUrl::fromLocalFile(path));
        } else {
            finishDeviceAction();
            emit finished(tr("« %1 » a été démonté.").arg(name));
        }
    });
}

void FileActions::ejectDevice(const QString &drive, const QString &method, QStringList volumes, const QString &name)
{
    const bool unmount = !volumes.isEmpty();
    const QString path = unmount ? volumes.takeFirst() : drive;
    callStorage(path, unmount ? QStringLiteral("Filesystem") : QStringLiteral("Drive"),
                unmount ? QStringLiteral("Unmount") : method,
                [this, drive, method, volumes = std::move(volumes), name, unmount](const QDBusMessage &reply) {
        if (reply.type() == QDBusMessage::ErrorMessage) {
            finishDeviceAction(tr("Impossible d’éjecter le disque de « %1 » (%2).").arg(name, reply.errorMessage()));
        } else if (unmount) {
            ejectDevice(drive, method, volumes, name);
        } else {
            finishDeviceAction();
            emit finished(tr("Vous pouvez retirer le disque de « %1 » en toute sécurité.").arg(name));
        }
    });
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
    if (defaults.isEntryImmutable(type) || !config.sync()) {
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

void FileActions::emptyTrash()
{
    if (busy())
        return;
    auto *job = KIO::emptyTrash();
    connect(job, &KJob::result, this, &FileActions::trashChanged);
    track(job, tr("Corbeille vidée."));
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
    if (!isArchive(url))
        return;
    runArchive({QStringLiteral("--extract-here"), QStringLiteral("--"), url.toLocalFile()},
               QFileInfo(url.toLocalFile()).absolutePath());
}

void FileActions::compress(const QList<QUrl> &urls)
{
    const auto sources = fileSources(urls, true);
    if (sources.isEmpty())
        return;
    QStringList arguments {QStringLiteral("--compress"), QStringLiteral("--")};
    for (const auto &url : sources)
        arguments.append(url.toLocalFile());
    runArchive(arguments, QFileInfo(sources.first().toLocalFile()).absolutePath());
}

void FileActions::runArchive(const QStringList &arguments, const QString &directory)
{
    // Nashi Archive : à côté de Files (installé ou dossier de compilation), sinon dans le PATH
    const QDir here(QCoreApplication::applicationDirPath());
    QString program = QStandardPaths::findExecutable(QStringLiteral("nashi-archive"),
                                                     {here.absolutePath(), here.filePath(QStringLiteral("../archive"))});
    if (program.isEmpty())
        program = QStandardPaths::findExecutable(QStringLiteral("nashi-archive"));
    if (program.isEmpty() || !QProcess::startDetached(program, arguments, directory))
        emit failed(tr("Impossible d’ouvrir Nashi Archive."));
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
