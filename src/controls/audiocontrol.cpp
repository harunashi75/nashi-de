#include "audiocontrol.h"

#include <QDebug>
#include <QProcessEnvironment>
#include <QRegularExpression>

#include <functional>

namespace
{
constexpr int CommandTimeoutMs = 3000;
constexpr int MonitorRestartDelayMs = 2000;

QProcessEnvironment pactlEnvironment()
{
    // Sortie en anglais, quelle que soit la langue de la session
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
    return env;
}

// Lance pactl sans bloquer. `done` reçoit le succès et la sortie
// standard ; un pactl qui ne répond pas est tué au bout du délai.
void runPactl(
    QObject *context,
    const QStringList &args,
    std::function<void(bool, const QByteArray &)> done = {}
)
{
    auto *proc = new QProcess(context);
    proc->setProcessEnvironment(pactlEnvironment());

    QObject::connect(
        proc,
        &QProcess::finished,
        context,
        [proc, done](int exitCode, QProcess::ExitStatus status)
        {
            if (done) {
                done(
                    status == QProcess::NormalExit && exitCode == 0,
                    proc->readAllStandardOutput()
                );
            }

            proc->deleteLater();
        }
    );

    QObject::connect(
        proc,
        &QProcess::errorOccurred,
        context,
        [proc, done](QProcess::ProcessError error)
        {
            // finished() n'est pas émis si le programme n'a pas démarré
            if (error != QProcess::FailedToStart)
                return;

            if (done)
                done(false, {});

            proc->deleteLater();
        }
    );

    QTimer::singleShot(CommandTimeoutMs, proc, [proc]()
    {
        if (proc->state() != QProcess::NotRunning)
            proc->kill();
    });

    proc->start(QStringLiteral("pactl"), args);
}
}

AudioControl::AudioControl(QObject *parent)
    : QObject(parent)
{
    m_refreshTimer.setSingleShot(true);
    m_refreshTimer.setInterval(50);

    connect(
        &m_refreshTimer,
        &QTimer::timeout,
        this,
        &AudioControl::refreshAudioState
    );

    refreshAudioState();
    startAudioMonitor();
}

AudioControl::~AudioControl()
{
    if (!m_audioMonitor)
        return;

    // Pas de redémarrage du moniteur pendant la fermeture
    m_audioMonitor->disconnect(this);

    if (m_audioMonitor->state() != QProcess::NotRunning) {
        m_audioMonitor->kill();
        m_audioMonitor->waitForFinished(500);
    }
}

int AudioControl::volume() const
{
    return m_volume;
}

bool AudioControl::muted() const
{
    return m_muted;
}

void AudioControl::scheduleRefresh()
{
    m_refreshTimer.start();
}

void AudioControl::refreshAudioState()
{
    runPactl(
        this,
        { QStringLiteral("get-sink-volume"), QStringLiteral("@DEFAULT_SINK@") },
        [this](bool ok, const QByteArray &output)
        {
            // Pendant un réglage, l'état lu serait déjà dépassé et
            // ferait sauter le curseur en arrière.
            if (!ok || m_volumeBusy || m_pendingVolume >= 0)
                return;

            static const QRegularExpression regex(QStringLiteral("(\\d+)%"));

            const QRegularExpressionMatch match =
                regex.match(QString::fromUtf8(output));

            if (!match.hasMatch())
                return;

            const int realVolume = match.captured(1).toInt();

            if (m_volume == realVolume)
                return;

            m_volume = realVolume;
            emit volumeChanged();
        }
    );

    runPactl(
        this,
        { QStringLiteral("get-sink-mute"), QStringLiteral("@DEFAULT_SINK@") },
        [this](bool ok, const QByteArray &output)
        {
            if (!ok)
                return;

            const bool realMuted =
                QString::fromUtf8(output).trimmed().endsWith(
                    QStringLiteral("yes"),
                    Qt::CaseInsensitive
                );

            if (m_muted == realMuted)
                return;

            m_muted = realMuted;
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

    runPactl(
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
    runPactl(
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

void AudioControl::startAudioMonitor()
{
    if (!m_audioMonitor) {
        m_audioMonitor = new QProcess(this);
        m_audioMonitor->setProcessEnvironment(pactlEnvironment());

        connect(
            m_audioMonitor,
            &QProcess::readyReadStandardOutput,
            this,
            [this]()
            {
                const QByteArray output =
                    m_audioMonitor->readAllStandardOutput();

                // « Event 'change' on sink #56 », « … on server » quand
                // la sortie par défaut change. Le reste (clients,
                // sources…) n'intéresse pas le volume.
                if (output.contains("sink") || output.contains("server"))
                    scheduleRefresh();
            }
        );

        connect(
            m_audioMonitor,
            &QProcess::readyReadStandardError,
            this,
            [this]()
            {
                m_audioMonitor->readAllStandardError();
            }
        );

        connect(
            m_audioMonitor,
            &QProcess::errorOccurred,
            this,
            [this](QProcess::ProcessError error)
            {
                if (error == QProcess::FailedToStart) {
                    qWarning()
                        << "Nashi AudioControl:"
                        << "impossible de démarrer le moniteur audio:"
                        << m_audioMonitor->errorString();
                }
            }
        );

        // pipewire-pulse redémarré : on se réabonne et on relit l'état
        connect(
            m_audioMonitor,
            &QProcess::finished,
            this,
            [this]()
            {
                QTimer::singleShot(MonitorRestartDelayMs, this, [this]()
                {
                    startAudioMonitor();
                    scheduleRefresh();
                });
            }
        );
    }

    if (m_audioMonitor->state() != QProcess::NotRunning)
        return;

    m_audioMonitor->start(
        QStringLiteral("pactl"),
        { QStringLiteral("subscribe") }
    );
}
