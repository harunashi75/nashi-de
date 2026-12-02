#include "pactlprocess.h"

#include <QProcessEnvironment>
#include <QTimer>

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
}

// Lance pactl sans bloquer et arrête la commande si elle dépasse le délai.
void Pactl::run(
    QObject *context,
    const QStringList &args,
    std::function<void(bool, const QByteArray &)> done
)
{
    auto *proc = new QProcess(context);
    proc->setProcessEnvironment(pactlEnvironment());
    proc->setStandardErrorFile(QProcess::nullDevice());

    QObject::connect(
        proc,
        &QProcess::finished,
        context,
        [proc, done](int exitCode, QProcess::ExitStatus status)
        {
            done(status == QProcess::NormalExit && exitCode == 0,
                 proc->readAllStandardOutput());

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

PactlMonitor::PactlMonitor(QObject *parent)
    : QObject(parent)
{
    m_process.setProcessEnvironment(pactlEnvironment());
    m_process.setStandardErrorFile(QProcess::nullDevice());
    m_process.setProgram(QStringLiteral("pactl"));
    m_process.setArguments({QStringLiteral("subscribe")});

    connect(&m_process, &QProcess::started, this, &PactlMonitor::connected);
    connect(&m_process, &QProcess::readyReadStandardOutput, this, [this]()
    {
        m_buffer += m_process.readAllStandardOutput();
        qsizetype end;
        while ((end = m_buffer.indexOf('\n')) >= 0) {
            const QByteArray line = m_buffer.left(end);
            m_buffer.remove(0, end + 1);
            emit eventReceived(line);
        }
    });
    const auto restart = [this]()
    {
        m_buffer.clear();
        QTimer::singleShot(MonitorRestartDelayMs, this, [this]() { m_process.start(); });
    };
    connect(&m_process, &QProcess::finished, this, restart);
    connect(&m_process, &QProcess::errorOccurred, this, [restart](QProcess::ProcessError error)
    {
        if (error == QProcess::FailedToStart)
            restart();
    });

    m_process.start();
}

PactlMonitor::~PactlMonitor()
{
    m_process.disconnect(this);
    if (m_process.state() != QProcess::NotRunning) {
        m_process.kill();
        m_process.waitForFinished(500);
    }
}
