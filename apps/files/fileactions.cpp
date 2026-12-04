#include "fileactions.h"

#include <KApplicationTrader>
#include <KConfig>
#include <KConfigGroup>
#include <KService>
#include <KIO/ApplicationLauncherJob>
#include <KIO/CopyJob>
#include <KIO/EmptyTrashJob>
#include <KIO/JobUiDelegateExtension>
#include <KIO/JobUiDelegateFactory>
#include <KIO/MkdirJob>
#include <KIO/OpenUrlJob>
#include <KIO/RestoreJob>
#include <Solid/Device>
#include <Solid/DeviceNotifier>
#include <Solid/StorageAccess>
#include <Solid/StorageVolume>

#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMimeDatabase>
#include <QRegularExpression>
#include <QMimeData>
#include <QProcess>
#include <QSet>
#include <QStandardPaths>

#include <algorithm>

namespace {
const auto CutSelection = QStringLiteral("application/x-kde-cutselection");

QList<QUrl> localSources(const QList<QUrl> &urls)
{
    QList<QUrl> sources;
    QSet<QUrl> seen;
    for (const QUrl &url : urls) {
        if (!url.isLocalFile() || !QDir::isAbsolutePath(url.toLocalFile()))
            return {};
        if (!seen.contains(url)) {
            seen.insert(url);
            sources.append(url);
        }
    }
    return sources;
}
}

FileActions::FileActions(QObject *parent)
    : QObject(parent)
{
    // Nashi conserve dans le presse-papiers les éléments coupés que le transfert laisse en place.
    KIO::setDefaultJobUiDelegateExtension(nullptr);
    connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, this, [this] {
        ++m_clipboardRevision;
        emit clipboardChanged();
    });
    auto *devices = Solid::DeviceNotifier::instance();
    connect(devices, &Solid::DeviceNotifier::deviceAdded, this, &FileActions::refreshPlaces);
    connect(devices, &Solid::DeviceNotifier::deviceRemoved, this, &FileActions::refreshPlaces);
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

    const auto devices = Solid::Device::listFromType(Solid::DeviceInterface::StorageAccess);
    for (const auto &device : devices) {
        const auto *access = device.as<Solid::StorageAccess>();
        if (!access)
            continue;
        connect(access, &Solid::StorageAccess::accessibilityChanged, this, &FileActions::refreshPlaces,
                Qt::UniqueConnection);
        if (!access->isAccessible() || access->isIgnored())
            continue;
        const auto *volume = device.as<Solid::StorageVolume>();
        const QString label = volume && !volume->label().isEmpty() ? volume->label() : device.description();
        add(label.isEmpty() ? access->filePath() : label, device.icon(), access->filePath());
    }
    if (m_places != places) {
        m_places = std::move(places);
        emit placesChanged();
    }
}

bool FileActions::canPaste() const
{
    const auto *mime = QGuiApplication::clipboard()->mimeData();
    return mime && mime->hasUrls();
}

bool FileActions::busy() const { return m_busy; }
QString FileActions::transferLabel() const { return m_transferLabel; }

int FileActions::transferPercent() const
{
    if (!m_transfer || (!m_transfer->totalAmount(KJob::Bytes) && !m_transfer->totalAmount(KJob::Files)
                        && !m_transfer->totalAmount(KJob::Directories)))
        return -1;
    return m_transfer->percent();
}

bool FileActions::transferCancellable() const
{
    return m_transfer && m_transfer->capabilities().testFlag(KJob::Killable);
}

void FileActions::cancelTransfer()
{
    if (transferCancellable())
        m_transfer->kill(KJob::EmitResult);
}

void FileActions::openFile(const QUrl &url)
{
    if (!url.isLocalFile() && url.scheme() != trashUrl().scheme())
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
        return QString::localeAwareCompare(a->name(), b->name()) < 0;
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
    if (m_busy || !folder.isLocalFile())
        return;
    if (!validName(name)) {
        emit failed(tr("Ce nom de dossier est invalide."));
        return;
    }
    const QUrl destination = QUrl::fromLocalFile(QDir(folder.toLocalFile()).filePath(name));
    track(KIO::mkdir(destination), tr("Dossier créé."));
}

void FileActions::createFile(const QUrl &folder, const QString &name)
{
    if (m_busy || !folder.isLocalFile())
        return;
    if (!validName(name)) {
        emit failed(tr("Ce nom de fichier est invalide."));
        return;
    }
    QFile file(QDir(folder.toLocalFile()).filePath(name));
    if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        emit failed(tr("Impossible de créer « %1 » (%2).").arg(name, file.errorString()));
        return;
    }
    file.close();
    emit finished(tr("Fichier créé."));
}

void FileActions::rename(const QUrl &url, const QString &name)
{
    if (m_busy || !url.isLocalFile())
        return;
    if (!validName(name)) {
        emit failed(tr("Ce nom est invalide."));
        return;
    }
    const QFileInfo source(url.toLocalFile());
    if (source.fileName() == name)
        return;
    const QUrl destination = QUrl::fromLocalFile(source.dir().filePath(name));
    track(KIO::moveAs(url, destination, KIO::HideProgressInfo), tr("Élément renommé."));
}

void FileActions::trash(const QList<QUrl> &urls)
{
    const auto sources = localSources(urls);
    if (m_busy || sources.isEmpty())
        return;
    auto *job = KIO::trash(sources, KIO::HideProgressInfo);
    connect(job, &KJob::result, this, &FileActions::trashChanged);
    track(job, sources.size() == 1 ? tr("Élément mis à la corbeille.")
                                   : tr("%1 éléments mis à la corbeille.").arg(sources.size()));
}

void FileActions::restore(const QList<QUrl> &urls)
{
    if (m_busy || urls.isEmpty())
        return;
    const auto topLevelTrashItem = [this](const QUrl &url) {
        const QString path = url.path();
        return url.scheme() == trashUrl().scheme() && path.startsWith(QLatin1Char('/'))
            && path.size() > 1 && !path.mid(1).contains(QLatin1Char('/'));
    };
    if (!std::all_of(urls.cbegin(), urls.cend(), topLevelTrashItem))
        return;
    auto *job = KIO::restoreFromTrash(urls, KIO::HideProgressInfo);
    connect(job, &KJob::result, this, &FileActions::trashChanged);
    track(job, urls.size() == 1 ? tr("Élément restauré.") : tr("Éléments restaurés."));
}

void FileActions::emptyTrash()
{
    if (m_busy)
        return;
    auto *job = KIO::emptyTrash();
    connect(job, &KJob::result, this, &FileActions::trashChanged);
    track(job, tr("Corbeille vidée."));
}

void FileActions::copyToClipboard(const QList<QUrl> &urls, bool cut)
{
    const auto sources = localSources(urls);
    if (sources.isEmpty())
        return;
    auto *mime = new QMimeData;
    mime->setUrls(sources);
    mime->setData(CutSelection, cut ? "1" : "0");
    QGuiApplication::clipboard()->setMimeData(mime);
    if (sources.size() == 1)
        emit finished(cut ? tr("Élément coupé.") : tr("Élément copié."));
    else
        emit finished(cut ? tr("%1 éléments coupés.").arg(sources.size())
                          : tr("%1 éléments copiés.").arg(sources.size()));
}

void FileActions::paste(const QUrl &folder)
{
    if (m_busy || !folder.isLocalFile() || !canPaste())
        return;

    auto *clipboard = QGuiApplication::clipboard();
    const auto *mime = clipboard->mimeData();
    const auto sources = localSources(mime->urls());
    if (sources.isEmpty()) {
        emit failed(tr("Seuls les fichiers et dossiers locaux peuvent être collés ici."));
        return;
    }

    const bool cut = mime->data(CutSelection) == "1";
    auto *job = cut ? KIO::move(sources, folder, KIO::HideProgressInfo)
                    : KIO::copy(sources, folder, KIO::HideProgressInfo);

    if (cut) {
        const quint64 requestedRevision = m_clipboardRevision;
        connect(job, &KJob::result, this, [this, clipboard, requestedRevision, sources] {
            if (requestedRevision != m_clipboardRevision)
                return;
            QList<QUrl> remaining;
            for (const auto &url : sources) {
                const QFileInfo info(url.toLocalFile());
                if (info.exists() || info.isSymLink())
                    remaining.append(url);
            }
            if (remaining.isEmpty())
                clipboard->clear();
            else if (remaining.size() != sources.size()) {
                auto *mime = new QMimeData;
                mime->setUrls(remaining);
                mime->setData(CutSelection, "1");
                clipboard->setMimeData(mime);
            }
        });
    }
    trackTransfer(job, cut);
}

QByteArray FileActions::uriList(const QList<QUrl> &urls) const
{
    QMimeData mime;
    mime.setUrls(localSources(urls));
    return mime.data(QStringLiteral("text/uri-list"));
}

bool FileActions::canDrop(const QList<QUrl> &urls, const QUrl &folder) const
{
    if (m_busy || !folder.isLocalFile() || urls.isEmpty())
        return false;
    const QFileInfo directory(folder.toLocalFile());
    if (!directory.isDir())
        return false;
    const QString destination = directory.canonicalFilePath();
    if (destination.isEmpty())
        return false;
    for (const QUrl &url : urls) {
        if (!url.isLocalFile() || !QDir::isAbsolutePath(url.toLocalFile()))
            return false;
        const QFileInfo source(url.toLocalFile());
        if (source.dir().canonicalPath() == destination)
            return false;
        if (source.isDir() && !source.isSymLink()) {
            const QString path = source.canonicalFilePath();
            const QString prefix = path.endsWith(QLatin1Char('/')) ? path : path + QLatin1Char('/');
            if (destination == path || destination.startsWith(prefix))
                return false;
        }
    }
    return true;
}

bool FileActions::drop(const QList<QUrl> &urls, const QUrl &folder, Qt::DropAction action)
{
    if (action != Qt::CopyAction && action != Qt::MoveAction)
        return false;
    const auto sources = localSources(urls);
    if (!canDrop(sources, folder))
        return false;
    const bool move = action == Qt::MoveAction;
    auto *job = move ? KIO::move(sources, folder, KIO::HideProgressInfo)
                     : KIO::copy(sources, folder, KIO::HideProgressInfo);
    trackTransfer(job, move);
    return true;
}

void FileActions::trackTransfer(KJob *job, bool move)
{
    job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingDisabled, nullptr));
    m_transfer = job;
    m_transferLabel = move ? tr("Déplacement en cours…") : tr("Copie en cours…");
    connect(job, &KJob::percentChanged, this, &FileActions::transferChanged);
    connect(job, &KJob::totalAmountChanged, this, &FileActions::transferChanged);
    track(job, move ? tr("Déplacement terminé.") : tr("Copie terminée."));
    emit transferChanged();
}

void FileActions::track(KJob *job, const QString &message)
{
    m_busy = true;
    connect(job, &KJob::result, this, [this, message](KJob *completed) {
        m_busy = false;
        if (m_transfer == completed) {
            m_transfer = nullptr;
            m_transferLabel.clear();
            emit transferChanged();
        }
        emit busyChanged();
        if (completed->error() == KJob::KilledJobError || completed->error() == KIO::ERR_USER_CANCELED)
            emit finished(tr("Opération annulée."));
        else if (completed->error())
            emit failed(completed->errorString());
        else
            emit finished(message);
    });
    emit busyChanged();
}
