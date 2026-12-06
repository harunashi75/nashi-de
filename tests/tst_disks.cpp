#include "imageio.h"
#include "udisksclient.h"
#include "usbsession.h"

#include <QDBusArgument>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include <atomic>

using namespace Qt::StringLiterals;

namespace {

constexpr qulonglong Mebi = 1024 * 1024;
constexpr qulonglong Gibi = 1024 * Mebi;

QVariant bytes(const QString &text)
{
    return QByteArray(text.toUtf8() + '\0');
}

QVariant path(const QString &value)
{
    return QVariant::fromValue(QDBusObjectPath(value));
}

QString p(const QString &name)
{
    return u"/org/freedesktop/UDisks2/"_s + name;
}

void addDrive(UDisksObjects &objects, const QString &name, const QVariantMap &extra)
{
    QVariantMap drive = { { u"Vendor"_s, u"ACME "_s }, { u"Model"_s, u"Disque 1"_s }, { u"Size"_s, qulonglong(100 * Gibi) },
                          { u"MediaAvailable"_s, true }, { u"Removable"_s, false }, { u"Ejectable"_s, false },
                          { u"ConnectionBus"_s, u"ata"_s }, { u"RotationRate"_s, -1 } };
    drive.insert(extra);
    objects[QDBusObjectPath(p(u"drives/"_s + name))][u"org.freedesktop.UDisks2.Drive"_s] = drive;
}

void addWhole(UDisksObjects &objects, const QString &name, const QString &drive, qulonglong size,
              const QString &table)
{
    UDisksInterfaces interfaces;
    interfaces[u"org.freedesktop.UDisks2.Block"_s] = {
        { u"Device"_s, bytes(u"/dev/"_s + name) }, { u"Drive"_s, path(p(u"drives/"_s + drive)) },
        { u"Size"_s, size }, { u"IdUsage"_s, QString() } };
    if (!table.isEmpty())
        interfaces[u"org.freedesktop.UDisks2.PartitionTable"_s] = { { u"Type"_s, table } };
    objects[QDBusObjectPath(p(u"block_devices/"_s + name))] = interfaces;
}

void addPartition(UDisksObjects &objects, const QString &name, const QString &drive, const QString &table,
                  int number, qulonglong offset, qulonglong size, const QString &fs, const QString &label,
                  const QStringList &mounts)
{
    UDisksInterfaces interfaces;
    interfaces[u"org.freedesktop.UDisks2.Block"_s] = {
        { u"Device"_s, bytes(u"/dev/"_s + name) }, { u"Drive"_s, path(p(u"drives/"_s + drive)) },
        { u"Size"_s, size }, { u"IdUsage"_s, u"filesystem"_s }, { u"IdType"_s, fs }, { u"IdLabel"_s, label } };
    interfaces[u"org.freedesktop.UDisks2.Partition"_s] = {
        { u"Number"_s, uint(number) }, { u"Offset"_s, offset }, { u"Size"_s, size },
        { u"Table"_s, path(p(u"block_devices/"_s + name.left(name.size() - 1))) }, { u"Type"_s, table == u"gpt"_s ? u"0fc63daf-8483-4772-8e79-3d69d8477de4"_s : u"0x83"_s } };
    interfaces[u"org.freedesktop.UDisks2.Filesystem"_s] = {};
    QByteArrayList list;
    for (const QString &mount : mounts)
        list << mount.toUtf8() + '\0';
    interfaces[u"org.freedesktop.UDisks2.Filesystem"_s][u"MountPoints"_s] = QVariant::fromValue(list);
    objects[QDBusObjectPath(p(u"block_devices/"_s + name))] = interfaces;
}

QVariantMap byName(const QVariantList &drives, const QString &device)
{
    for (const QVariant &drive : drives) {
        if (drive.toMap().value(u"device"_s).toString() == device)
            return drive.toMap();
    }
    return {};
}

UDisksObjects sample()
{
    UDisksObjects objects;
    // Disque du système : EFI + racine, un trou de 10 Gio à la fin
    addDrive(objects, u"sys"_s, { { u"ConnectionBus"_s, u"nvme"_s } });
    addWhole(objects, u"nvme0n1"_s, u"sys"_s, 100 * Gibi, u"gpt"_s);
    addPartition(objects, u"nvme0n1p1"_s, u"sys"_s, u"gpt"_s, 1, Mebi, 2 * Gibi, u"vfat"_s, u""_s, { u"/efi"_s });
    addPartition(objects, u"nvme0n1p2"_s, u"sys"_s, u"gpt"_s, 2, 2 * Gibi + Mebi, 88 * Gibi, u"ext4"_s, u"racine"_s, { u"/"_s });

    // Clé USB : une partition FAT, rien d'autre
    addDrive(objects, u"key"_s, { { u"ConnectionBus"_s, u"usb"_s }, { u"Removable"_s, true }, { u"Ejectable"_s, true },
                                  { u"Size"_s, qulonglong(8 * Gibi) }, { u"Model"_s, u"Cruzer"_s }, { u"RotationRate"_s, 0 } });
    addWhole(objects, u"sdb"_s, u"key"_s, 8 * Gibi, u"dos"_s);
    addPartition(objects, u"sdb1"_s, u"key"_s, u"dos"_s, 1, Mebi, 8 * Gibi - 2 * Mebi, u"vfat"_s, u"CLE"_s, { u"/run/media/u/CLE"_s });

    // Lecteur sans support
    addDrive(objects, u"cd"_s, { { u"MediaAvailable"_s, false }, { u"Optical"_s, true }, { u"Size"_s, qulonglong(0) } });
    addWhole(objects, u"sr0"_s, u"cd"_s, 0, QString());

    // Disque neuf : ni table ni système de fichiers
    addDrive(objects, u"new"_s, { { u"Size"_s, qulonglong(4 * Gibi) } });
    addWhole(objects, u"sdc"_s, u"new"_s, 4 * Gibi, QString());

    // Bloc à ignorer (HintIgnore) et zram sans disque
    addPartition(objects, u"sdb2"_s, u"key"_s, u"dos"_s, 2, 5 * Gibi, Gibi, u"ext4"_s, u"caché"_s, {});
    objects[QDBusObjectPath(p(u"block_devices/sdb2"_s))][u"org.freedesktop.UDisks2.Block"_s][u"HintIgnore"_s] = true;
    objects[QDBusObjectPath(p(u"block_devices/zram0"_s))][u"org.freedesktop.UDisks2.Block"_s] = {
        { u"Device"_s, bytes(u"/dev/zram0"_s) }, { u"Drive"_s, path(u"/"_s) }, { u"Size"_s, qulonglong(Gibi) } };
    return objects;
}

} // namespace

class TestDisks : public QObject
{
    Q_OBJECT

    QTemporaryDir dir;

    QString file(const QString &name, const QByteArray &content)
    {
        const QString where = dir.filePath(name);
        QFile out(where);
        if (!out.open(QIODevice::WriteOnly))
            return {};
        out.write(content);
        return where;
    }

    static QByteArray pattern(qsizetype size)
    {
        QByteArray data(size, 0);
        for (qsizetype i = 0; i < size; ++i)
            data[i] = char((i * 31 + i / 4099) & 0xff);
        return data;
    }

private slots:
    void byteStrings()
    {
        QCOMPARE(UDisksClient::byteString(QByteArray("/dev/sda\0", 9)), u"/dev/sda"_s);
        QCOMPARE(UDisksClient::byteStrings(QVariant::fromValue(QByteArrayList { "/a\0", "/b b\0" })),
                 (QStringList { u"/a"_s, u"/b b"_s }));
        QVERIFY(UDisksClient::byteStrings(QVariant()).isEmpty());
    }

    void systemMountPoints()
    {
        for (const QString &mount : { u"/"_s, u"/boot"_s, u"/boot/efi"_s, u"/home"_s, u"/var/lib"_s })
            QVERIFY2(UDisksClient::isSystemMountPoint(mount), qPrintable(mount));
        for (const QString &mount : { u"/run/media/u/CLE"_s, u"/mnt/data"_s, u"/homework"_s, u"/media/x"_s })
            QVERIFY2(!UDisksClient::isSystemMountPoint(mount), qPrintable(mount));
    }

    void systemDiskIsProtected()
    {
        const auto usage = [](const QString &) { return std::pair<qint64, qint64>(30, 100); };
        const QVariantList drives = UDisksClient::buildDrives(sample(), usage);
        const QVariantMap system = byName(drives, u"/dev/nvme0n1"_s);
        QVERIFY(!system.isEmpty());
        QVERIFY(system.value(u"system"_s).toBool());
        QCOMPARE(system.value(u"kind"_s).toString(), u"ssd"_s);
        QCOMPARE(byName(drives, u"/dev/sdc"_s).value(u"kind"_s).toString(), u"ssd"_s);
        QCOMPARE(system.value(u"name"_s).toString(), u"ACME Disque 1"_s);
        QCOMPARE(system.value(u"tableType"_s).toString(), u"gpt"_s);

        const QVariantList volumes = system.value(u"volumes"_s).toList();
        // EFI, racine, puis l'espace libre de 10 Gio moins la marge de fin
        QCOMPARE(volumes.size(), 3);
        const QVariantMap root = volumes.at(1).toMap();
        QCOMPARE(root.value(u"label"_s).toString(), u"racine"_s);
        QCOMPARE(root.value(u"mountPoint"_s).toString(), u"/"_s);
        QVERIFY(root.value(u"system"_s).toBool());
        QCOMPARE(root.value(u"used"_s).toLongLong(), qint64(30));
        QCOMPARE(root.value(u"typeName"_s).toString(), u"Linux"_s);

        const QVariantMap gap = volumes.at(2).toMap();
        QVERIFY(gap.value(u"free"_s).toBool());
        QCOMPARE(gap.value(u"offset"_s).toULongLong(), 2 * Gibi + Mebi + 88 * Gibi);
        QCOMPARE(gap.value(u"size"_s).toULongLong(), 100 * Gibi - Mebi - (2 * Gibi + Mebi + 88 * Gibi));
    }

    void usbKeyAndOthers()
    {
        const QVariantList drives = UDisksClient::buildDrives(sample(), [](const QString &) { return std::pair<qint64, qint64>(-1, -1); });
        // Disque système, clé, lecteur vide, disque neuf : pas de zram
        QCOMPARE(drives.size(), 4);

        const QVariantMap key = byName(drives, u"/dev/sdb"_s);
        QCOMPARE(key.value(u"kind"_s).toString(), u"usb"_s);
        QVERIFY(!key.value(u"system"_s).toBool());
        QVERIFY(key.value(u"ejectable"_s).toBool());
        const QVariantList volumes = key.value(u"volumes"_s).toList();
        // La partition masquée (HintIgnore) garde sa place : pas d'espace « libre » trompeur
        QCOMPARE(volumes.size(), 2);
        QVERIFY(volumes.last().toMap().value(u"hidden"_s).toBool());
        QVERIFY(!volumes.last().toMap().value(u"free"_s).toBool());
        QCOMPARE(volumes.first().toMap().value(u"fs"_s).toString(), u"FAT"_s);
        QVERIFY(volumes.first().toMap().value(u"mounted"_s).toBool());
        QCOMPARE(volumes.first().toMap().value(u"used"_s).toLongLong(), qint64(-1));

        const QVariantMap drive = byName(drives, u"/dev/sr0"_s);
        QVERIFY(!drive.value(u"mediaAvailable"_s).toBool());
        QVERIFY(drive.value(u"volumes"_s).toList().isEmpty());
        QVERIFY(!drive.value(u"blank"_s).toBool());

        const QVariantMap blank = byName(drives, u"/dev/sdc"_s);
        QVERIFY(blank.value(u"blank"_s).toBool());
    }

    void onlyRemovableDrivesAreTargets()
    {
        const QVariantList drives = UDisksClient::buildDrives(sample(), [](const QString &) { return std::pair<qint64, qint64>(-1, -1); });
        const QVariantList targets = UsbSession::removableTargets(drives);
        QCOMPARE(targets.size(), 1);
        QCOMPARE(targets.first().toMap().value(u"device"_s).toString(), u"/dev/sdb"_s);
    }

    void inspectIso()
    {
        QByteArray iso(0x8800, 0);
        iso.replace(0x8001, 5, "CD001");
        iso.replace(0x8028, 11, "LINUXMINT21");
        iso[510] = char(0x55);
        iso[511] = char(0xAA);
        QVariantMap info = ImageIo::inspect(file(u"mint.iso"_s, iso));
        QVERIFY(info.value(u"valid"_s).toBool());
        QCOMPARE(info.value(u"kind"_s).toString(), u"iso"_s);
        QCOMPARE(info.value(u"label"_s).toString(), u"LINUXMINT21"_s);
        QVERIFY(info.value(u"hybrid"_s).toBool());
        QVERIFY(info.value(u"warning"_s).toString().isEmpty());

        // Sans secteur de démarrage : valable, mais prévenu
        iso[510] = 0;
        info = ImageIo::inspect(file(u"windows.iso"_s, iso));
        QVERIFY(info.value(u"valid"_s).toBool());
        QVERIFY(!info.value(u"warning"_s).toString().isEmpty());
    }

    void inspectRefusals()
    {
        QVERIFY(!ImageIo::inspect(dir.filePath(u"absent.iso"_s)).value(u"valid"_s).toBool());
        QVERIFY(!ImageIo::inspect(file(u"tiny.img"_s, QByteArray(100, 'x'))).value(u"valid"_s).toBool());
        QByteArray gzip = QByteArray::fromHex("1f8b0800") + QByteArray(2000, 'x');
        const QVariantMap packed = ImageIo::inspect(file(u"disk.img.gz"_s, gzip));
        QVERIFY(!packed.value(u"valid"_s).toBool());
        QVERIFY(packed.value(u"warning"_s).toString().contains(u"compressée"_s));
    }

    void writeThenVerify()
    {
        // Pas un multiple de 4 Mio ni de 4 Kio : la fin de l'image compte aussi
        const QByteArray data = pattern(9 * 1024 * 1024 + 777);
        const QString source = file(u"source.img"_s, data);
        const QString device = file(u"device.bin"_s, QByteArray(12 * 1024 * 1024, '\xff'));

        QFile target(device);
        QVERIFY(target.open(QIODevice::ReadWrite));
        std::atomic_bool cancel { false };
        qint64 last = 0;
        const auto result = ImageIo::write(source, target.handle(), cancel, [&last](qint64 done) { last = done; });
        QVERIFY2(result.ok, qPrintable(result.error));
        QCOMPARE(result.bytes, qint64(data.size()));
        QCOMPARE(last, qint64(data.size()));

        target.seek(0);
        QCOMPARE(target.read(data.size()), data);
        // Au-delà de l'image, le support n'est pas touché
        QCOMPARE(target.read(4), QByteArray(4, '\xff'));

        const auto good = ImageIo::verify(source, target.handle(), cancel, {});
        QVERIFY2(good.ok, qPrintable(good.error));
        QCOMPARE(good.bytes, qint64(data.size()));

        // Un octet qui diffère à la fin : la vérification le trouve
        target.seek(data.size() - 1);
        target.write("Z", 1);
        target.flush();
        const auto bad = ImageIo::verify(source, target.handle(), cancel, {});
        QVERIFY(!bad.ok);
        QVERIFY(!bad.cancelled);
        QVERIFY(!bad.error.isEmpty());
    }

    void cancelStopsTheCopy()
    {
        const QString source = file(u"big.img"_s, pattern(10 * 1024 * 1024));
        QFile target(file(u"target.bin"_s, QByteArray()));
        QVERIFY(target.open(QIODevice::ReadWrite));
        std::atomic_bool cancel { false };
        const auto result = ImageIo::write(source, target.handle(), cancel, [&cancel](qint64) { cancel = true; });
        QVERIFY(result.cancelled);
        QVERIFY(!result.ok);
        QVERIFY(target.size() < 10 * 1024 * 1024);
    }

    void missingSource()
    {
        QFile target(file(u"t.bin"_s, QByteArray()));
        QVERIFY(target.open(QIODevice::ReadWrite));
        std::atomic_bool cancel { false };
        const auto result = ImageIo::write(dir.filePath(u"nope.img"_s), target.handle(), cancel, {});
        QVERIFY(!result.ok);
        QVERIFY(!result.error.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestDisks)
#include "tst_disks.moc"
