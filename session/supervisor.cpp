#include "sessionprotocol.h"
#include "services/autostart.h"

#include <KSignalHandler>

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QGuiApplication>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>

#include <algorithm>
#include <csignal>
#include <sys/prctl.h>
#include <unistd.h>

namespace {
void prepareChild(QProcess &process)
{
    process.setProcessChannelMode(QProcess::ForwardedChannels);
    // KWin peut arrêter le superviseur directement en fermant la session.
    const pid_t supervisor = ::getpid();
    process.setChildProcessModifier([supervisor] {
        if (::prctl(PR_SET_PDEATHSIG, SIGTERM, 0L, 0L, 0L) != 0 || ::getppid() != supervisor)
            ::_exit(127);
    });
}

void startHelper(QProcess &process, const QString &program, const QStringList &arguments = {})
{
    if (program.isEmpty())
        return;
    prepareChild(process);
    QObject::connect(&process, &QProcess::errorOccurred, &process, [&process, program] {
        qWarning().noquote() << "nashi-session:" << program << process.errorString();
    });
    process.start(program, arguments);
}

// Pont XEmbed → StatusNotifierItem de Plasma, pour les icônes des vieilles
// applications X11. Facultatif : NASHI_XEMBED_PROXY donne son chemin, ou
// « 0 » pour s'en passer ; sinon il est cherché aux endroits habituels.
QString xembedProxyBinary()
{
    const QString chosen = qEnvironmentVariable("NASHI_XEMBED_PROXY");
    if (chosen == QLatin1String("0"))
        return {};
    if (!chosen.isEmpty())
        return chosen;
    QString proxy = QStandardPaths::findExecutable(QStringLiteral("xembedsniproxy"));
    if (proxy.isEmpty() && QFileInfo(QStringLiteral("/usr/libexec/xembedsniproxy")).isExecutable())
        proxy = QStringLiteral("/usr/libexec/xembedsniproxy");
    if (proxy.isEmpty())
        qInfo("nashi-session: xembedsniproxy absent, les icônes XEmbed des applications X11 ne seront pas affichées");
    return proxy;
}

QString placesBinary(const QString &shell)
{
    const QString shellDir = QFileInfo(shell).canonicalPath();
    const auto build = QStringLiteral(NASHI_BUILD_DIR "/apps/places/nashi-places");
    if (shellDir == QStringLiteral(NASHI_BUILD_DIR) && QFileInfo(build).isExecutable())
        return build;
    const auto besideShell = QDir(shellDir).filePath(QStringLiteral("nashi-places"));
    if (!shellDir.isEmpty() && QFileInfo(besideShell).isExecutable())
        return besideShell;
    return QStringLiteral(NASHI_PLACES_BIN);
}
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("nashi-session-supervisor"));
    // Les jobs KIO de l’autostart ne déterminent pas la durée de la session.
    QCoreApplication::setQuitLockEnabled(false);
    app.setQuitOnLastWindowClosed(false);
    if (app.arguments().size() != 2) {
        qCritical("Usage: nashi-session-supervisor <nashi-desktop>");
        return EXIT_FAILURE;
    }

    const QString runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (runtime.isEmpty())
        return EXIT_FAILURE;
    QTemporaryDir session(QDir(runtime).filePath(QStringLiteral("nashi-session-XXXXXX")));
    if (!session.isValid()) {
        qCritical().noquote() << "nashi-session:" << session.errorString();
        return EXIT_FAILURE;
    }
    const QString readyFile = session.filePath(QStringLiteral("shell-ready"));

    QProcess shell;
    QProcess polkitAgent;
    QProcess powerDevil;
    QProcess xembedProxy;
    QProcess filesAutomount;
    prepareChild(shell);
    shell.setProgram(app.arguments().at(1));
    auto environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QLatin1String(NashiSession::ReadyFileVariable), readyFile);
    shell.setProcessEnvironment(environment);

    QTimer startup;
    startup.setInterval(100);
    QObject::connect(&startup, &QTimer::timeout, &app, [&] {
        if (!QFileInfo::exists(readyFile))
            return;
        startup.stop();
        if (qEnvironmentVariableIsEmpty("NASHI_SKIP_HELPERS")) {
            auto *bus = QDBusConnection::sessionBus().interface();
            if (bus && !bus->isServiceRegistered(QStringLiteral("org.kde.Solid.PowerManagement")).value())
                startHelper(powerDevil, qEnvironmentVariable("NASHI_POWERDEVIL"));
            if (!qEnvironmentVariableIsEmpty("DISPLAY"))
                startHelper(xembedProxy, xembedProxyBinary());
            const auto files = placesBinary(shell.program());
            if (QFileInfo(files).isExecutable())
                startHelper(filesAutomount, files, {QStringLiteral("--platform"), QStringLiteral("offscreen"), QStringLiteral("--automount")});
        }
        if (qEnvironmentVariableIsEmpty("NASHI_SKIP_AUTOSTART"))
            startSessionApplications(&app);
    });

    QTimer restart;
    restart.setSingleShot(true);
    QElapsedTimer uptime;
    // Core et la ligne vivent dans le bureau : la première relance est presque
    // immédiate, l'attente ne vient que s'il retombe aussitôt
    constexpr int FirstDelay = 100;
    int delay = FirstDelay;
    const auto retry = [&](const QString &reason) {
        if (uptime.elapsed() >= 60000)
            delay = FirstDelay;
        qWarning().noquote() << "nashi-session: shell" << reason << "– relance dans" << delay << "ms";
        restart.start(delay);
        delay = std::clamp(2 * delay, 1000, 30000);
    };
    QObject::connect(&restart, &QTimer::timeout, &app, [&] {
        uptime.restart();
        shell.start();
    });
    QObject::connect(&shell, &QProcess::errorOccurred, &app, [&](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            retry(shell.errorString());
    });
    QObject::connect(&shell, &QProcess::finished, &app, [&](int code, QProcess::ExitStatus status) {
        if (status == QProcess::NormalExit && code == NashiSession::LogoutExitCode) {
            app.quit();
        } else {
            retry(status == QProcess::CrashExit ? QStringLiteral("interrompu")
                                               : QStringLiteral("sorti avec le code %1").arg(code));
        }
    });

    auto *signalHandler = KSignalHandler::self();
    signalHandler->watchSignal(SIGTERM);
    signalHandler->watchSignal(SIGINT);
    QObject::connect(signalHandler, &KSignalHandler::signalReceived, &app, [&](int signal) {
        if (signal == SIGTERM || signal == SIGINT) {
            qInfo() << "nashi-session: arrêt demandé par le signal" << signal;
            app.quit();
        }
    });

    if (qEnvironmentVariableIsEmpty("NASHI_SKIP_HELPERS"))
        startHelper(polkitAgent, qEnvironmentVariable("NASHI_POLKIT_AGENT"));
    startup.start();
    uptime.start();
    shell.start();
    const int status = app.exec();
    qInfo() << "nashi-session: fin du superviseur, code" << status;
    restart.stop();
    QObject::disconnect(&shell, nullptr, &app, nullptr);
    const auto processes = {&shell, &powerDevil, &xembedProxy, &filesAutomount, &polkitAgent};
    for (auto *process : processes) {
        if (process->state() != QProcess::NotRunning)
            process->terminate();
    }
    for (auto *process : processes) {
        if (process->state() != QProcess::NotRunning && !process->waitForFinished(1000)) {
            process->kill();
            process->waitForFinished(1000);
        }
    }
    return status;
}
