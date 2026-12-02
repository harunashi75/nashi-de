#include "audiosettings.h"

#include "controls/controllogic.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>
#include <memory>

namespace
{
QString deviceKind(bool input)
{
    return input ? QStringLiteral("source") : QStringLiteral("sink");
}

QVariantMap choice(const QString &name, const QString &description)
{
    return {{QStringLiteral("id"), name},
            {QStringLiteral("label"), description.isEmpty() ? name : description}};
}

bool hasChoice(const QVariantMap &state, const QString &key, const QString &id)
{
    const auto choices = state.value(key).toList();
    return std::any_of(choices.cbegin(), choices.cend(), [&id](const QVariant &entry)
    {
        return entry.toMap().value(QStringLiteral("id")).toString() == id;
    });
}

QVariantMap directionState(const QJsonArray &items, const QString &defaultName, bool input)
{
    QVariantList devices;
    QVariantList ports;
    QString activeDevice;
    QString activePort;
    int volume = 0;
    bool muted = false;
    for (const auto &item : items) {
        const QJsonObject device = item.toObject();
        const QString name = device.value(QStringLiteral("name")).toString();
        const QString monitor = device.value(QStringLiteral("monitor_source")).toString();
        if (name.isEmpty() || (input && (!monitor.isEmpty() ||
                            name.endsWith(QLatin1String(".monitor")))))
            continue;

        devices.append(choice(name, device.value(QStringLiteral("description")).toString()));
        if (name != defaultName)
            continue;

        activeDevice = name;
        activePort = device.value(QStringLiteral("active_port")).toString();
        muted = device.value(QStringLiteral("mute")).toBool();
        const auto channels = device.value(QStringLiteral("volume")).toObject();
        for (const auto &channel : channels) {
            const auto percent = channel.toObject().value(QStringLiteral("value_percent")).toString();
            volume = qMax(volume, percent.chopped(1).toInt());
        }
        const auto portList = device.value(QStringLiteral("ports")).toArray();
        for (const auto &entry : portList) {
            const auto port = entry.toObject();
            const QString id = port.value(QStringLiteral("name")).toString();
            const bool available = port.value(QStringLiteral("availability")).toString()
                != QLatin1String("not available");
            if (!id.isEmpty() && (id == activePort || available))
                ports.append(choice(id, port.value(QStringLiteral("description")).toString()));
        }
    }

    return {{QStringLiteral("devices"), devices}, {QStringLiteral("activeDevice"), activeDevice},
            {QStringLiteral("ports"), ports}, {QStringLiteral("activePort"), activePort},
            {QStringLiteral("volume"), volume}, {QStringLiteral("muted"), muted}};
}
}

AudioSettings::AudioSettings(QObject *parent)
    : QObject(parent)
{
    m_refreshTimer.setSingleShot(true);
    m_refreshTimer.setInterval(75);
    connect(&m_refreshTimer, &QTimer::timeout, this, &AudioSettings::refresh);
    connect(&m_monitor, &PactlMonitor::connected, this, &AudioSettings::scheduleRefresh);
    connect(&m_monitor, &PactlMonitor::eventReceived, this, [this](const QByteArray &line)
    {
        if (Pactl::isVolumeEvent(line) || line.contains(" on source #") || line.contains(" on card #"))
            scheduleRefresh();
    });
    scheduleRefresh();
}

void AudioSettings::scheduleRefresh()
{
    if (m_writing || m_reading) {
        m_refreshPending = true;
        return;
    }
    m_refreshTimer.start();
}

void AudioSettings::refresh()
{
    struct Snapshot
    {
        QJsonDocument info;
        QJsonDocument sinks;
        QJsonDocument sources;
        int remaining = 3;
        quint64 revision = 0;
    };
    auto snapshot = std::make_shared<Snapshot>();
    snapshot->revision = m_revision;
    m_reading = true;
    m_refreshPending = false;

    const auto read = [this, snapshot](const QStringList &args, QJsonDocument Snapshot::*field)
    {
        QStringList command{QStringLiteral("--format=json")};
        command.append(args);
        Pactl::run(this, command, [this, snapshot, field](bool ok, const QByteArray &output)
        {
            if (ok)
                snapshot.get()->*field = QJsonDocument::fromJson(output);
            if (--snapshot->remaining != 0)
                return;

            m_reading = false;
            // Une lecture lancée avant une commande peut décrire l’ancien réglage.
            if (snapshot->revision != m_revision) {
                scheduleRefresh();
                return;
            }

            m_ready = true;
            m_available = snapshot->info.isObject() && snapshot->sinks.isArray() && snapshot->sources.isArray();
            const auto info = snapshot->info.object();
            m_output = directionState(snapshot->sinks.array(), info.value(QStringLiteral("default_sink_name")).toString(), false);
            m_input = directionState(snapshot->sources.array(), info.value(QStringLiteral("default_source_name")).toString(), true);
            emit stateChanged();
            if (m_busy) {
                m_busy = false;
                emit busyChanged();
            }
            if (m_refreshPending)
                scheduleRefresh();
        });
    };

    read({QStringLiteral("info")}, &Snapshot::info);
    read({QStringLiteral("list"), QStringLiteral("sinks")}, &Snapshot::sinks);
    read({QStringLiteral("list"), QStringLiteral("sources")}, &Snapshot::sources);
}

void AudioSettings::write(const QStringList &args)
{
    if (!m_available || m_busy)
        return;

    m_refreshTimer.stop();
    m_busy = true;
    m_writing = true;
    ++m_revision;
    emit busyChanged();
    Pactl::run(this, args, [this](bool ok, const QByteArray &)
    {
        m_writing = false;
        if (!ok)
            emit failed(tr("Le réglage audio n’a pas pu être appliqué."));
        scheduleRefresh();
    });
}

QString AudioSettings::activeDevice(bool input) const
{
    return (input ? m_input : m_output).value(QStringLiteral("activeDevice")).toString();
}

void AudioSettings::selectDevice(bool input, const QString &name)
{
    if (hasChoice(input ? m_input : m_output, QStringLiteral("devices"), name))
        write({QStringLiteral("set-default-") + deviceKind(input), name});
}

void AudioSettings::selectPort(bool input, const QString &port)
{
    const auto name = activeDevice(input);
    if (!name.isEmpty() && hasChoice(input ? m_input : m_output, QStringLiteral("ports"), port))
        write({QStringLiteral("set-") + deviceKind(input) + QStringLiteral("-port"), name, port});
}

void AudioSettings::setVolume(bool input, int volume)
{
    const auto name = activeDevice(input);
    if (!name.isEmpty())
        write({QStringLiteral("set-") + deviceKind(input) + QStringLiteral("-volume"),
               name, QStringLiteral("%1%").arg(qBound(0, volume, 100))});
}

void AudioSettings::setMuted(bool input, bool muted)
{
    const auto name = activeDevice(input);
    if (!name.isEmpty())
        write({QStringLiteral("set-") + deviceKind(input) + QStringLiteral("-mute"),
               name, muted ? QStringLiteral("1") : QStringLiteral("0")});
}
