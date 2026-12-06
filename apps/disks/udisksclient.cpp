#include "udisksclient.h"

#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMetaType>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QFileInfo>
#include <QLocale>
#include <QStorageInfo>

#include <algorithm>

namespace {

constexpr auto Service = "org.freedesktop.UDisks2";
constexpr auto Root = "/org/freedesktop/UDisks2";
constexpr auto IBlock = "org.freedesktop.UDisks2.Block";
constexpr auto IDrive = "org.freedesktop.UDisks2.Drive";
constexpr auto IFilesystem = "org.freedesktop.UDisks2.Filesystem";
constexpr auto IPartition = "org.freedesktop.UDisks2.Partition";
constexpr auto ITable = "org.freedesktop.UDisks2.PartitionTable";
constexpr auto IManager = "org.freedesktop.UDisks2.Manager";

// Une opération longue (formatage complet d'un gros disque) dépasse
// largement le délai habituel de D-Bus
constexpr int CallTimeoutMs = 24 * 60 * 60 * 1000;

// Espace laissé de chaque côté pour la table de partitions et l'alignement
constexpr qulonglong Mebi = 1024 * 1024;
constexpr qulonglong MinimumFree = 4 * Mebi;

QVariantMap props(const UDisksInterfaces &interfaces, const char *name)
{
    return interfaces.value(QString::fromLatin1(name));
}

bool has(const UDisksInterfaces &interfaces, const char *name)
{
    return interfaces.contains(QString::fromLatin1(name));
}

QString partitionTypeName(const QString &type, const QString &tableType)
{
    // Pas « static » : les noms suivent la langue chargée
    const QMap<QString, QString> gpt = {
        { QStringLiteral("c12a7328-f81f-11d2-ba4b-00a0c93ec93b"), QCoreApplication::translate("UDisksClient", "Système EFI") },
        { QStringLiteral("ebd0a0a2-b9e5-4433-87c0-68b6b72699c7"), QCoreApplication::translate("UDisksClient", "Données") },
        { QStringLiteral("0fc63daf-8483-4772-8e79-3d69d8477de4"), QStringLiteral("Linux") },
        { QStringLiteral("0657fd6d-a4ab-43c4-84e5-0933c84b4f4f"), QCoreApplication::translate("UDisksClient", "Swap Linux") },
        { QStringLiteral("e6d6d379-f507-44c2-a23c-238f2a3df928"), QStringLiteral("Linux LVM") },
        { QStringLiteral("933ac7e1-2eb4-4f13-b844-0e14e2aef915"), QStringLiteral("Linux /home") },
        { QStringLiteral("4f68bce3-e8cd-4db1-96e7-fbcaf984b709"), QCoreApplication::translate("UDisksClient", "Linux x86-64 /") },
        { QStringLiteral("de94bba4-06d1-4d40-a16a-bfd50179d6ac"), QCoreApplication::translate("UDisksClient", "Récupération Windows") },
        { QStringLiteral("e3c9e316-0b5c-4db8-817d-f92df00215ae"), QCoreApplication::translate("UDisksClient", "Réservée Microsoft") },
        { QStringLiteral("21686148-6449-6e6f-744e-656564454649"), QCoreApplication::translate("UDisksClient", "Démarrage BIOS") },
    };
    const QMap<QString, QString> dos = {
        { QStringLiteral("0x82"), QCoreApplication::translate("UDisksClient", "Swap Linux") },
        { QStringLiteral("0x83"), QStringLiteral("Linux") },
        { QStringLiteral("0x0b"), QStringLiteral("FAT32") },
        { QStringLiteral("0x0c"), QStringLiteral("FAT32") },
        { QStringLiteral("0x07"), QCoreApplication::translate("UDisksClient", "NTFS / exFAT") },
        { QStringLiteral("0xef"), QCoreApplication::translate("UDisksClient", "Système EFI") },
        { QStringLiteral("0x8e"), QStringLiteral("Linux LVM") },
    };
    const QString key = type.toLower();
    return (tableType == QLatin1String("gpt") ? gpt : dos).value(key);
}

QString filesystemName(const QString &type, const QString &version)
{
    if (type.isEmpty())
        return {};
    if (type == QLatin1String("vfat"))
        return version.isEmpty() ? QStringLiteral("FAT") : QStringLiteral("FAT") + version.right(2);
    if (type == QLatin1String("exfat"))
        return QStringLiteral("exFAT");
    if (type == QLatin1String("ntfs"))
        return QStringLiteral("NTFS");
    if (type == QLatin1String("swap"))
        return QStringLiteral("Swap");
    if (type == QLatin1String("crypto_LUKS"))
        return QStringLiteral("LUKS");
    if (type == QLatin1String("iso9660"))
        return QStringLiteral("ISO 9660");
    if (type == QLatin1String("udf"))
        return QStringLiteral("UDF");
    return type;
}

std::pair<qint64, qint64> storageUsage(const QString &mountPoint)
{
    const QStorageInfo info(mountPoint);
    if (!info.isValid() || !info.isReady() || info.bytesTotal() <= 0)
        return { -1, -1 };
    return { info.bytesTotal() - info.bytesAvailable(), info.bytesTotal() };
}

// Un disque (ou une image montée en boucle) et les objets qui s'y rattachent
struct DriveGroup
{
    QString path;
    UDisksInterfaces drive;     // vide pour une image en boucle
    QString wholePath;
    UDisksInterfaces whole;
    QList<std::pair<QString, UDisksInterfaces>> partitions;
};

QString kindOf(const QVariantMap &drive, const QString &device, bool loop)
{
    if (loop)
        return QStringLiteral("loop");
    if (drive.value(QStringLiteral("Optical")).toBool())
        return QStringLiteral("optical");
    const QString bus = drive.value(QStringLiteral("ConnectionBus")).toString();
    const QString media = drive.value(QStringLiteral("Media")).toString();
    if (media.startsWith(QLatin1String("flash_sd")) || media.startsWith(QLatin1String("flash_mmc")) || bus == QLatin1String("sdio"))
        return QStringLiteral("sd");
    if (bus == QLatin1String("usb"))
        return QStringLiteral("usb");
    if (drive.value(QStringLiteral("Removable")).toBool())
        return QStringLiteral("usb");
    // Rotation : -1 non rotatif, 0 inconnue (les SSD SATA répondent souvent 0)
    const int rotation = drive.value(QStringLiteral("RotationRate")).toInt();
    if (rotation > 0)
        return QStringLiteral("hdd");
    if (rotation == -1 || device.startsWith(QLatin1String("/dev/nvme"))
        || drive.value(QStringLiteral("Model")).toString().contains(QLatin1String("SSD"), Qt::CaseInsensitive))
        return QStringLiteral("ssd");
    return QStringLiteral("disk");
}

QVariantMap smartOf(const UDisksInterfaces &interfaces)
{
    QVariantMap smart;
    const QVariantMap ata = props(interfaces, "org.freedesktop.UDisks2.Drive.Ata");
    if (ata.value(QStringLiteral("SmartSupported")).toBool() && ata.value(QStringLiteral("SmartEnabled")).toBool()
        && ata.value(QStringLiteral("SmartUpdated")).toULongLong() != 0) {
        smart.insert(QStringLiteral("available"), true);
        smart.insert(QStringLiteral("failing"), ata.value(QStringLiteral("SmartFailing")).toBool());
        const double kelvin = ata.value(QStringLiteral("SmartTemperature")).toDouble();
        smart.insert(QStringLiteral("temperature"), kelvin > 0 ? qRound(kelvin - 273.15) : -1);
        smart.insert(QStringLiteral("hours"), qint64(ata.value(QStringLiteral("SmartPowerOnSeconds")).toULongLong() / 3600));
        return smart;
    }
    const QVariantMap nvme = props(interfaces, "org.freedesktop.UDisks2.NVMe.Controller");
    if (!nvme.isEmpty() && nvme.value(QStringLiteral("SmartUpdated")).toULongLong() != 0) {
        smart.insert(QStringLiteral("available"), true);
        const QString status = nvme.value(QStringLiteral("SmartCriticalWarning")).toString();
        smart.insert(QStringLiteral("failing"), !status.isEmpty());
        const int kelvin = nvme.value(QStringLiteral("SmartTemperature")).toInt();
        smart.insert(QStringLiteral("temperature"), kelvin > 0 ? kelvin - 273 : -1);
        smart.insert(QStringLiteral("hours"), qint64(nvme.value(QStringLiteral("SmartPowerOnHours")).toULongLong()));
    }
    return smart;
}

QVariantMap volumeOf(const QString &path, const UDisksInterfaces &interfaces, const QString &tableType,
                     const UsageLookup &usage)
{
    const QVariantMap block = props(interfaces, IBlock);
    const QVariantMap partition = props(interfaces, IPartition);
    const QVariantMap filesystem = props(interfaces, IFilesystem);
    const bool isPartition = has(interfaces, IPartition);

    const QString fsType = block.value(QStringLiteral("IdType")).toString();
    const QString usage_ = block.value(QStringLiteral("IdUsage")).toString();
    const QStringList mounts = UDisksClient::byteStrings(filesystem.value(QStringLiteral("MountPoints")));
    const bool swapActive = has(interfaces, "org.freedesktop.UDisks2.Swapspace")
        && props(interfaces, "org.freedesktop.UDisks2.Swapspace").value(QStringLiteral("Active")).toBool();

    QVariantMap volume;
    volume.insert(QStringLiteral("path"), path);
    volume.insert(QStringLiteral("free"), false);
    volume.insert(QStringLiteral("kind"), isPartition ? QStringLiteral("partition") : QStringLiteral("whole"));
    volume.insert(QStringLiteral("device"), UDisksClient::byteString(block.value(QStringLiteral("PreferredDevice")).isValid()
        ? block.value(QStringLiteral("PreferredDevice")) : block.value(QStringLiteral("Device"))));
    volume.insert(QStringLiteral("number"), partition.value(QStringLiteral("Number")).toUInt());
    volume.insert(QStringLiteral("offset"), partition.value(QStringLiteral("Offset")).toULongLong());
    volume.insert(QStringLiteral("size"), block.value(QStringLiteral("Size")).toULongLong());
    volume.insert(QStringLiteral("label"), block.value(QStringLiteral("IdLabel")).toString());
    volume.insert(QStringLiteral("name"), partition.value(QStringLiteral("Name")).toString());
    volume.insert(QStringLiteral("uuid"), block.value(QStringLiteral("IdUUID")).toString());
    volume.insert(QStringLiteral("fsType"), fsType);
    volume.insert(QStringLiteral("fs"), filesystemName(fsType, block.value(QStringLiteral("IdVersion")).toString()));
    volume.insert(QStringLiteral("usage"), usage_);
    volume.insert(QStringLiteral("readOnly"), block.value(QStringLiteral("ReadOnly")).toBool());
    volume.insert(QStringLiteral("typeName"), isPartition
        ? partitionTypeName(partition.value(QStringLiteral("Type")).toString(), tableType) : QString());
    volume.insert(QStringLiteral("hasFilesystem"), has(interfaces, IFilesystem));
    volume.insert(QStringLiteral("swap"), swapActive);
    volume.insert(QStringLiteral("hidden"), block.value(QStringLiteral("HintIgnore")).toBool());
    volume.insert(QStringLiteral("mounted"), !mounts.isEmpty());
    volume.insert(QStringLiteral("mountPoint"), mounts.value(0));

    bool system = swapActive;
    for (const QString &mount : mounts)
        system = system || UDisksClient::isSystemMountPoint(mount);
    volume.insert(QStringLiteral("system"), system);

    qint64 used = -1;
    qint64 total = -1;
    if (!mounts.isEmpty()) {
        const auto result = (usage ? usage : UsageLookup(storageUsage))(mounts.first());
        used = result.first;
        total = result.second;
    }
    volume.insert(QStringLiteral("used"), used);
    volume.insert(QStringLiteral("total"), total);
    return volume;
}

} // namespace

QString UDisksClient::byteString(const QVariant &value)
{
    QByteArray bytes;
    if (value.metaType() == QMetaType::fromType<QDBusArgument>())
        bytes = qdbus_cast<QByteArray>(value);
    else
        bytes = value.toByteArray();
    const qsizetype end = bytes.indexOf('\0');
    return QString::fromUtf8(end < 0 ? bytes : bytes.left(end));
}

QStringList UDisksClient::byteStrings(const QVariant &value)
{
    QList<QByteArray> list;
    if (value.metaType() == QMetaType::fromType<QDBusArgument>())
        list = qdbus_cast<QList<QByteArray>>(value);
    else if (value.canConvert<QByteArrayList>())
        list = value.value<QByteArrayList>();
    QStringList result;
    for (const QByteArray &bytes : std::as_const(list)) {
        const qsizetype end = bytes.indexOf('\0');
        result << QString::fromUtf8(end < 0 ? bytes : bytes.left(end));
    }
    return result;
}

bool UDisksClient::isSystemMountPoint(const QString &mountPoint)
{
    static const QStringList roots = {
        QStringLiteral("/boot"), QStringLiteral("/efi"), QStringLiteral("/home"), QStringLiteral("/usr"),
        QStringLiteral("/var"), QStringLiteral("/etc"), QStringLiteral("/opt"), QStringLiteral("/nix"),
        QStringLiteral("/srv"),
    };
    if (mountPoint == QLatin1String("/"))
        return true;
    for (const QString &root : roots) {
        if (mountPoint == root || mountPoint.startsWith(root + QLatin1Char('/')))
            return true;
    }
    return false;
}

QVariantList UDisksClient::buildDrives(const UDisksObjects &objects, const UsageLookup &usage)
{
    // Regrouper les blocs par disque
    QMap<QString, DriveGroup> groups;

    for (auto it = objects.cbegin(); it != objects.cend(); ++it) {
        const QString path = it.key().path();
        const UDisksInterfaces &interfaces = it.value();
        if (!has(interfaces, IDrive))
            continue;
        DriveGroup group;
        group.path = path;
        group.drive = interfaces;
        groups.insert(path, group);
    }

    for (auto it = objects.cbegin(); it != objects.cend(); ++it) {
        const QString path = it.key().path();
        const UDisksInterfaces &interfaces = it.value();
        if (!has(interfaces, IBlock))
            continue;
        const QVariantMap block = props(interfaces, IBlock);
        // UDisks masque la partition EFI et quelques autres : elles occupent
        // pourtant la place, sans quoi elles passeraient pour de l'espace libre
        const bool ignored = block.value(QStringLiteral("HintIgnore")).toBool();
        if (ignored && !has(interfaces, IPartition))
            continue;
        const QString drivePath = block.value(QStringLiteral("Drive")).value<QDBusObjectPath>().path();
        const bool loop = has(interfaces, "org.freedesktop.UDisks2.Loop");

        QString key = drivePath;
        if (drivePath == QLatin1String("/") || drivePath.isEmpty()) {
            // Sans disque : seules les images en boucle intéressent
            if (!loop || has(interfaces, IPartition))
                continue;
            key = path;
            if (!groups.contains(key)) {
                DriveGroup group;
                group.path = path;
                groups.insert(key, group);
            }
        }
        auto group = groups.find(key);
        if (group == groups.end())
            continue;

        if (has(interfaces, IPartition))
            group->partitions.append({ path, interfaces });
        else {
            group->wholePath = path;
            group->whole = interfaces;
        }
    }

    QVariantList result;
    for (const DriveGroup &group : std::as_const(groups)) {
        if (group.wholePath.isEmpty())
            continue;

        const bool loop = group.drive.isEmpty();
        const QVariantMap driveProps = props(group.drive, IDrive);
        const QVariantMap wholeBlock = props(group.whole, IBlock);
        const quint64 size = loop ? wholeBlock.value(QStringLiteral("Size")).toULongLong()
                                  : driveProps.value(QStringLiteral("Size")).toULongLong();
        const bool media = loop || driveProps.value(QStringLiteral("MediaAvailable")).toBool();
        const QString tableType = props(group.whole, ITable).value(QStringLiteral("Type")).toString();

        QVariantMap entry;
        entry.insert(QStringLiteral("path"), group.path);
        entry.insert(QStringLiteral("blockPath"), group.wholePath);
        entry.insert(QStringLiteral("device"), byteString(wholeBlock.value(QStringLiteral("Device"))));
        entry.insert(QStringLiteral("kind"), kindOf(driveProps, byteString(wholeBlock.value(QStringLiteral("Device"))), loop));
        entry.insert(QStringLiteral("size"), size);
        entry.insert(QStringLiteral("mediaAvailable"), media);
        entry.insert(QStringLiteral("removable"), loop ? false : driveProps.value(QStringLiteral("Removable")).toBool());
        entry.insert(QStringLiteral("ejectable"), driveProps.value(QStringLiteral("Ejectable")).toBool());
        entry.insert(QStringLiteral("canPowerOff"), driveProps.value(QStringLiteral("CanPowerOff")).toBool());
        entry.insert(QStringLiteral("bus"), driveProps.value(QStringLiteral("ConnectionBus")).toString());
        entry.insert(QStringLiteral("vendor"), driveProps.value(QStringLiteral("Vendor")).toString().trimmed());
        entry.insert(QStringLiteral("model"), driveProps.value(QStringLiteral("Model")).toString().trimmed());
        entry.insert(QStringLiteral("serial"), driveProps.value(QStringLiteral("Serial")).toString().trimmed());
        entry.insert(QStringLiteral("revision"), driveProps.value(QStringLiteral("Revision")).toString().trimmed());
        entry.insert(QStringLiteral("tableType"), tableType);
        entry.insert(QStringLiteral("smart"), smartOf(group.drive));

        QString name = (driveProps.value(QStringLiteral("Vendor")).toString().trimmed() + QLatin1Char(' ')
                        + driveProps.value(QStringLiteral("Model")).toString().trimmed()).trimmed();
        if (loop) {
            const QString backing = byteString(props(group.whole, "org.freedesktop.UDisks2.Loop").value(QStringLiteral("BackingFile")));
            name = backing.isEmpty() ? QCoreApplication::translate("UDisksClient", "Image disque") : QFileInfo(backing).fileName();
            entry.insert(QStringLiteral("model"), backing);
        }
        entry.insert(QStringLiteral("name"), name);

        // Volumes
        QVariantList volumes;
        bool system = false;
        if (media) {
            if (!tableType.isEmpty()) {
                QList<std::pair<QString, UDisksInterfaces>> parts = group.partitions;
                std::sort(parts.begin(), parts.end(), [](const auto &a, const auto &b) {
                    return props(a.second, IPartition).value(QStringLiteral("Offset")).toULongLong()
                        < props(b.second, IPartition).value(QStringLiteral("Offset")).toULongLong();
                });
                qulonglong cursor = Mebi;
                const qulonglong end = size > 2 * Mebi ? size - Mebi : size;
                for (const auto &part : std::as_const(parts)) {
                    const QVariantMap partition = props(part.second, IPartition);
                    if (partition.value(QStringLiteral("IsContainer")).toBool())
                        continue;
                    const qulonglong offset = partition.value(QStringLiteral("Offset")).toULongLong();
                    const qulonglong length = partition.value(QStringLiteral("Size")).toULongLong();
                    if (offset > cursor && offset - cursor >= MinimumFree) {
                        QVariantMap gap;
                        gap.insert(QStringLiteral("free"), true);
                        gap.insert(QStringLiteral("kind"), QStringLiteral("free"));
                        gap.insert(QStringLiteral("path"), QString());
                        gap.insert(QStringLiteral("offset"), cursor);
                        gap.insert(QStringLiteral("size"), offset - cursor);
                        gap.insert(QStringLiteral("system"), false);
                        gap.insert(QStringLiteral("mounted"), false);
                        volumes << gap;
                    }
                    cursor = std::max(cursor, offset + length);
                    const QVariantMap volume = volumeOf(part.first, part.second, tableType, usage);
                    system = system || volume.value(QStringLiteral("system")).toBool();
                    volumes << volume;
                }
                if (end > cursor && end - cursor >= MinimumFree) {
                    QVariantMap gap;
                    gap.insert(QStringLiteral("free"), true);
                    gap.insert(QStringLiteral("kind"), QStringLiteral("free"));
                    gap.insert(QStringLiteral("path"), QString());
                    gap.insert(QStringLiteral("offset"), cursor);
                    gap.insert(QStringLiteral("size"), end - cursor);
                    gap.insert(QStringLiteral("system"), false);
                    gap.insert(QStringLiteral("mounted"), false);
                    volumes << gap;
                }
            } else if (!wholeBlock.value(QStringLiteral("IdUsage")).toString().isEmpty()) {
                // Un système de fichiers directement sur le disque, sans table
                const QVariantMap volume = volumeOf(group.wholePath, group.whole, QString(), usage);
                system = system || volume.value(QStringLiteral("system")).toBool();
                volumes << volume;
            }
        }
        entry.insert(QStringLiteral("volumes"), volumes);
        entry.insert(QStringLiteral("system"), system);
        entry.insert(QStringLiteral("blank"), media && volumes.isEmpty() && tableType.isEmpty());
        result << entry;
    }

    // Le disque du système d'abord, puis par nom de périphérique
    std::sort(result.begin(), result.end(), [](const QVariant &a, const QVariant &b) {
        const QVariantMap x = a.toMap();
        const QVariantMap y = b.toMap();
        const bool xl = x.value(QStringLiteral("kind")) == QLatin1String("loop");
        const bool yl = y.value(QStringLiteral("kind")) == QLatin1String("loop");
        if (xl != yl)
            return yl;
        return x.value(QStringLiteral("device")).toString() < y.value(QStringLiteral("device")).toString();
    });
    return result;
}

UDisksClient::UDisksClient(QObject *parent)
    : QObject(parent)
{
    qDBusRegisterMetaType<UDisksInterfaces>();
    qDBusRegisterMetaType<UDisksObjects>();

    m_refreshTimer.setSingleShot(true);
    m_refreshTimer.setInterval(250);
    connect(&m_refreshTimer, &QTimer::timeout, this, &UDisksClient::loadObjects);

    QDBusConnection bus = QDBusConnection::systemBus();
    const QString service = QString::fromLatin1(Service);
    bus.connect(service, QString::fromLatin1(Root), QStringLiteral("org.freedesktop.DBus.ObjectManager"),
                QStringLiteral("InterfacesAdded"), this, SLOT(refresh()));
    bus.connect(service, QString::fromLatin1(Root), QStringLiteral("org.freedesktop.DBus.ObjectManager"),
                QStringLiteral("InterfacesRemoved"), this, SLOT(refresh()));
    bus.connect(service, QString(), QStringLiteral("org.freedesktop.DBus.Properties"),
                QStringLiteral("PropertiesChanged"), this, SLOT(refresh()));

    loadObjects();
}

void UDisksClient::refresh()
{
    m_refreshTimer.start();
}

void UDisksClient::loadObjects()
{
    QDBusMessage message = QDBusMessage::createMethodCall(QString::fromLatin1(Service), QString::fromLatin1(Root),
        QStringLiteral("org.freedesktop.DBus.ObjectManager"), QStringLiteral("GetManagedObjects"));
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        QDBusPendingReply<UDisksObjects> reply = *call;
        const bool available = !reply.isError();
        if (available) {
            m_objects = reply.value();
            m_drives = buildDrives(m_objects);
            m_filesystems.clear();
            const auto manager = m_objects.constFind(QDBusObjectPath(QString::fromLatin1(Root) + QStringLiteral("/Manager")));
            if (manager != m_objects.constEnd())
                m_filesystems = manager->value(QString::fromLatin1(IManager)).value(QStringLiteral("SupportedFilesystems")).toStringList();
        } else {
            m_objects.clear();
            m_drives.clear();
        }
        m_available = available;
        emit drivesChanged();
    });
}

QString UDisksClient::formatSize(qint64 bytes) const
{
    if (bytes < 0)
        return QString();
    return QLocale().formattedDataSize(bytes, 1, QLocale::DataSizeSIFormat);
}

QVariantMap UDisksClient::drive(const QString &path) const
{
    for (const QVariant &entry : m_drives) {
        const QVariantMap map = entry.toMap();
        if (map.value(QStringLiteral("path")).toString() == path)
            return map;
    }
    return {};
}

bool UDisksClient::canFormat(const QString &filesystem) const
{
    return m_filesystems.contains(filesystem);
}

void UDisksClient::setBusy(bool busy, const QString &text)
{
    if (m_busy == busy && m_busyText == text)
        return;
    m_busy = busy;
    m_busyText = text;
    emit busyChanged();
}

QString UDisksClient::translateError(const QString &name, const QString &message)
{
    const QMap<QString, QString> known = {
        { QStringLiteral("org.freedesktop.UDisks2.Error.DeviceBusy"),
          QCoreApplication::translate("UDisksClient", "L’appareil est utilisé : fermez les fichiers ouverts dessus, puis réessayez.") },
        { QStringLiteral("org.freedesktop.UDisks2.Error.NotAuthorized"),
          QCoreApplication::translate("UDisksClient", "Action non autorisée.") },
        { QStringLiteral("org.freedesktop.UDisks2.Error.NotAuthorizedCanObtain"),
          QCoreApplication::translate("UDisksClient", "Action non autorisée.") },
        { QStringLiteral("org.freedesktop.UDisks2.Error.NotAuthorizedDismissed"),
          QCoreApplication::translate("UDisksClient", "Action annulée.") },
        { QStringLiteral("org.freedesktop.UDisks2.Error.AlreadyMounted"),
          QCoreApplication::translate("UDisksClient", "Le volume est déjà monté.") },
        { QStringLiteral("org.freedesktop.UDisks2.Error.NotMounted"),
          QCoreApplication::translate("UDisksClient", "Le volume n’est pas monté.") },
        { QStringLiteral("org.freedesktop.UDisks2.Error.NotSupported"),
          QCoreApplication::translate("UDisksClient", "Cette opération n’est pas prise en charge pour cet appareil.") },
        { QStringLiteral("org.freedesktop.UDisks2.Error.Cancelled"),
          QCoreApplication::translate("UDisksClient", "Opération annulée.") },
        { QStringLiteral("org.freedesktop.DBus.Error.ServiceUnknown"),
          QCoreApplication::translate("UDisksClient", "UDisks n’est pas disponible : installez udisks2.") },
    };
    const QString text = known.value(name);
    if (!text.isEmpty())
        return text;
    return message.isEmpty() ? name : message;
}

void UDisksClient::call(const QString &path, const QString &interface, const QString &method,
                        const QVariantList &arguments, const QString &busyText, const Reply &onReply)
{
    QDBusMessage message = QDBusMessage::createMethodCall(QString::fromLatin1(Service), path, interface, method);
    message.setArguments(arguments);
    message.setInteractiveAuthorizationAllowed(true);
    m_pending++;
    setBusy(true, busyText);
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(message, CallTimeoutMs), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, onReply](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        const QDBusMessage reply = call->reply();
        if (reply.type() == QDBusMessage::ErrorMessage)
            emit failed(translateError(reply.errorName(), reply.errorMessage()));
        else if (onReply)
            onReply(reply);
        // Après onReply : une suite d'étapes ne clignote pas « occupé »
        if (--m_pending <= 0) {
            m_pending = 0;
            setBusy(false);
        }
        refresh();
    });
}

void UDisksClient::simpleCall(const QString &path, const QString &interface, const QString &method,
                              const QVariantList &arguments, const QString &busyText, const QString &doneText)
{
    call(path, interface, method, arguments, busyText, [this, doneText](const QDBusMessage &) {
        if (!doneText.isEmpty())
            emit done(doneText);
    });
}

QStringList UDisksClient::mountedBlocksOf(const QString &path) const
{
    QStringList blocks;
    for (auto it = m_objects.cbegin(); it != m_objects.cend(); ++it) {
        const UDisksInterfaces &interfaces = it.value();
        if (!has(interfaces, IFilesystem))
            continue;
        if (byteStrings(props(interfaces, IFilesystem).value(QStringLiteral("MountPoints"))).isEmpty())
            continue;
        const QString block = it.key().path();
        const QString drive = props(interfaces, IBlock).value(QStringLiteral("Drive")).value<QDBusObjectPath>().path();
        if (block == path || drive == path)
            blocks << block;
    }
    return blocks;
}

void UDisksClient::unmountEach(QStringList blocks, const std::function<void()> &then)
{
    if (blocks.isEmpty()) {
        then();
        return;
    }
    const QString block = blocks.takeFirst();
    call(block, QString::fromLatin1(IFilesystem), QStringLiteral("Unmount"),
         { QVariantMap{} }, QCoreApplication::translate("UDisksClient", "Démontage…"),
         [this, blocks, then](const QDBusMessage &) { unmountEach(blocks, then); });
}

void UDisksClient::unmountAll(const QString &drive, const std::function<void()> &then)
{
    unmountEach(mountedBlocksOf(drive), then);
}

void UDisksClient::mount(const QString &block)
{
    call(block, QString::fromLatin1(IFilesystem), QStringLiteral("Mount"), { QVariantMap{} },
         QCoreApplication::translate("UDisksClient", "Montage…"), [this](const QDBusMessage &reply) {
             const QString where = reply.arguments().value(0).toString();
             emit done(where.isEmpty() ? QCoreApplication::translate("UDisksClient", "Volume monté.") : QCoreApplication::translate("UDisksClient", "Volume monté sur %1.").arg(where));
         });
}

void UDisksClient::unmount(const QString &block)
{
    simpleCall(block, QString::fromLatin1(IFilesystem), QStringLiteral("Unmount"), { QVariantMap{} },
               QCoreApplication::translate("UDisksClient", "Démontage…"), QCoreApplication::translate("UDisksClient", "Volume démonté."));
}

void UDisksClient::eject(const QString &drive)
{
    unmountEach(mountedBlocksOf(drive), [this, drive] {
        simpleCall(drive, QString::fromLatin1(IDrive), QStringLiteral("Eject"), { QVariantMap{} },
                   QCoreApplication::translate("UDisksClient", "Éjection…"), QCoreApplication::translate("UDisksClient", "Vous pouvez retirer le support."));
    });
}

void UDisksClient::powerOff(const QString &drive)
{
    unmountEach(mountedBlocksOf(drive), [this, drive] {
        simpleCall(drive, QString::fromLatin1(IDrive), QStringLiteral("PowerOff"), { QVariantMap{} },
                   QCoreApplication::translate("UDisksClient", "Arrêt du disque…"), QCoreApplication::translate("UDisksClient", "Vous pouvez débrancher le disque."));
    });
}

void UDisksClient::format(const QString &block, const QString &filesystem, const QString &label, bool erase)
{
    QVariantMap options;
    if (!label.isEmpty())
        options.insert(QStringLiteral("label"), label);
    if (erase)
        options.insert(QStringLiteral("erase"), QStringLiteral("zero"));
    options.insert(QStringLiteral("take-ownership"), true);
    options.insert(QStringLiteral("update-partition-type"), true);
    unmountEach(mountedBlocksOf(block), [this, block, filesystem, options] {
        simpleCall(block, QString::fromLatin1(IBlock), QStringLiteral("Format"), { filesystem, options },
                   QCoreApplication::translate("UDisksClient", "Formatage…"), QCoreApplication::translate("UDisksClient", "Volume formaté."));
    });
}

void UDisksClient::setLabel(const QString &block, const QString &label)
{
    simpleCall(block, QString::fromLatin1(IFilesystem), QStringLiteral("SetLabel"), { label, QVariantMap{} },
               QCoreApplication::translate("UDisksClient", "Changement du nom…"), QCoreApplication::translate("UDisksClient", "Nom modifié."));
}

void UDisksClient::deletePartition(const QString &block)
{
    unmountEach(mountedBlocksOf(block), [this, block] {
        simpleCall(block, QString::fromLatin1(IPartition), QStringLiteral("Delete"), { QVariantMap{} },
                   QCoreApplication::translate("UDisksClient", "Suppression…"), QCoreApplication::translate("UDisksClient", "Partition supprimée."));
    });
}

void UDisksClient::createPartition(const QString &block, qulonglong offset, qulonglong size,
                                   const QString &filesystem, const QString &label)
{
    QVariantMap formatOptions;
    if (!label.isEmpty())
        formatOptions.insert(QStringLiteral("label"), label);
    formatOptions.insert(QStringLiteral("take-ownership"), true);
    simpleCall(block, QString::fromLatin1(ITable), QStringLiteral("CreatePartitionAndFormat"),
               { QVariant::fromValue(offset), QVariant::fromValue(size), QString(), label, QVariantMap{},
                 filesystem.isEmpty() ? QStringLiteral("empty") : filesystem, formatOptions },
               QCoreApplication::translate("UDisksClient", "Création de la partition…"), QCoreApplication::translate("UDisksClient", "Partition créée."));
}

void UDisksClient::createTable(const QString &drive, const QString &table)
{
    const QVariantMap entry = this->drive(drive);
    const QString block = entry.value(QStringLiteral("blockPath")).toString();
    if (block.isEmpty())
        return;
    unmountEach(mountedBlocksOf(drive), [this, block, table] {
        simpleCall(block, QString::fromLatin1(IBlock), QStringLiteral("Format"), { table, QVariantMap{} },
                   QCoreApplication::translate("UDisksClient", "Effacement du disque…"), QCoreApplication::translate("UDisksClient", "Disque effacé : table de partitions vide créée."));
    });
}

void UDisksClient::formatWholeDrive(const QString &drive, const QString &table, const QString &filesystem,
                                    const QString &label)
{
    const QVariantMap entry = this->drive(drive);
    const QString block = entry.value(QStringLiteral("blockPath")).toString();
    const qulonglong size = entry.value(QStringLiteral("size")).toULongLong();
    if (block.isEmpty() || size < 4 * Mebi)
        return;
    // 1 Mio au début, et de quoi loger la copie de la table GPT à la fin
    const qulonglong length = (size - 2 * Mebi) / Mebi * Mebi;
    QVariantMap formatOptions;
    if (!label.isEmpty())
        formatOptions.insert(QStringLiteral("label"), label);
    formatOptions.insert(QStringLiteral("take-ownership"), true);
    formatOptions.insert(QStringLiteral("update-partition-type"), true);

    unmountEach(mountedBlocksOf(drive), [this, block, table, filesystem, label, length, formatOptions] {
        call(block, QString::fromLatin1(IBlock), QStringLiteral("Format"), { table, QVariantMap{} },
             QCoreApplication::translate("UDisksClient", "Effacement de la clé…"),
             [this, block, filesystem, label, length, formatOptions](const QDBusMessage &) {
                 simpleCall(block, QString::fromLatin1(ITable), QStringLiteral("CreatePartitionAndFormat"),
                            { QVariant::fromValue(Mebi), QVariant::fromValue(length), QString(), label,
                              QVariantMap{}, filesystem, formatOptions },
                            QCoreApplication::translate("UDisksClient", "Formatage…"), QCoreApplication::translate("UDisksClient", "Clé formatée."));
             });
    });
}

void UDisksClient::check(const QString &block)
{
    call(block, QString::fromLatin1(IFilesystem), QStringLiteral("Check"), { QVariantMap{} },
         QCoreApplication::translate("UDisksClient", "Vérification…"), [this](const QDBusMessage &reply) {
             emit done(reply.arguments().value(0).toBool()
                 ? QCoreApplication::translate("UDisksClient", "Le système de fichiers est en bon état.")
                 : QCoreApplication::translate("UDisksClient", "Le système de fichiers est endommagé : utilisez Réparer."));
         });
}

void UDisksClient::repair(const QString &block)
{
    unmountEach(mountedBlocksOf(block), [this, block] {
        call(block, QString::fromLatin1(IFilesystem), QStringLiteral("Repair"), { QVariantMap{} },
             QCoreApplication::translate("UDisksClient", "Réparation…"), [this](const QDBusMessage &reply) {
                 emit done(reply.arguments().value(0).toBool()
                     ? QCoreApplication::translate("UDisksClient", "Système de fichiers réparé.")
                     : QCoreApplication::translate("UDisksClient", "La réparation n’a pas pu aboutir."));
             });
    });
}
