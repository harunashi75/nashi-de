#include "systemstats.h"

#include <QFile>
#include <QStorageInfo>

namespace {

// Les fichiers de /proc annoncent une taille nulle : lire d'un bloc
QByteArray readAll(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

} // namespace

SystemStats::SystemStats(QObject *parent, const QString &procPath)
    : QObject(parent)
    , m_procPath(procPath)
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

    emit updated();
}
