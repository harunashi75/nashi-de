#include "systeminfo.h"

#include <QFile>
#include <QSysInfo>
#include <QtGlobal>

namespace
{
// Première ligne de /proc/<file> qui commence par `key`, sans la clé
QString procValue(const QString &file, const QString &key)
{
    QFile f(QStringLiteral("/proc/") + file);

    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};

    // Pas de atEnd() : les fichiers de /proc annoncent une taille
    // nulle, la boucle s'arrêterait avant la première ligne.
    const QStringList lines =
        QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'));

    for (const QString &line : lines) {
        if (line.startsWith(key)) {
            const int colon = line.indexOf(QLatin1Char(':'));
            return line.mid(colon + 1).trimmed();
        }
    }

    return {};
}
}

SystemInfo::SystemInfo(QObject *parent)
    : QObject(parent)
{
    // « AMD Ryzen 7 5800X 8-Core Processor » : espaces multiples réduits
    m_cpuModel = procValue(QStringLiteral("cpuinfo"),
                           QStringLiteral("model name"))
                     .simplified();

    // « 32791004 kB » -> « 31,3 Go »
    const QString memTotal = procValue(QStringLiteral("meminfo"),
                                       QStringLiteral("MemTotal"));
    const double kib = memTotal.section(QLatin1Char(' '), 0, 0).toDouble();

    if (kib > 0) {
        m_memory = QString::number(kib / 1024.0 / 1024.0, 'f', 1)
                       .replace(QLatin1Char('.'), QLatin1Char(','))
                   + QStringLiteral(" Go");
    }
}

QString SystemInfo::nashiVersion() const
{
    return QStringLiteral(NASHI_VERSION);
}

QString SystemInfo::osName() const
{
    return QSysInfo::prettyProductName();
}

QString SystemInfo::kernel() const
{
    return QSysInfo::kernelType() + QLatin1Char(' ')
           + QSysInfo::kernelVersion();
}

QString SystemInfo::hostName() const
{
    return QSysInfo::machineHostName();
}

QString SystemInfo::userName() const
{
    return qEnvironmentVariable("USER");
}

QString SystemInfo::cpuModel() const
{
    return m_cpuModel.isEmpty() ? QSysInfo::currentCpuArchitecture()
                                : m_cpuModel;
}

QString SystemInfo::memory() const
{
    return m_memory;
}

QString SystemInfo::qtVersion() const
{
    return QString::fromLatin1(qVersion());
}
