#include "processmodel.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <algorithm>
#include <pwd.h>
#include <signal.h>
#include <unistd.h>

namespace {

QByteArray readAll(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

QString stateText(QChar state)
{
    switch (state.toLatin1()) {
    case 'R': return QCoreApplication::translate("ProcessModel", "En cours");
    case 'S': return QCoreApplication::translate("ProcessModel", "En veille");
    case 'D': return QCoreApplication::translate("ProcessModel", "Attente disque");
    case 'T':
    case 't': return QCoreApplication::translate("ProcessModel", "Suspendu");
    case 'Z': return QCoreApplication::translate("ProcessModel", "Zombie");
    case 'I': return QCoreApplication::translate("ProcessModel", "Inactif");
    default: return QString(state);
    }
}

} // namespace

ProcessModel::ProcessModel(QObject *parent, const QString &procPath)
    : QAbstractListModel(parent)
    , m_procPath(procPath)
{
    m_timer.setInterval(2000);
    connect(&m_timer, &QTimer::timeout, this, &ProcessModel::refresh);
}

int ProcessModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant ProcessModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid))
        return {};

    const Row &row = m_rows.at(index.row());
    const Process &process = row.process;
    switch (role) {
    case KeyRole: return row.key;
    case PidRole: return process.pid;
    case NameRole: return process.name;
    case UserRole: return process.user;
    case StateRole: return stateText(process.state);
    case ThreadsRole: return process.threads;
    case CpuRole: return process.cpu;
    case MemoryRole: return process.memory;
    case DiskRole: return process.diskRead + process.diskWrite;
    case CommandRole: return process.command;
    case CountRole: return row.count;
    case DepthRole: return row.depth;
    case ExpandedRole: return row.expanded;
    case OwnRole: return process.uid == getuid();
    default: return {};
    }
}

QHash<int, QByteArray> ProcessModel::roleNames() const
{
    return {
        { KeyRole, "key" }, { PidRole, "pid" }, { NameRole, "name" }, { UserRole, "user" },
        { StateRole, "state" }, { ThreadsRole, "threads" }, { CpuRole, "cpu" },
        { MemoryRole, "memory" }, { DiskRole, "disk" }, { CommandRole, "command" },
        { CountRole, "count" }, { DepthRole, "depth" }, { ExpandedRole, "expanded" },
        { OwnRole, "own" },
    };
}

void ProcessModel::setActive(bool active)
{
    if (active == m_timer.isActive())
        return;

    if (active) {
        m_clock.invalidate();
        refresh();
        m_timer.start();
    } else {
        m_timer.stop();
    }
    emit activeChanged();
}

void ProcessModel::setInterval(int milliseconds)
{
    milliseconds = qBound(500, milliseconds, 10000);
    if (milliseconds == m_timer.interval())
        return;
    m_timer.setInterval(milliseconds);
    emit intervalChanged();
}

void ProcessModel::setFilter(const QString &filter)
{
    if (m_filter == filter)
        return;
    m_filter = filter;
    emit filterChanged();
    rebuild();
}

void ProcessModel::setSortKey(const QString &key)
{
    if (m_sortKey == key)
        return;
    m_sortKey = key;
    // Les nombres du plus grand au plus petit, les textes de A à Z
    m_descending = key != u"name" && key != u"user" && key != u"pid";
    emit sortChanged();
    rebuild();
}

void ProcessModel::sortBy(const QString &key)
{
    if (key == m_sortKey) {
        m_descending = !m_descending;
        emit sortChanged();
        rebuild();
    } else {
        setSortKey(key);
    }
}

void ProcessModel::setGrouped(bool grouped)
{
    if (m_grouped == grouped)
        return;
    m_grouped = grouped;
    emit groupedChanged();
    rebuild();
}

void ProcessModel::setOnlyMine(bool onlyMine)
{
    if (m_onlyMine == onlyMine)
        return;
    m_onlyMine = onlyMine;
    emit onlyMineChanged();
    rebuild();
}

void ProcessModel::toggleExpanded(const QString &key)
{
    if (!m_expanded.remove(key))
        m_expanded.insert(key);
    rebuild();
}

QString ProcessModel::userName(uint uid)
{
    auto it = m_users.constFind(uid);
    if (it == m_users.constEnd()) {
        const passwd *entry = getpwuid(uid);
        it = m_users.insert(uid, entry ? QString::fromLocal8Bit(entry->pw_name) : QString::number(uid));
    }
    return *it;
}

// « pid (nom) état … » : le nom peut contenir espaces et parenthèses
bool ProcessModel::parseStat(const QByteArray &stat, Process *process)
{
    const int open = stat.indexOf('(');
    const int close = stat.lastIndexOf(')');
    if (open < 0 || close < open)
        return false;

    // Champs à partir du 3e (état, 0) : ppid 1, utime 11, stime 12,
    // threads 17, starttime 19, rss 21 (en pages)
    const QList<QByteArray> fields = stat.mid(close + 1).simplified().split(' ');
    if (fields.size() < 22)
        return false;

    process->pid = stat.left(open).trimmed().toInt();
    process->name = QString::fromUtf8(stat.mid(open + 1, close - open - 1));
    process->state = fields.at(0).isEmpty() ? QChar(u'?') : QChar(fields.at(0).at(0));
    process->parent = fields.at(1).toInt();
    process->ticks = fields.at(11).toULongLong() + fields.at(12).toULongLong();
    process->threads = qMax(1, fields.at(17).toInt());
    process->startTime = fields.at(19).toULongLong();
    process->memory = fields.at(21).toDouble() * double(sysconf(_SC_PAGESIZE));
    return process->pid > 0;
}

void ProcessModel::refresh()
{
    const double seconds = m_clock.isValid() ? double(m_clock.nsecsElapsed()) / 1e9 : 0;
    m_clock.start();

    const QByteArray cpuStat = readAll(m_procPath + QStringLiteral("/stat"));
    const QList<QByteArray> cpuFields = cpuStat.left(cpuStat.indexOf('\n')).simplified().split(' ');
    quint64 cpuTotal = 0;
    for (int i = 1; i < qMin(cpuFields.size(), qsizetype(9)); ++i)
        cpuTotal += cpuFields.at(i).toULongLong();
    const double elapsed = m_lastCpuTotal > 0 ? double(cpuTotal - m_lastCpuTotal) : 0;
    m_lastCpuTotal = cpuTotal;

    QHash<int, Process> processes;
    const QStringList entries = QDir(m_procPath).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &entry : entries) {
        bool number = false;
        // cppcheck-suppress ignoredReturnValue
        entry.toInt(&number);
        if (!number)
            continue;
        const QString directory = m_procPath + u'/' + entry;

        Process process;
        if (!parseStat(readAll(directory + QStringLiteral("/stat")), &process))
            continue;

        const Process previous = m_processes.value(process.pid);
        const bool same = previous.pid == process.pid && previous.startTime == process.startTime;
        if (same) {
            // Ce qui ne change pas pendant la vie du processus n'est pas relu
            process.uid = previous.uid;
            process.user = previous.user;
            process.command = previous.command;
            process.name = previous.name.startsWith(process.name) ? previous.name : process.name;
        } else {
            process.uid = QFileInfo(directory).ownerId();
            process.user = userName(process.uid);
            // stat tronque le nom à 15 caractères : la ligne de commande
            // donne le nom entier
            QByteArray command = readAll(directory + QStringLiteral("/cmdline"));
            // Les processus du noyau n'ont ni ligne de commande ni mémoire
            if (command.isEmpty() && process.memory == 0)
                continue;
            const QString program = QFileInfo(QString::fromUtf8(command.left(command.indexOf('\0')))).fileName();
            if (program.startsWith(process.name))
                process.name = program;
            command.replace('\0', ' ');
            process.command = QString::fromUtf8(command).trimmed();
        }

        if (same && elapsed > 0 && process.ticks >= previous.ticks)
            process.cpu = qMin(100.0, 100 * double(process.ticks - previous.ticks) / elapsed);

        // Les compteurs d'entrées-sorties ne se lisent que chez soi
        if (process.uid == getuid()) {
            const QList<QByteArray> lines = readAll(directory + QStringLiteral("/io")).split('\n');
            for (const QByteArray &line : lines) {
                if (line.startsWith("read_bytes:"))
                    process.readBytes = line.mid(11).trimmed().toULongLong();
                else if (line.startsWith("write_bytes:"))
                    process.writtenBytes = line.mid(12).trimmed().toULongLong();
            }
            if (same && seconds > 0 && process.readBytes >= previous.readBytes
                && process.writtenBytes >= previous.writtenBytes) {
                process.diskRead = double(process.readBytes - previous.readBytes) / seconds;
                process.diskWrite = double(process.writtenBytes - previous.writtenBytes) / seconds;
            }
        }
        processes.insert(process.pid, process);
    }
    m_processes = processes;
    rebuild();
}

bool ProcessModel::lessThan(const Process &a, const Process &b) const
{
    // Retourne vrai si « a » doit passer avant « b » dans l'ordre choisi
    int order = 0;
    if (m_sortKey == u"name")
        order = a.name.compare(b.name, Qt::CaseInsensitive);
    else if (m_sortKey == u"user")
        order = a.user.compare(b.user, Qt::CaseInsensitive);
    else if (m_sortKey == u"pid")
        order = a.pid - b.pid;
    else if (m_sortKey == u"threads")
        order = a.threads - b.threads;
    else if (m_sortKey == u"disk")
        order = (a.diskRead + a.diskWrite) < (b.diskRead + b.diskWrite) ? -1
            : (a.diskRead + a.diskWrite) > (b.diskRead + b.diskWrite) ? 1 : 0;
    else if (m_sortKey == u"memory")
        order = a.memory < b.memory ? -1 : a.memory > b.memory ? 1 : 0;
    else
        order = a.cpu < b.cpu ? -1 : a.cpu > b.cpu ? 1 : 0;

    if (order != 0)
        return m_descending ? order > 0 : order < 0;
    // Égalité : nom puis PID, pour que l'ordre reste stable
    const int byName = a.name.compare(b.name, Qt::CaseInsensitive);
    return byName != 0 ? byName < 0 : a.pid < b.pid;
}

void ProcessModel::rebuild()
{
    const uint me = getuid();
    QList<Process> shown;
    double totalCpu = 0, totalMemory = 0, totalDisk = 0;
    for (const Process &process : std::as_const(m_processes)) {
        if (m_onlyMine && process.uid != me)
            continue;
        totalCpu += process.cpu;
        totalMemory += process.memory;
        totalDisk += process.diskRead + process.diskWrite;
        if (m_filter.isEmpty() || process.name.contains(m_filter, Qt::CaseInsensitive)
            || process.command.contains(m_filter, Qt::CaseInsensitive)
            || process.user.contains(m_filter, Qt::CaseInsensitive)
            || QString::number(process.pid) == m_filter)
            shown.append(process);
    }
    const auto less = [this](const Process &a, const Process &b) { return lessThan(a, b); };

    QList<Row> rows;
    if (!m_grouped) {
        std::sort(shown.begin(), shown.end(), less);
        for (const Process &process : std::as_const(shown))
            rows.append({ QStringLiteral("p:") + QString::number(process.pid), process, 1, 0, false });
    } else {
        QHash<QString, QList<Process>> groups;
        for (const Process &process : std::as_const(shown))
            groups[process.name].append(process);

        QList<Row> parents;
        for (auto it = groups.begin(); it != groups.end(); ++it) {
            std::sort(it->begin(), it->end(), less);
            Row group;
            group.key = QStringLiteral("g:") + it.key();
            group.count = int(it->size());
            group.expanded = group.count > 1 && m_expanded.contains(group.key);
            group.process = it->first();
            if (group.count > 1) {
                Process &sum = group.process;
                sum.cpu = sum.memory = sum.diskRead = sum.diskWrite = 0;
                sum.threads = 0;
                bool sameUser = true;
                for (const Process &process : std::as_const(*it)) {
                    sum.cpu += process.cpu;
                    sum.memory += process.memory;
                    sum.diskRead += process.diskRead;
                    sum.diskWrite += process.diskWrite;
                    sum.threads += process.threads;
                    sameUser = sameUser && process.user == it->first().user;
                }
                if (!sameUser)
                    sum.user = QString();
                sum.pid = 0;
                sum.command = QString();
                sum.state = QChar();
                sum.uid = me; // « own » : vrai seulement si tous les processus le sont
                for (const Process &process : std::as_const(*it))
                    if (process.uid != me)
                        sum.uid = process.uid;
            } else {
                // Un seul processus : pas de groupe, la ligne est le processus
                group.key = QStringLiteral("p:") + QString::number(group.process.pid);
            }
            parents.append(group);
        }
        std::sort(parents.begin(), parents.end(), [&less](const Row &a, const Row &b) {
            return less(a.process, b.process);
        });
        for (const Row &parent : std::as_const(parents)) {
            rows.append(parent);
            if (parent.expanded) {
                QList<Process> children = groups.value(parent.process.name);
                for (const Process &child : std::as_const(children))
                    rows.append({ QStringLiteral("p:") + QString::number(child.pid), child, 1, 1, false });
            }
        }
    }

    const int before = m_rows.size();
    const int after = rows.size();
    if (after < before) {
        beginRemoveRows({}, after, before - 1);
        m_rows.resize(after);
        endRemoveRows();
    } else if (after > before) {
        beginInsertRows({}, before, after - 1);
        m_rows.resize(after);
        std::copy(rows.cbegin() + before, rows.cend(), m_rows.begin() + before);
        endInsertRows();
    }
    m_rows = rows;
    if (after > 0)
        emit dataChanged(index(0), index(after - 1));
    if (after != before)
        emit countChanged();

    if (totalCpu != m_totalCpu || totalMemory != m_totalMemory || totalDisk != m_totalDisk) {
        m_totalCpu = totalCpu;
        m_totalMemory = totalMemory;
        m_totalDisk = totalDisk;
        emit totalsChanged();
    }
}

QVariantList ProcessModel::cells(int count) const
{
    struct Cell {
        double cpu = 0;
        double memory = 0;
        int count = 0;
        bool own = true;
        bool stopped = true;
    };
    const uint me = ::getuid();
    QHash<QString, Cell> programs;
    for (const Process &process : m_processes) {
        // Les fils du noyau n'ont pas de mémoire à eux
        if (process.memory <= 0)
            continue;
        Cell &cell = programs[process.name];
        cell.cpu += process.cpu;
        cell.memory += process.memory;
        ++cell.count;
        cell.own = cell.own && process.uid == me;
        cell.stopped = cell.stopped && process.state == u'T';
    }

    // La place prise à l'écran : la mémoire, et un processeur occupé compte double
    const auto weight = [](const Cell &cell) { return cell.memory * (1 + cell.cpu / 10); };
    QStringList names = programs.keys();
    std::sort(names.begin(), names.end(), [&](const QString &a, const QString &b) {
        return weight(programs.value(a)) > weight(programs.value(b));
    });

    QVariantList result;
    for (const QString &name : names.first(std::min<qsizetype>(count, names.size()))) {
        const Cell cell = programs.value(name);
        result.append(QVariantMap{ { QStringLiteral("key"), QString(u"g:" + name) }, { QStringLiteral("name"), name },
                                   { QStringLiteral("cpu"), cell.cpu }, { QStringLiteral("memory"), cell.memory },
                                   { QStringLiteral("count"), cell.count }, { QStringLiteral("own"), cell.own },
                                   { QStringLiteral("stopped"), cell.stopped } });
    }
    return result;
}

bool ProcessModel::send(const QString &key, const QString &action)
{
    int signal = 0;
    if (action == u"term")
        signal = SIGTERM;
    else if (action == u"kill")
        signal = SIGKILL;
    else if (action == u"stop")
        signal = SIGSTOP;
    else if (action == u"cont")
        signal = SIGCONT;
    else
        return false;

    QList<Process> targets;
    if (key.startsWith(u"p:")) {
        const auto listed = m_processes.constFind(key.mid(2).toInt());
        if (listed != m_processes.constEnd())
            targets.append(*listed);
    } else if (key.startsWith(u"g:")) {
        for (const Process &process : std::as_const(m_processes)) {
            if (process.name == key.mid(2))
                targets.append(process);
        }
    }
    if (targets.isEmpty())
        return false;

    bool all = true;
    for (const Process &target : std::as_const(targets)) {
        Process current;
        if (target.pid <= 1
            || !parseStat(readAll(m_procPath + u'/' + QString::number(target.pid) + QStringLiteral("/stat")), &current)
            || current.startTime != target.startTime || ::kill(target.pid, signal) != 0)
            all = false;
    }
    return all;
}
