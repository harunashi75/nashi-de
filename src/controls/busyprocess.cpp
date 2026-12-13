#include "busyprocess.h"

#include <QCoreApplication>

BusyProcess::BusyProcess(QObject *parent, const QString &procPath)
    : QObject(parent)
    , m_model(nullptr, procPath)
{
    m_model.setInterval(1500);
    m_model.setSortKey(QStringLiteral("cpu"));
    m_model.setOnlyMine(true);
    m_model.setGrouped(false);
    connect(&m_model, &ProcessModel::activeChanged, this, &BusyProcess::activeChanged);
    connect(&m_model, &ProcessModel::totalsChanged, this, &BusyProcess::update);
}

void BusyProcess::setActive(bool active)
{
    if (active == m_model.active())
        return;
    m_model.setActive(active);
    if (!active && !m_name.isEmpty()) {
        m_name.clear();
        m_pid = 0;
        m_cpu = 0;
        emit changed();
    }
}

void BusyProcess::update()
{
    QString name;
    int pid = 0;
    double cpu = 0;
    if (m_model.rowCount() > 0 && m_model.sortKey() == QStringLiteral("cpu") && m_model.sortDescending()) {
        const QModelIndex first = m_model.index(0);
        name = m_model.data(first, ProcessModel::NameRole).toString();
        pid = m_model.data(first, ProcessModel::PidRole).toInt();
        cpu = m_model.data(first, ProcessModel::CpuRole).toDouble();
    }
    if (name == m_name && pid == m_pid && qFuzzyCompare(cpu + 1, m_cpu + 1))
        return;
    m_name = name;
    m_pid = pid;
    m_cpu = cpu;
    emit changed();
}

bool BusyProcess::isProtected(const QString &name, int pid)
{
    if (pid == QCoreApplication::applicationPid())
        return true;
    static const QStringList prefixes = {
        QStringLiteral("kwin"), QStringLiteral("nashi-desktop"), QStringLiteral("nashi-session"),
        QStringLiteral("nashi-supervisor"), QStringLiteral("systemd"), QStringLiteral("dbus"),
        QStringLiteral("pipewire"), QStringLiteral("wireplumber"), QStringLiteral("Xwayland"),
        QStringLiteral("greetd"), QStringLiteral("nashi-greeter"), QStringLiteral("kscreenlocker"),
    };
    for (const QString &prefix : prefixes) {
        if (name.startsWith(prefix, Qt::CaseInsensitive))
            return true;
    }
    return false;
}

QVariantList BusyProcess::programs(int count) const
{
    QVariantList result;
    for (const QVariant &entry : m_model.cells(count)) {
        QVariantMap program = entry.toMap();
        program.insert(QStringLiteral("protected"), isProtected(program.value(QStringLiteral("name")).toString(), 0));
        result.append(program);
    }
    return result;
}

bool BusyProcess::terminate(const QString &key)
{
    if (!key.startsWith(QStringLiteral("g:")) || isProtected(key.mid(2), 0))
        return false;
    return m_model.send(key, QStringLiteral("term"));
}

bool BusyProcess::terminate()
{
    if (!canTerminate())
        return false;
    return m_model.terminate(m_pid);
}
