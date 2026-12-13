#include "resourcemonitor.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAddressEntry>
#include <QNetworkInterface>
#include <QSet>
#include <QStorageInfo>

#include <algorithm>

namespace {

// Les fichiers de /proc annoncent une taille nulle : lire d'un bloc
QByteArray readAll(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

QString readText(const QString &path)
{
    return QString::fromUtf8(readAll(path)).trimmed();
}

// « 32K », « 18432K », « 2M » → octets
double parseCacheSize(const QString &text)
{
    const double number = text.chopped(1).toDouble();
    if (text.endsWith(u'K'))
        return number * 1024;
    if (text.endsWith(u'M'))
        return number * 1024 * 1024;
    return text.toDouble();
}

} // namespace

ResourceMonitor::ResourceMonitor(QObject *parent, const QString &procPath, const QString &sysPath,
    const QString &pciIdsPath)
    : QObject(parent)
    , m_procPath(procPath)
    , m_sysPath(sysPath)
    , m_pciIdsPath(pciIdsPath.isEmpty() ? QStringLiteral("/usr/share/hwdata/pci.ids") : pciIdsPath)
{
    m_timer.setInterval(1000);
    connect(&m_timer, &QTimer::timeout, this, &ResourceMonitor::refresh);
}

void ResourceMonitor::setActive(bool active)
{
    if (active == m_timer.isActive())
        return;

    if (active) {
        // Les compteurs se comparent d'une lecture à l'autre : repartir de zéro
        m_cores.clear();
        m_cpuTotal = {};
        m_diskCounters.clear();
        m_netCounters.clear();
        m_clock.invalidate();
        refresh();
        m_timer.start();
        QTimer::singleShot(300, this, &ResourceMonitor::refresh);
    } else {
        m_timer.stop();
    }
    emit activeChanged();
}

void ResourceMonitor::setInterval(int milliseconds)
{
    milliseconds = qBound(250, milliseconds, 10000);
    if (milliseconds == m_timer.interval())
        return;
    m_timer.setInterval(milliseconds);
    emit intervalChanged();
}

void ResourceMonitor::push(History *history, double value)
{
    history->append(value);
    if (history->size() > HistoryLength)
        history->remove(0, history->size() - HistoryLength);
}

QVariantList ResourceMonitor::list(const History &history)
{
    QVariantList out;
    out.reserve(history.size());
    for (double value : history)
        out.append(value);
    return out;
}

void ResourceMonitor::refresh()
{
    const double elapsed = m_clock.isValid() ? double(m_clock.nsecsElapsed()) / 1e9 : 0;
    m_clock.start();

    QVariantList resources;
    resources.append(refreshCpu(elapsed));
    resources.append(refreshMemory());
    refreshDisks(elapsed, &resources);
    refreshNetworks(elapsed, &resources);
    refreshGpus(&resources);
    m_resources = resources;
    emit updated();
}

// ---------------------------------------------------------------- CPU

void ResourceMonitor::loadCpuInfo()
{
    m_cpuInfoLoaded = true;
    QVariantMap info;

    const QList<QByteArray> lines = readAll(m_procPath + QStringLiteral("/cpuinfo")).split('\n');
    QString model;
    QSet<QString> sockets;
    QSet<QString> cores;
    QString physical;
    int logical = 0;
    bool virtualization = false;
    bool hypervisor = false;
    for (const QByteArray &line : lines) {
        const int colon = line.indexOf(':');
        if (colon < 0)
            continue;
        const QByteArray key = line.left(colon).trimmed();
        const QString value = QString::fromUtf8(line.mid(colon + 1)).trimmed();
        if (key == "model name" && model.isEmpty()) {
            model = value.simplified();
        } else if (key == "processor") {
            ++logical;
        } else if (key == "physical id") {
            physical = value;
            sockets.insert(value);
        } else if (key == "core id") {
            cores.insert(physical + u'/' + value);
        } else if (key == "flags" && logical == 1) {
            const QStringList flags = value.split(u' ');
            virtualization = flags.contains(u"vmx") || flags.contains(u"svm");
            hypervisor = flags.contains(u"hypervisor");
        }
    }
    info[QStringLiteral("model")] = model;
    info[QStringLiteral("threads")] = logical;
    info[QStringLiteral("sockets")] = qMax(1, int(sockets.size()));
    info[QStringLiteral("cores")] = cores.isEmpty() ? logical : int(cores.size());
    info[QStringLiteral("virtualization")] = virtualization;
    info[QStringLiteral("hypervisor")] = hypervisor;

    // Caches : une entrée par (niveau, type, cœurs qui la partagent)
    const QString cpuDir = m_sysPath + QStringLiteral("/devices/system/cpu/");
    QSet<QString> seen;
    double l1d = 0, l1i = 0, l2 = 0, l3 = 0;
    const QStringList cpus = QDir(cpuDir).entryList({ QStringLiteral("cpu[0-9]*") }, QDir::Dirs);
    for (const QString &cpu : cpus) {
        const QString cacheDir = cpuDir + cpu + QStringLiteral("/cache/");
        const QStringList indexes = QDir(cacheDir).entryList({ QStringLiteral("index*") }, QDir::Dirs);
        for (const QString &index : indexes) {
            const QString base = cacheDir + index + u'/';
            const QString level = readText(base + QStringLiteral("level"));
            const QString type = readText(base + QStringLiteral("type"));
            const QString key = level + type + readText(base + QStringLiteral("shared_cpu_list"));
            if (seen.contains(key))
                continue;
            seen.insert(key);
            const double size = parseCacheSize(readText(base + QStringLiteral("size")));
            if (level == u"1")
                (type == u"Instruction" ? l1i : l1d) += size;
            else if (level == u"2")
                l2 += size;
            else if (level == u"3")
                l3 += size;
        }
    }
    info[QStringLiteral("l1d")] = l1d;
    info[QStringLiteral("l1i")] = l1i;
    info[QStringLiteral("l2")] = l2;
    info[QStringLiteral("l3")] = l3;

    const QString cpufreq = cpuDir + QStringLiteral("cpu0/cpufreq/");
    info[QStringLiteral("maxFrequency")] = readText(cpufreq + QStringLiteral("cpuinfo_max_freq")).toDouble() / 1000;
    info[QStringLiteral("minFrequency")] = readText(cpufreq + QStringLiteral("cpuinfo_min_freq")).toDouble() / 1000;
    info[QStringLiteral("governor")] = readText(cpufreq + QStringLiteral("scaling_governor"));
    m_cpuInfo = info;
}

// Température du processeur : coretemp (Intel), k10temp (AMD)
double ResourceMonitor::cpuTemperature() const
{
    const QString hwmon = m_sysPath + QStringLiteral("/class/hwmon/");
    const QStringList sensors = QDir(hwmon).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &sensor : sensors) {
        const QString name = readText(hwmon + sensor + QStringLiteral("/name"));
        if (name == u"coretemp" || name == u"k10temp" || name == u"zenpower") {
            // Intel : temp1 est le paquet ; AMD : temp1 est Tctl
            return readText(hwmon + sensor + QStringLiteral("/temp1_input")).toDouble() / 1000;
        }
    }
    return 0;
}

QVariantMap ResourceMonitor::refreshCpu(double)
{
    if (!m_cpuInfoLoaded)
        loadCpuInfo();

    // « cpu » puis « cpuN » : user nice system idle iowait irq softirq steal
    const QList<QByteArray> lines = readAll(m_procPath + QStringLiteral("/stat")).split('\n');
    double usage = 0;
    QList<double> coreUsage;
    int coreIndex = 0;
    for (const QByteArray &line : lines) {
        if (!line.startsWith("cpu"))
            continue;
        const QList<QByteArray> fields = line.simplified().split(' ');
        if (fields.size() < 6)
            continue;
        quint64 total = 0;
        for (int i = 1; i < qMin(fields.size(), qsizetype(9)); ++i)
            total += fields.at(i).toULongLong();
        const CpuCounters now { total, fields.at(4).toULongLong() + fields.at(5).toULongLong() };

        CpuCounters *before = nullptr;
        if (fields.first() == "cpu") {
            before = &m_cpuTotal;
        } else {
            if (m_cores.size() <= coreIndex)
                m_cores.resize(coreIndex + 1);
            before = &m_cores[coreIndex];
        }
        double busy = 0;
        if (before->total > 0 && now.total > before->total)
            busy = qBound(0.0, 100 * (1.0 - double(qint64(now.idle - before->idle)) / double(now.total - before->total)), 100.0);
        *before = now;

        if (fields.first() == "cpu")
            usage = busy;
        else {
            coreUsage.append(busy);
            ++coreIndex;
        }
    }
    m_cores.resize(coreIndex);

    Series &series = m_series[QStringLiteral("cpu")];
    push(&series.main, usage);
    m_coreHistory.resize(coreUsage.size());
    QVariantList coreHistory;
    QVariantList coresNow;
    for (int i = 0; i < coreUsage.size(); ++i) {
        push(&m_coreHistory[i], coreUsage.at(i));
        coreHistory.append(QVariant::fromValue(list(m_coreHistory.at(i))));
        coresNow.append(coreUsage.at(i));
    }

    // Fréquence : moyenne des cœurs (cpufreq, sinon cpuinfo)
    double frequency = 0;
    int measured = 0;
    const QString cpuDir = m_sysPath + QStringLiteral("/devices/system/cpu/");
    const int threads = m_cpuInfo.value(QStringLiteral("threads")).toInt();
    for (int i = 0; i < threads; ++i) {
        const double khz = readText(cpuDir + QStringLiteral("cpu") + QString::number(i)
            + QStringLiteral("/cpufreq/scaling_cur_freq")).toDouble();
        if (khz > 0) {
            frequency += khz / 1000;
            ++measured;
        }
    }
    if (measured > 0) {
        frequency /= measured;
    } else {
        const QList<QByteArray> info = readAll(m_procPath + QStringLiteral("/cpuinfo")).split('\n');
        for (const QByteArray &line : info) {
            if (line.startsWith("cpu MHz")) {
                frequency += line.mid(line.indexOf(':') + 1).trimmed().toDouble();
                ++measured;
            }
        }
        if (measured > 0)
            frequency /= measured;
    }

    int processes = 0;
    const QStringList entries = QDir(m_procPath).entryList({ QStringLiteral("[0-9]*") }, QDir::Dirs);
    processes = int(entries.size());
    const QList<QByteArray> load = readAll(m_procPath + QStringLiteral("/loadavg")).simplified().split(' ');
    QVariantList loadAverage;
    for (int i = 0; i < qMin(3, int(load.size())); ++i)
        loadAverage.append(load.at(i).toDouble());
    int threadCount = 0;
    if (load.size() > 3)
        threadCount = load.at(3).mid(load.at(3).indexOf('/') + 1).toInt();
    const double uptime = readAll(m_procPath + QStringLiteral("/uptime")).simplified().split(' ').value(0).toDouble();

    QVariantMap cpu = m_cpuInfo;
    cpu[QStringLiteral("id")] = QStringLiteral("cpu");
    cpu[QStringLiteral("kind")] = QStringLiteral("cpu");
    cpu[QStringLiteral("title")] = tr("Processeur");
    cpu[QStringLiteral("name")] = m_cpuInfo.value(QStringLiteral("model"));
    cpu[QStringLiteral("value")] = usage;
    cpu[QStringLiteral("fixedScale")] = true;
    cpu[QStringLiteral("history")] = list(series.main);
    cpu[QStringLiteral("history2")] = QVariantList();
    cpu[QStringLiteral("frequency")] = frequency;
    cpu[QStringLiteral("temperature")] = cpuTemperature();
    cpu[QStringLiteral("coreUsage")] = coresNow;
    cpu[QStringLiteral("coreHistory")] = coreHistory;
    cpu[QStringLiteral("processes")] = processes;
    cpu[QStringLiteral("threadCount")] = threadCount;
    cpu[QStringLiteral("uptime")] = uptime;
    cpu[QStringLiteral("load")] = loadAverage;
    return cpu;
}

// ------------------------------------------------------------- mémoire

QVariantMap ResourceMonitor::refreshMemory()
{
    double total = 0, free = 0, available = 0, buffers = 0, cached = 0, reclaimable = 0;
    double shared = 0, swapTotal = 0, swapFree = 0, dirty = 0;
    const QList<QByteArray> lines = readAll(m_procPath + QStringLiteral("/meminfo")).split('\n');
    for (const QByteArray &line : lines) {
        const QList<QByteArray> parts = line.simplified().split(' ');
        if (parts.size() < 2)
            continue;
        const double bytes = parts.at(1).toDouble() * 1024;
        const QByteArray &key = parts.first();
        if (key == "MemTotal:") total = bytes;
        else if (key == "MemFree:") free = bytes;
        else if (key == "MemAvailable:") available = bytes;
        else if (key == "Buffers:") buffers = bytes;
        else if (key == "Cached:") cached = bytes;
        else if (key == "SReclaimable:") reclaimable = bytes;
        else if (key == "Shmem:") shared = bytes;
        else if (key == "SwapTotal:") swapTotal = bytes;
        else if (key == "SwapFree:") swapFree = bytes;
        else if (key == "Dirty:") dirty = bytes;
    }
    const double used = qMax(0.0, total - available);
    const double swapUsed = qMax(0.0, swapTotal - swapFree);
    const double percent = total > 0 ? 100 * used / total : 0;

    Series &series = m_series[QStringLiteral("memory")];
    push(&series.main, percent);
    push(&series.second, swapTotal > 0 ? 100 * swapUsed / swapTotal : 0);

    QVariantMap memory;
    memory[QStringLiteral("id")] = QStringLiteral("memory");
    memory[QStringLiteral("kind")] = QStringLiteral("memory");
    memory[QStringLiteral("title")] = tr("Mémoire");
    memory[QStringLiteral("name")] = QString();
    memory[QStringLiteral("value")] = percent;
    memory[QStringLiteral("fixedScale")] = true;
    memory[QStringLiteral("history")] = list(series.main);
    memory[QStringLiteral("history2")] = QVariantList();
    memory[QStringLiteral("swapHistory")] = list(series.second);
    memory[QStringLiteral("total")] = total;
    memory[QStringLiteral("used")] = used;
    memory[QStringLiteral("available")] = available;
    memory[QStringLiteral("free")] = free;
    memory[QStringLiteral("buffers")] = buffers;
    memory[QStringLiteral("cached")] = cached + reclaimable;
    memory[QStringLiteral("shared")] = shared;
    memory[QStringLiteral("dirty")] = dirty;
    memory[QStringLiteral("swapTotal")] = swapTotal;
    memory[QStringLiteral("swapUsed")] = swapUsed;
    return memory;
}

// -------------------------------------------------------------- disques

void ResourceMonitor::refreshDisks(double elapsed, QVariantList *out)
{
    const QString block = m_sysPath + QStringLiteral("/block/");
    const QStringList disks = QDir(block).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    const QList<QStorageInfo> volumes = QStorageInfo::mountedVolumes();
    static const QStringList ignored { QStringLiteral("loop"), QStringLiteral("ram"), QStringLiteral("zram"),
        QStringLiteral("dm-"), QStringLiteral("md"), QStringLiteral("sr"), QStringLiteral("fd"),
        QStringLiteral("nbd") };

    QHash<QString, DiskCounters> counters;
    for (const QString &disk : disks) {
        const bool skip = std::any_of(ignored.cbegin(), ignored.cend(),
            [&disk](const QString &prefix) { return disk.startsWith(prefix); });
        const QString path = block + disk;
        const quint64 sectors = readText(path + QStringLiteral("/size")).toULongLong();
        if (skip || sectors == 0)
            continue;

        // Champs de stat : 0 lectures, 2 secteurs lus, 3 ms de lecture,
        // 4 écritures, 6 secteurs écrits, 7 ms d'écriture, 9 temps occupé
        const QList<QByteArray> fields = readAll(path + QStringLiteral("/stat")).simplified().split(' ');
        if (fields.size() < 10)
            continue;
        const DiskCounters now { fields.at(0).toULongLong(), fields.at(4).toULongLong(),
            fields.at(2).toULongLong(), fields.at(6).toULongLong(), fields.at(3).toULongLong(),
            fields.at(7).toULongLong(), fields.at(9).toULongLong() };
        counters.insert(disk, now);

        double activity = 0, readRate = 0, writeRate = 0, response = 0;
        const auto before = m_diskCounters.constFind(disk);
        if (elapsed > 0 && before != m_diskCounters.constEnd() && now.busyMs >= before->busyMs
            && now.readSectors >= before->readSectors && now.writtenSectors >= before->writtenSectors) {
            activity = qMin(100.0, double(now.busyMs - before->busyMs) / (elapsed * 10));
            // Les secteurs de ces compteurs font toujours 512 octets
            readRate = double(now.readSectors - before->readSectors) * 512 / elapsed;
            writeRate = double(now.writtenSectors - before->writtenSectors) * 512 / elapsed;
            const quint64 operations = (now.reads - before->reads) + (now.writes - before->writes);
            if (operations > 0)
                response = double((now.readMs - before->readMs) + (now.writeMs - before->writeMs)) / double(operations);
        }

        // Volumes montés qui appartiennent à ce disque
        double used = 0, mountedTotal = 0;
        bool system = false;
        for (const QStorageInfo &volume : volumes) {
            const QString device = QFileInfo(QString::fromUtf8(volume.device())).fileName();
            if (device == disk || QFileInfo::exists(path + u'/' + device + QStringLiteral("/partition"))) {
                used += double(volume.bytesTotal() - volume.bytesFree());
                mountedTotal += double(volume.bytesTotal());
                system = system || volume.isRoot();
            }
        }

        const bool usb = QFileInfo(path).canonicalFilePath().contains(QStringLiteral("/usb"));
        QString type;
        if (usb)
            type = QStringLiteral("USB");
        else if (disk.startsWith(u"nvme"))
            type = QStringLiteral("SSD NVMe");
        else if (disk.startsWith(u"mmcblk"))
            type = tr("Carte mémoire");
        else if (readText(path + QStringLiteral("/queue/rotational")) == u"1")
            type = tr("Disque dur");
        else
            type = QStringLiteral("SSD");

        const QString model = readText(path + QStringLiteral("/device/model")).simplified();

        Series &series = m_series[QStringLiteral("disk:") + disk];
        push(&series.main, activity);
        push(&series.second, readRate);
        push(&series.third, writeRate);

        QVariantMap map;
        map[QStringLiteral("id")] = QStringLiteral("disk:") + disk;
        map[QStringLiteral("kind")] = QStringLiteral("disk");
        map[QStringLiteral("title")] = tr("Disque %1 (%2)").arg(counters.size() - 1).arg(disk);
        map[QStringLiteral("device")] = disk;
        map[QStringLiteral("name")] = model.isEmpty() ? disk : model;
        map[QStringLiteral("type")] = type;
        map[QStringLiteral("system")] = system;
        map[QStringLiteral("value")] = activity;
        map[QStringLiteral("fixedScale")] = true;
        map[QStringLiteral("history")] = list(series.main);
        map[QStringLiteral("history2")] = QVariantList();
        map[QStringLiteral("readHistory")] = list(series.second);
        map[QStringLiteral("writeHistory")] = list(series.third);
        map[QStringLiteral("readRate")] = readRate;
        map[QStringLiteral("writeRate")] = writeRate;
        map[QStringLiteral("response")] = response;
        map[QStringLiteral("capacity")] = double(sectors) * 512;
        map[QStringLiteral("used")] = used;
        map[QStringLiteral("mountedTotal")] = mountedTotal;
        out->append(map);
    }
    m_diskCounters = counters;
}

// --------------------------------------------------------------- réseau

void ResourceMonitor::refreshNetworks(double elapsed, QVariantList *out)
{
    static const QStringList ignored { QStringLiteral("lo"), QStringLiteral("veth"), QStringLiteral("docker"),
        QStringLiteral("br-"), QStringLiteral("virbr") };

    QHash<QString, NetCounters> counters;
    const QList<QByteArray> lines = readAll(m_procPath + QStringLiteral("/net/dev")).split('\n');
    for (const QByteArray &line : lines) {
        const int colon = line.indexOf(':');
        if (colon < 0)
            continue;
        const QString name = QString::fromUtf8(line.left(colon)).trimmed();
        const bool skip = std::any_of(ignored.cbegin(), ignored.cend(),
            [&name](const QString &prefix) { return name == prefix || (prefix != u"lo" && name.startsWith(prefix)); });
        if (skip)
            continue;

        // Champs : 0 octets reçus, 8 octets envoyés
        const QList<QByteArray> fields = line.mid(colon + 1).simplified().split(' ');
        if (fields.size() < 9)
            continue;
        const NetCounters now { fields.at(0).toULongLong(), fields.at(8).toULongLong() };
        counters.insert(name, now);

        double received = 0, sent = 0;
        const auto before = m_netCounters.constFind(name);
        if (elapsed > 0 && before != m_netCounters.constEnd() && now.received >= before->received
            && now.sent >= before->sent) {
            received = double(now.received - before->received) / elapsed;
            sent = double(now.sent - before->sent) / elapsed;
        }

        const QString base = m_sysPath + QStringLiteral("/class/net/") + name + u'/';
        const bool wireless = QFileInfo::exists(base + QStringLiteral("wireless"))
            || QFileInfo::exists(base + QStringLiteral("phy80211"));
        const bool bridge = QFileInfo::exists(base + QStringLiteral("device")) || wireless;

        QStringList addresses4, addresses6;
        const QNetworkInterface interface = QNetworkInterface::interfaceFromName(name);
        if (interface.isValid()) {
            const QList<QNetworkAddressEntry> entries = interface.addressEntries();
            for (const QNetworkAddressEntry &entry : entries) {
                const QHostAddress address = entry.ip();
                if (address.protocol() == QAbstractSocket::IPv4Protocol)
                    addresses4.append(address.toString());
                else if (address.protocol() == QAbstractSocket::IPv6Protocol)
                    addresses6.append(address.toString().section(u'%', 0, 0));
            }
        }

        Series &series = m_series[QStringLiteral("net:") + name];
        push(&series.main, received);
        push(&series.second, sent);

        QString type = wireless ? QStringLiteral("Wi-Fi")
            : bridge ? QStringLiteral("Ethernet") : tr("Virtuelle");

        QVariantMap map;
        map[QStringLiteral("id")] = QStringLiteral("net:") + name;
        map[QStringLiteral("kind")] = QStringLiteral("network");
        map[QStringLiteral("title")] = type + QStringLiteral(" (") + name + u')';
        map[QStringLiteral("device")] = name;
        map[QStringLiteral("name")] = name;
        map[QStringLiteral("type")] = type;
        map[QStringLiteral("state")] = readText(base + QStringLiteral("operstate"));
        map[QStringLiteral("value")] = received + sent;
        map[QStringLiteral("fixedScale")] = false;
        map[QStringLiteral("history")] = list(series.main);
        map[QStringLiteral("history2")] = list(series.second);
        map[QStringLiteral("receiveRate")] = received;
        map[QStringLiteral("sendRate")] = sent;
        map[QStringLiteral("received")] = double(now.received);
        map[QStringLiteral("sent")] = double(now.sent);
        map[QStringLiteral("ipv4")] = addresses4.join(QStringLiteral(", "));
        map[QStringLiteral("ipv6")] = addresses6.join(QStringLiteral(", "));
        map[QStringLiteral("mac")] = readText(base + QStringLiteral("address"));
        map[QStringLiteral("speed")] = readText(base + QStringLiteral("speed")).toDouble(); // Mb/s, -1 inconnu
        map[QStringLiteral("mtu")] = readText(base + QStringLiteral("mtu")).toInt();
        out->append(map);
    }
    m_netCounters = counters;
}

// ------------------------------------------------------------------ GPU

// Nom lu dans la base des identifiants PCI : fournisseur puis périphérique
QString ResourceMonitor::gpuName(const QString &device) const
{
    const auto known = m_gpuNames.constFind(device);
    if (known != m_gpuNames.constEnd())
        return *known;
    const QString name = readGpuName(device);
    m_gpuNames.insert(device, name);
    return name;
}

QString ResourceMonitor::readGpuName(const QString &device) const
{
    const QString vendor = readText(device + QStringLiteral("vendor")).mid(2).toLower();
    const QString id = readText(device + QStringLiteral("device")).mid(2).toLower();
    if (vendor.isEmpty() || id.isEmpty())
        return {};

    QFile file(m_pciIdsPath);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    QString vendorName;
    bool inVendor = false;
    while (!file.atEnd()) {
        const QByteArray raw = file.readLine();
        if (raw.startsWith('#') || raw.trimmed().isEmpty())
            continue;
        if (!raw.startsWith('\t')) {
            inVendor = raw.startsWith(vendor.toLatin1() + "  ");
            if (inVendor)
                vendorName = QString::fromUtf8(raw.mid(vendor.size()).trimmed());
            else if (!vendorName.isEmpty())
                break;
        } else if (inVendor && !raw.startsWith("\t\t") && raw.mid(1).startsWith(id.toLatin1() + "  ")) {
            QString name = QString::fromUtf8(raw.mid(1 + id.size()).trimmed());
            // « Navi 31 [Radeon RX 7900 XT/7900 XTX] » : le nom commercial est entre crochets
            const int open = name.indexOf(u'[');
            const int close = name.lastIndexOf(u']');
            if (open >= 0 && close > open)
                name = name.mid(open + 1, close - open - 1);
            if (vendorName.startsWith(u"Advanced"))
                vendorName = QStringLiteral("AMD");
            return (vendorName.isEmpty() ? QString() : vendorName + u' ') + name;
        }
    }
    return {};
}

void ResourceMonitor::refreshGpus(QVariantList *out)
{
    const QString drm = m_sysPath + QStringLiteral("/class/drm/");
    const QStringList cards = QDir(drm).entryList({ QStringLiteral("card[0-9]*") }, QDir::Dirs, QDir::Name);
    QVariantList gpus;
    for (const QString &card : cards) {
        if (card.contains(u'-'))
            continue;
        const QString device = drm + card + QStringLiteral("/device/");
        bool ok = false;
        const double busy = readText(device + QStringLiteral("gpu_busy_percent")).toDouble(&ok);
        if (!ok)
            continue;

        const double vramTotal = readText(device + QStringLiteral("mem_info_vram_total")).toDouble();
        const double vramUsed = readText(device + QStringLiteral("mem_info_vram_used")).toDouble();
        const double gttTotal = readText(device + QStringLiteral("mem_info_gtt_total")).toDouble();
        const double gttUsed = readText(device + QStringLiteral("mem_info_gtt_used")).toDouble();

        double temperature = 0, power = 0, powerCap = 0, fan = 0, hwmonCore = 0, hwmonMemory = 0;
        const QString hwmon = device + QStringLiteral("hwmon/");
        const QStringList sensors = QDir(hwmon).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        if (!sensors.isEmpty()) {
            const QString sensor = hwmon + sensors.first() + u'/';
            temperature = readText(sensor + QStringLiteral("temp1_input")).toDouble() / 1000;
            power = readText(sensor + QStringLiteral("power1_average")).toDouble() / 1e6;
            powerCap = readText(sensor + QStringLiteral("power1_cap")).toDouble() / 1e6;
            fan = readText(sensor + QStringLiteral("fan1_input")).toDouble();
            // Fréquences instantanées (Hz), même entre deux paliers DPM
            for (int i = 1; i <= 4; ++i) {
                const QString label = readText(sensor + QStringLiteral("freq") + QString::number(i) + QStringLiteral("_label"));
                const double mhz = readText(sensor + QStringLiteral("freq") + QString::number(i) + QStringLiteral("_input")).toDouble() / 1e6;
                if (label == u"sclk")
                    hwmonCore = mhz;
                else if (label == u"mclk")
                    hwmonMemory = mhz;
            }
        }

        // Fréquence active : la ligne marquée « * » de pp_dpm_sclk / mclk
        const auto activeClock = [&device](const QString &file) {
            const QList<QByteArray> lines = readAll(device + file).split('\n');
            for (const QByteArray &line : lines) {
                if (line.trimmed().endsWith('*')) {
                    const QByteArray field = line.mid(line.indexOf(':') + 1).trimmed();
                    return field.left(field.indexOf("Mhz", 0)).toDouble();
                }
            }
            return 0.0;
        };

        const QString id = QStringLiteral("gpu:") + card;
        Series &series = m_series[id];
        push(&series.main, busy);
        push(&series.second, vramTotal > 0 ? 100 * vramUsed / vramTotal : 0);

        QVariantMap map;
        map[QStringLiteral("id")] = id;
        map[QStringLiteral("kind")] = QStringLiteral("gpu");
        map[QStringLiteral("title")] = QStringLiteral("GPU");
        map[QStringLiteral("name")] = gpuName(device);
        map[QStringLiteral("driver")] = QFileInfo(device + QStringLiteral("driver")).symLinkTarget().section(u'/', -1);
        map[QStringLiteral("value")] = qBound(0.0, busy, 100.0);
        map[QStringLiteral("fixedScale")] = true;
        map[QStringLiteral("history")] = list(series.main);
        map[QStringLiteral("history2")] = QVariantList();
        map[QStringLiteral("memoryHistory")] = list(series.second);
        map[QStringLiteral("vramUsed")] = vramUsed;
        map[QStringLiteral("vramTotal")] = vramTotal;
        map[QStringLiteral("gttUsed")] = gttUsed;
        map[QStringLiteral("gttTotal")] = gttTotal;
        map[QStringLiteral("temperature")] = temperature;
        map[QStringLiteral("power")] = power;
        map[QStringLiteral("powerCap")] = powerCap;
        map[QStringLiteral("fan")] = fan;
        map[QStringLiteral("coreClock")] = hwmonCore > 0 ? hwmonCore : activeClock(QStringLiteral("pp_dpm_sclk"));
        map[QStringLiteral("memoryClock")] = hwmonMemory > 0 ? hwmonMemory : activeClock(QStringLiteral("pp_dpm_mclk"));
        gpus.append(map);
    }

    // Plusieurs cartes : numéroter leur titre
    for (int i = 0; i < gpus.size(); ++i) {
        QVariantMap map = gpus.at(i).toMap();
        if (gpus.size() > 1)
            map[QStringLiteral("title")] = QStringLiteral("GPU ") + QString::number(i);
        out->append(map);
    }
}
