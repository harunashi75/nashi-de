#include "audiocontrol.h"

#include "controls/controllogic.h"

AudioControl::AudioControl(QObject *parent)
    : QObject(parent)
    , m_audioMonitor(this)
{
    m_refreshTimer.setSingleShot(true);
    m_refreshTimer.setInterval(50);

    connect(
        &m_refreshTimer,
        &QTimer::timeout,
        this,
        &AudioControl::refreshAudioState
    );

    connect(&m_audioMonitor, &PactlMonitor::connected, this, &AudioControl::scheduleRefresh);
    connect(&m_audioMonitor, &PactlMonitor::eventReceived, this, [this](const QByteArray &line)
    {
        if (Pactl::isVolumeEvent(line))
            scheduleRefresh();
    });
    refreshAudioState();
    refreshOutputs();
}

int AudioControl::volume() const
{
    return m_volume;
}

bool AudioControl::muted() const
{
    return m_muted;
}

QVariantList AudioControl::outputs() const
{
    return m_outputs;
}

void AudioControl::refreshOutputs()
{
    if (m_outputsBusy)
        return;

    m_outputsBusy = true;

    Pactl::run(this, { QStringLiteral("get-default-sink") },
               [this](bool ok, const QByteArray &defaultOutput)
    {
        const QString defaultSink = QString::fromUtf8(defaultOutput).trimmed();

        if (!ok) {
            m_outputsBusy = false;
            return;
        }

        Pactl::run(this, { QStringLiteral("--format=json"), QStringLiteral("list"), QStringLiteral("sinks") },
                   [this, defaultSink](bool listed, const QByteArray &json)
        {
            m_outputsBusy = false;

            if (!listed)
                return;

            const QVariantList sinks = Pactl::parseSinks(json, defaultSink);

            if (sinks == m_outputs)
                return;

            m_outputs = sinks;
            emit outputsChanged();
        });
    });
}

void AudioControl::setOutput(const QString &name)
{
    if (name.isEmpty())
        return;

    Pactl::run(this, { QStringLiteral("set-default-sink"), name },
               [this, name](bool ok, const QByteArray &)
    {
        if (!ok)
            return;

        // Les flux en cours passent sur la nouvelle sortie, comme GNOME
        Pactl::run(this, { QStringLiteral("list"), QStringLiteral("short"), QStringLiteral("sink-inputs") },
                   [this, name](bool listed, const QByteArray &output)
        {
            if (listed) {
                const QList<QByteArray> lines = output.split('\n');

                for (const QByteArray &line : lines) {
                    const QByteArray id = line.split('\t').value(0).trimmed();

                    if (!id.isEmpty() && id.at(0) >= '0' && id.at(0) <= '9')
                        Pactl::run(this, { QStringLiteral("move-sink-input"), QString::fromLatin1(id), name },
                                   [](bool, const QByteArray &) {});
                }
            }

            refreshOutputs();
            scheduleRefresh();
        });
    });
}

void AudioControl::scheduleRefresh()
{
    m_refreshTimer.start();
}

void AudioControl::refreshAudioState()
{
    refreshOutputs();

    Pactl::run(
        this,
        { QStringLiteral("get-sink-volume"), QStringLiteral("@DEFAULT_SINK@") },
        [this](bool ok, const QByteArray &output)
        {
            // Pendant un réglage, l'état lu serait déjà dépassé et
            // ferait sauter le curseur en arrière.
            if (!ok || m_volumeBusy || m_pendingVolume >= 0)
                return;

            const std::optional<int> realVolume = Pactl::parseVolume(output);

            if (!realVolume || m_volume == *realVolume)
                return;

            m_volume = *realVolume;
            emit volumeChanged();
        }
    );

    Pactl::run(
        this,
        { QStringLiteral("get-sink-mute"), QStringLiteral("@DEFAULT_SINK@") },
        [this](bool ok, const QByteArray &output)
        {
            if (!ok)
                return;

            const std::optional<bool> realMuted = Pactl::parseMute(output);

            if (!realMuted || m_muted == *realMuted)
                return;

            m_muted = *realMuted;
            emit mutedChanged();
        }
    );
}

void AudioControl::setVolume(int level)
{
    level = qBound(0, level, 100);

    // Affichage immédiat ; pactl suit en arrière-plan
    if (m_volume != level) {
        m_volume = level;
        emit volumeChanged();
    }

    m_pendingVolume = level;

    if (!m_volumeBusy)
        sendVolume();
}

void AudioControl::sendVolume()
{
    const int level = m_pendingVolume;

    m_pendingVolume = -1;
    m_volumeBusy = true;

    Pactl::run(
        this,
        {
            QStringLiteral("set-sink-volume"),
            QStringLiteral("@DEFAULT_SINK@"),
            QStringLiteral("%1%").arg(level),
        },
        [this](bool, const QByteArray &)
        {
            m_volumeBusy = false;

            if (m_pendingVolume >= 0) {
                sendVolume();
                return;
            }

            // Relit la vraie valeur une fois le réglage terminé
            scheduleRefresh();
        }
    );
}

void AudioControl::setMuted(bool muted)
{
    Pactl::run(
        this,
        {
            QStringLiteral("set-sink-mute"),
            QStringLiteral("@DEFAULT_SINK@"),
            muted ? QStringLiteral("1") : QStringLiteral("0"),
        },
        [this](bool, const QByteArray &)
        {
            scheduleRefresh();
        }
    );
}

void AudioControl::toggleMute()
{
    setMuted(!m_muted);
}

void AudioControl::toggleMicrophone()
{
    if (m_microphoneBusy)
        return;
    m_microphoneBusy = true;
    Pactl::run(this, {QStringLiteral("get-default-source")}, [this](bool ok, const QByteArray &output) {
        const QString source = QString::fromUtf8(output).trimmed();
        // Une source « monitor » représente la sortie audio, pas un micro.
        if (!ok || source.isEmpty() || source.endsWith(QLatin1String(".monitor"))) {
            m_microphoneBusy = false;
            return;
        }
        Pactl::run(this, {QStringLiteral("set-source-mute"), source, QStringLiteral("toggle")},
                   [this, source](bool changed, const QByteArray &) {
            if (!changed) {
                m_microphoneBusy = false;
                return;
            }
            Pactl::run(this, {QStringLiteral("get-source-mute"), source}, [this](bool read, const QByteArray &state) {
                m_microphoneBusy = false;
                if (read) {
                    if (const auto muted = Pactl::parseMute(state))
                        emit microphoneToggled(*muted);
                }
            });
        });
    });
}
