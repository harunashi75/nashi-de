#include "fileactions.h"

// Les disques, les clés et les téléphones : les lieux, les ouvrir, les éjecter

#include "collation.h"
#include "filelocation.h"
#include "fileactions_p.h"

#include <KConfig>
#include <KConfigGroup>
#include <Solid/Device>
#include <Solid/DeviceNotifier>
#include <Solid/GenericInterface>
#include <Solid/OpticalDrive>
#include <Solid/StorageAccess>
#include <Solid/StorageVolume>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDir>
#include <QFileInfo>
#include <QSet>
#include <QStandardPaths>

#include <algorithm>
#include <utility>

namespace {
const auto UDisks = QStringLiteral("org.freedesktop.UDisks2");
const auto BlockPath = QStringLiteral("/org/freedesktop/UDisks2/block_devices/");
const auto DrivePath = QStringLiteral("/org/freedesktop/UDisks2/drives/");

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
    if (group.isEntryImmutable("AutoMount") || !group.syncNow()) {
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
                    qWarning().noquote() << "Lieux:" << reply.errorMessage();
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
        for (const auto &known : std::as_const(m_places)) {
            const auto volume = known.toMap();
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
