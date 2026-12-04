#include "systemstats.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStorageInfo>

namespace {

// Les fichiers de /proc annoncent une taille nulle : lire d'un bloc
QByteArray readAll(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

} // namespace

SystemStats::SystemStats(QObject *parent, const QString &procPath, const QString &sysPath)
    : QObject(parent)
    , m_procPath(procPath)
    , m_sysPath(sysPath)
{
    m_timer.setInterval(2000);
    connect(&m_timer, &QTimer::timeout, this, &SystemStats::refresh);
}

void SystemStats::setActive(bool active)
{
    if (active == m_timer.isActive())
        return;

    if (active) {
        m_lastTotal = 0;
        m_diskCounters.clear();
        refresh();
        m_timer.start();
        // Le CPU se mesure entre deux lectures : la seconde vient vite
        QTimer::singleShot(500, this, &SystemStats::refresh);
    } else {
        m_timer.stop();
    }
    emit activeChanged();
}

void SystemStats::refresh()
{
    // Ligne « cpu » : user nice system idle iowait irq softirq steal
    // (guest est déjà compté dans user)
    const QByteArray stat = readAll(m_procPath + QStringLiteral("/stat"));
    const QList<QByteArray> fields = stat.left(stat.indexOf('\n')).simplified().split(' ');
    if (fields.size() > 5 && fields.first() == "cpu") {
        quint64 total = 0;
        for (int i = 1; i < qMin(fields.size(), qsizetype(9)); ++i)
            total += fields.at(i).toULongLong();
        const quint64 idle = fields.at(4).toULongLong() + fields.at(5).toULongLong();

        if (m_lastTotal > 0 && total > m_lastTotal) {
            const double busy = 1.0 - double(qint64(idle - m_lastIdle)) / double(total - m_lastTotal);
            m_cpu = qBound(0.0, 100 * busy, 100.0);
        }
        m_lastTotal = total;
        m_lastIdle = idle;
    }

    double available = 0;
    double swapFree = 0;
    const QList<QByteArray> lines = readAll(m_procPath + QStringLiteral("/meminfo")).split('\n');
    for (const QByteArray &line : lines) {
        const QList<QByteArray> parts = line.simplified().split(' ');
        if (parts.size() < 2)
            continue;
        const double bytes = parts.at(1).toDouble() * 1024;
        if (parts.first() == "MemTotal:")
            m_memoryTotal = bytes;
        else if (parts.first() == "MemAvailable:")
            available = bytes;
        else if (parts.first() == "SwapTotal:")
            m_swapTotal = bytes;
        else if (parts.first() == "SwapFree:")
            swapFree = bytes;
    }
    m_memoryUsed = qMax(0.0, m_memoryTotal - available);
    m_swapUsed = qMax(0.0, m_swapTotal - swapFree);

    // Comme df : la place réservée à root ne compte pas comme libre
    const QStorageInfo root = QStorageInfo::root();
    m_diskUsed = double(root.bytesTotal() - root.bytesFree());
    m_diskTotal = m_diskUsed + double(root.bytesAvailable());

    refreshGpu();
    refreshUsbDisks();

    emit updated();
}

// S'il y a plusieurs cartes, celle qui a le plus de mémoire vidéo
// (la carte dédiée plutôt que le GPU du processeur)
void SystemStats::refreshGpu()
{
    m_gpuAvailable = false;
    m_gpu = m_gpuMemoryUsed = m_gpuMemoryTotal = m_gpuTemperature = 0;

    const QString drm = m_sysPath + QStringLiteral("/class/drm/");
    const QStringList cards = QDir(drm).entryList({ QStringLiteral("card*") }, QDir::Dirs);
    for (const QString &card : cards) {
        const QString device = drm + card + QStringLiteral("/device/");
        bool ok = false;
        const double busy = readAll(device + QStringLiteral("gpu_busy_percent")).trimmed().toDouble(&ok);
        const double total = readAll(device + QStringLiteral("mem_info_vram_total")).trimmed().toDouble();
        if (!ok || (m_gpuAvailable && total <= m_gpuMemoryTotal))
            continue;

        m_gpuAvailable = true;
        m_gpu = qBound(0.0, busy, 100.0);
        m_gpuMemoryTotal = total;
        m_gpuMemoryUsed = readAll(device + QStringLiteral("mem_info_vram_used")).trimmed().toDouble();
        m_gpuTemperature = 0;
        const QString hwmon = device + QStringLiteral("hwmon/");
        const QStringList sensors = QDir(hwmon).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        if (!sensors.isEmpty())
            m_gpuTemperature = readAll(hwmon + sensors.first() + QStringLiteral("/temp1_input"))
                .trimmed().toDouble() / 1000;
    }
}

void SystemStats::refreshUsbDisks()
{
    const double elapsed = m_diskClock.isValid() ? double(m_diskClock.nsecsElapsed()) / 1e9 : 0;
    m_diskClock.start();

    QHash<QString, DiskCounters> counters;
    m_usbDisks.clear();
    const QList<QStorageInfo> volumes = QStorageInfo::mountedVolumes();
    const QString block = m_sysPath + QStringLiteral("/block/");
    const QStringList disks = QDir(block).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString &disk : disks) {
        const QString path = block + disk;
        // Le chemin réel du périphérique passe par son bus. Taille
        // nulle : lecteur de cartes vide
        if (!QFileInfo(path).canonicalFilePath().contains(QStringLiteral("/usb"))
            || readAll(path + QStringLiteral("/size")).trimmed().toULongLong() == 0)
            continue;

        // Champs : 3 secteurs lus, 7 secteurs écrits, 10 temps occupé (ms)
        const QList<QByteArray> fields = readAll(path + QStringLiteral("/stat")).simplified().split(' ');
        if (fields.size() < 10)
            continue;
        const DiskCounters now { fields.at(2).toULongLong(), fields.at(6).toULongLong(),
            fields.at(9).toULongLong() };
        counters.insert(disk, now);

        double activity = 0;
        double readRate = 0;
        double writeRate = 0;
        const auto before = m_diskCounters.constFind(disk);
        if (elapsed > 0 && before != m_diskCounters.constEnd()
            && now.busyMs >= before->busyMs && now.readSectors >= before->readSectors
            && now.writtenSectors >= before->writtenSectors) {
            activity = qMin(100.0, double(now.busyMs - before->busyMs) / (elapsed * 10));
            // Les secteurs de ces compteurs font toujours 512 octets
            readRate = double(now.readSectors - before->readSectors) * 512 / elapsed;
            writeRate = double(now.writtenSectors - before->writtenSectors) * 512 / elapsed;
        }

        double used = 0;
        double total = 0;
        for (const QStorageInfo &volume : volumes) {
            const QString device = QFileInfo(QString::fromUtf8(volume.device())).fileName();
            if (device == disk || QFileInfo::exists(path + u'/' + device + QStringLiteral("/partition"))) {
                used += double(volume.bytesTotal() - volume.bytesFree());
                total += double(volume.bytesTotal());
            }
        }

        const QString model = QString::fromUtf8(readAll(path + QStringLiteral("/device/model"))).trimmed();
        m_usbDisks.append(QVariantMap {
            { QStringLiteral("name"), model.isEmpty() ? disk : model },
            { QStringLiteral("activity"), activity },
            { QStringLiteral("readRate"), readRate },
            { QStringLiteral("writeRate"), writeRate },
            { QStringLiteral("used"), used },
            { QStringLiteral("total"), total },
        });
    }
    m_diskCounters = counters;
}
