#include "processmodel.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <algorithm>
#include <signal.h>
#include <unistd.h>

namespace {

QByteArray readAll(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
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

    const Process &process = m_rows.at(index.row());
    switch (role) {
    case PidRole: return process.pid;
    case NameRole: return process.name;
    case CpuRole: return process.cpu;
    case MemoryRole: return process.memory;
    default: return {};
    }
}

QHash<int, QByteArray> ProcessModel::roleNames() const
{
    return { { PidRole, "pid" }, { NameRole, "name" }, { CpuRole, "cpu" }, { MemoryRole, "memory" } };
}

void ProcessModel::setActive(bool active)
{
    if (active == m_timer.isActive())
        return;

    if (active) {
        refresh();
        m_timer.start();
    } else {
        m_timer.stop();
    }
    emit activeChanged();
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
    emit sortKeyChanged();
    rebuild();
}

// « pid (nom) état … » : le nom peut contenir espaces et parenthèses
bool ProcessModel::parseStat(const QByteArray &stat, Process *process)
{
    const int open = stat.indexOf('(');
    const int close = stat.lastIndexOf(')');
    if (open < 0 || close < open)
        return false;

    // Champs à partir du 3e (état) : utime 14, stime 15, starttime 22,
    // rss 24 (en pages)
    const QList<QByteArray> fields = stat.mid(close + 1).simplified().split(' ');
    if (fields.size() < 22)
        return false;

    process->pid = stat.left(open).trimmed().toInt();
    process->name = QString::fromUtf8(stat.mid(open + 1, close - open - 1));
    process->ticks = fields.at(11).toULongLong() + fields.at(12).toULongLong();
    process->startTime = fields.at(19).toULongLong();
    process->memory = fields.at(21).toDouble() * double(sysconf(_SC_PAGESIZE));
    return process->pid > 0;
}

void ProcessModel::refresh()
{
    const QByteArray cpuStat = readAll(m_procPath + QStringLiteral("/stat"));
    const QList<QByteArray> cpuFields = cpuStat.left(cpuStat.indexOf('\n')).simplified().split(' ');
    quint64 cpuTotal = 0;
    for (int i = 1; i < qMin(cpuFields.size(), qsizetype(9)); ++i)
        cpuTotal += cpuFields.at(i).toULongLong();
    const double elapsed = m_lastCpuTotal > 0 ? double(cpuTotal - m_lastCpuTotal) : 0;
    m_lastCpuTotal = cpuTotal;

    // Les processus des autres comptes ne peuvent pas être arrêtés :
    // seuls ceux de l'utilisateur sont listés
    const uint user = getuid();
    QHash<int, Process> processes;
    const QStringList entries = QDir(m_procPath).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &entry : entries) {
        bool number = false;
        entry.toInt(&number);
        const QString directory = m_procPath + u'/' + entry;
        if (!number || QFileInfo(directory).ownerId() != user)
            continue;

        Process process;
        if (!parseStat(readAll(directory + QStringLiteral("/stat")), &process))
            continue;

        // stat tronque le nom à 15 caractères : la ligne de commande
        // donne le nom entier
        const QByteArray command = readAll(directory + QStringLiteral("/cmdline"));
        const QString program = QFileInfo(QString::fromUtf8(command.left(command.indexOf('\0')))).fileName();
        if (program.startsWith(process.name))
            process.name = program;

        const Process previous = m_processes.value(process.pid);
        if (elapsed > 0 && previous.startTime == process.startTime && process.ticks >= previous.ticks)
            process.cpu = qMin(100.0, 100 * double(process.ticks - previous.ticks) / elapsed);
        processes.insert(process.pid, process);
    }
    m_processes = processes;
    rebuild();
}

void ProcessModel::rebuild()
{
    QList<Process> rows;
    for (const Process &process : std::as_const(m_processes)) {
        if (process.name.contains(m_filter, Qt::CaseInsensitive))
            rows.append(process);
    }

    std::sort(rows.begin(), rows.end(), [this](const Process &a, const Process &b) {
        if (m_sortKey == u"cpu" && a.cpu != b.cpu)
            return a.cpu > b.cpu;
        if (m_sortKey == u"name") {
            const int order = a.name.compare(b.name, Qt::CaseInsensitive);
            if (order != 0)
                return order < 0;
        } else if (a.memory != b.memory) {
            return a.memory > b.memory;
        }
        return a.pid < b.pid;
    });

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
}

bool ProcessModel::terminate(int pid)
{
    const auto listed = m_processes.constFind(pid);
    Process current;
    if (pid <= 1 || listed == m_processes.constEnd()
        || !parseStat(readAll(m_procPath + u'/' + QString::number(pid) + QStringLiteral("/stat")), &current)
        || current.startTime != listed->startTime)
        return false;

    return ::kill(pid, SIGTERM) == 0;
}
