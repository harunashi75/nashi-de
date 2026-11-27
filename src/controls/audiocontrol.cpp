#include "audiocontrol.h"

#include <QDebug>
#include <QRegularExpression>

AudioControl::AudioControl(QObject *parent)
    : QObject(parent)
{
    updateVolume();
    updateMute();
    startAudioMonitor();
}

AudioControl::~AudioControl()
{
    if (!m_audioMonitor)
        return;

    if (m_audioMonitor->state() == QProcess::NotRunning)
        return;

    m_audioMonitor->terminate();

    if (!m_audioMonitor->waitForFinished(500)) {
        m_audioMonitor->kill();
        m_audioMonitor->waitForFinished(500);
    }
}

int AudioControl::volume() const
{
    return m_volume;
}

void AudioControl::updateVolume()
{
    QProcess proc;

    proc.start(
        QStringLiteral("pactl"),
        QStringList()
            << QStringLiteral("get-sink-volume")
            << QStringLiteral("@DEFAULT_SINK@")
    );

    if (!proc.waitForFinished(2000))
        return;

    const QString output =
        QString::fromUtf8(
            proc.readAllStandardOutput()
        );

    QRegularExpression regex(
        QStringLiteral("(\\d+)%")
    );

    const QRegularExpressionMatch match =
        regex.match(output);

    if (!match.hasMatch())
        return;

    const int realVolume =
        match.captured(1).toInt();

    if (m_volume == realVolume)
        return;

    m_volume = realVolume;

    emit volumeChanged();
}

bool AudioControl::muted() const
{
    return m_muted;
}

void AudioControl::updateMute()
{
    QProcess proc;

    proc.start(
        QStringLiteral("pactl"),
        QStringList()
            << QStringLiteral("get-sink-mute")
            << QStringLiteral("@DEFAULT_SINK@")
    );

    if (!proc.waitForFinished(2000))
        return;

    if (
        proc.exitStatus() != QProcess::NormalExit
        || proc.exitCode() != 0
    ) {
        return;
    }

    const QString output =
        QString::fromUtf8(
            proc.readAllStandardOutput()
        ).trimmed();

    const bool realMuted =
        output.endsWith(
            QStringLiteral("yes"),
            Qt::CaseInsensitive
        );

    if (m_muted == realMuted)
        return;

    m_muted = realMuted;

    emit mutedChanged();
}

void AudioControl::setVolume(int level)
{
    level = qBound(0, level, 100);

    QProcess proc;

    proc.start(
        QStringLiteral("pactl"),
        QStringList()
            << QStringLiteral("set-sink-volume")
            << QStringLiteral("@DEFAULT_SINK@")
            << QStringLiteral("%1%").arg(level)
    );

    if (!proc.waitForFinished(2000))
        return;

    if (
        proc.exitStatus() != QProcess::NormalExit
        || proc.exitCode() != 0
    ) {
        return;
    }

    updateVolume();
}

void AudioControl::setMuted(bool muted)
{
    QProcess proc;

    proc.start(
        QStringLiteral("pactl"),
        QStringList()
            << QStringLiteral("set-sink-mute")
            << QStringLiteral("@DEFAULT_SINK@")
            << (
                muted
                    ? QStringLiteral("1")
                    : QStringLiteral("0")
            )
    );

    if (!proc.waitForFinished(2000))
        return;

    if (
        proc.exitStatus() != QProcess::NormalExit
        || proc.exitCode() != 0
    ) {
        return;
    }

    updateMute();
}

void AudioControl::toggleMute()
{
    setMuted(!m_muted);
}

void AudioControl::refreshAudioState()
{
    updateVolume();
    updateMute();
}

void AudioControl::startAudioMonitor()
{
    if (m_audioMonitor)
        return;

    m_audioMonitor =
        new QProcess(this);

    connect(
        m_audioMonitor,
        &QProcess::readyReadStandardOutput,
        this,
        [this]()
        {
            const QByteArray output =
                m_audioMonitor
                    ->readAllStandardOutput();

            if (output.isEmpty())
                return;

            refreshAudioState();
        }
    );

    connect(
        m_audioMonitor,
        &QProcess::readyReadStandardError,
        this,
        [this]()
        {
            m_audioMonitor
                ->readAllStandardError();
        }
    );

    m_audioMonitor->start(
        QStringLiteral("pactl"),
        QStringList()
            << QStringLiteral("subscribe")
    );

    if (!m_audioMonitor->waitForStarted(2000)) {
        qWarning()
            << "Nashi AudioControl:"
            << "impossible de démarrer le moniteur audio:"
            << m_audioMonitor->errorString();
    }
}