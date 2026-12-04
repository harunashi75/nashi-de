#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QIcon>
#include <QDir>
#include <QSocketNotifier>
#include <csignal>
#include <sys/socket.h>
#include <unistd.h>
#include <QFile>
#include <QFileInfo>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QProcess>
#ifdef NASHI_HAS_WEBENGINE
#include <QtWebEngineQuick/qtwebenginequickglobal.h>
#endif
#include <QStandardPaths>

#include "applauncher.h"
#include "appscanner.h"
#include "controls/audiocontrol.h"
#include "controls/networkcontrol.h"
#include "controls/bluetoothcontrol.h"
#include "controls/displaycontrol.h"
#include "controls/powercontrol.h"
#include "taskmanager.h"
#include "appfiltermodel.h"
#include "favoritesmanager.h"
#include "managers/notificationmanager.h"
#include "services/notificationservice.h"
#include "services/shortcutmanager.h"
#include "services/kwinbridge.h"
#include "services/autostart.h"
#include "services/trayservice.h"
#include "qmlsingletons.h"

#include <QtQml/qqmlextensionplugin.h>

// Thème et composants partagés (kit/), embarqués dans le binaire
Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

// Fermeture propre sur SIGTERM / SIGINT (ce que le système envoie à la
// fin de la session) : le shell quitte via la boucle d'événements, ce
// qui retire le script KWin et libère les noms D-Bus.
static int g_signalFd[2] = { -1, -1 };

static void onUnixSignal(int)
{
    const char byte = 1;
    // write() est async-signal-safe ; le résultat est volontairement ignoré
    [[maybe_unused]] const ssize_t n = ::write(g_signalFd[0], &byte, 1);
}

static void installSignalHandlers(QCoreApplication &app)
{
    if (::socketpair(AF_UNIX, SOCK_STREAM, 0, g_signalFd) != 0)
        return;

    auto *notifier = new QSocketNotifier(
        g_signalFd[1],
        QSocketNotifier::Read,
        &app
    );

    QObject::connect(notifier, &QSocketNotifier::activated, &app, [&app]() {
        char byte;
        [[maybe_unused]] const ssize_t n = ::read(g_signalFd[1], &byte, 1);
        app.quit();
    });

    struct sigaction action {};
    action.sa_handler = onUnixSignal;
    sigemptyset(&action.sa_mask);
    action.sa_flags = SA_RESTART;

    sigaction(SIGTERM, &action, nullptr);
    sigaction(SIGINT, &action, nullptr);
}

// Le projet s'appelait Nova : reprend les réglages et les favoris
// existants (~/.config/Nova -> ~/.config/Nashi) au premier lancement.
// Ne fait rien si Nashi a déjà sa configuration.
static void migrateLegacyConfig()
{
    const QString base = QStandardPaths::writableLocation(
        QStandardPaths::GenericConfigLocation
    );

    const QDir oldDir(base + QStringLiteral("/Nova"));
    const QDir newDir(base + QStringLiteral("/Nashi"));

    if (!oldDir.exists() || newDir.exists())
        return;

    QDir().mkpath(newDir.absolutePath());

    const QList<QPair<QString, QString>> files = {
        { QStringLiteral("Nova.conf"), QStringLiteral("Nashi.conf") },
        { QStringLiteral("NovaDesktop.conf"), QStringLiteral("NashiDesktop.conf") },
    };

    for (const auto &f : files) {
        if (oldDir.exists(f.first)) {
            QFile::copy(
                oldDir.filePath(f.first),
                newDir.filePath(f.second)
            );
        }
    }
}

int main(int argc, char *argv[])
{
#ifdef NASHI_HAS_WEBENGINE
    // Fond animé : doit précéder la création de l'application
    QtWebEngineQuick::initialize();
#endif

    QGuiApplication app(argc, argv);

    // Toute l'interface est dessinée sur mesure : on part du style de
    // base de Qt. Le style KDE (org.kde.desktop, imposé par la session
    // pour les autres applications) ferait disparaître les icônes.
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    app.setApplicationName("Nashi");
    app.setApplicationDisplayName("Nashi Desktop");
    app.setOrganizationName("Nashi");

    migrateLegacyConfig();
    installSignalHandlers(app);

    QIcon::setThemeName("breeze");

    AppLauncher appLauncher;
    AppListModel appListModel;
    AppFilterModel appFilterModel;
    AppSearchModel appSearchModel;
    AudioControl audioControl(&app);
    NetworkControl networkControl(&app);
    BluetoothControl bluetoothControl(&app);
    DisplayControl displayControl(&app);
    PowerControl powerControl(&app);
    const bool nashiSession = qEnvironmentVariable("XDG_SESSION_DESKTOP") == QStringLiteral("Nashi");
    if (nashiSession)
        powerControl.lockOnLidClose();
    WorkspaceControl workspaceControl(&app);
    TaskManager taskManager;
    // Activé par la barre du haut si son indicateur est affiché
    SystemStats systemStats;

    // Charge le script KWin et lui expose org.nashi.Desktop, réservé à
    // KWin. Fenêtres : KWin -> pont -> TaskManager ; commandes :
    // TaskManager -> pont -> KWin.
    KWinBridge kwinBridge;

    QObject::connect(
        &kwinBridge,
        &KWinBridge::windowsReceived,
        &taskManager,
        &TaskManager::setWindows
    );

    QObject::connect(
        &taskManager,
        &TaskManager::windowCommandRequested,
        &kwinBridge,
        [&kwinBridge](const QString &action, const QString &window) {
            kwinBridge.sendCommand(action, window);
        }
    );

    QObject::connect(
        &taskManager,
        &TaskManager::windowMoveRequested,
        &kwinBridge,
        [&kwinBridge](const QString &window, const QString &desktop) {
            kwinBridge.sendCommand(QStringLiteral("move"), window, desktop);
        }
    );
    FavoritesManager favoritesManager;
    NotificationManager notificationManager;
    NotificationService notificationService(
        &notificationManager,
        &app
    );

    // Serveur de notifications (org.freedesktop.Notifications). Si un
    // autre (Plasma, dunst…) possède déjà le nom, l'enregistrement échoue
    // avec un avertissement et Nashi continue sans.
    notificationService.registerService();

    TrayService trayService(&app);
    if (nashiSession)
        trayService.start();

    ClipboardHistory clipboardHistory(nashiSession, &app);
    ShortcutManager shortcutManager(clipboardHistory.available());

    appFilterModel.setSourceModel(&appListModel);
    appSearchModel.setSourceModel(&appListModel);

    QQmlApplicationEngine engine;

    QObject::connect(
        &appLauncher,
        &AppLauncher::applicationLaunched,
        &appListModel,
        &AppListModel::refreshUsage
    );

    // Objets confiés au QML (voir qmlsingletons.h). NotificationService
    // n'est pas exposé : c'est un service D-Bus.
    AppLauncherSingleton::setInstance(&appLauncher);
    AppListModelSingleton::setInstance(&appListModel);
    AppFilterModelSingleton::setInstance(&appFilterModel);
    AppSearchModelSingleton::setInstance(&appSearchModel);
    AudioControlSingleton::setInstance(&audioControl);
    NetworkControlSingleton::setInstance(&networkControl);
    BluetoothControlSingleton::setInstance(&bluetoothControl);
    DisplayControlSingleton::setInstance(&displayControl);
    PowerControlSingleton::setInstance(&powerControl);
    WorkspaceControlSingleton::setInstance(&workspaceControl);
    TaskManagerSingleton::setInstance(&taskManager);
    FavoritesManagerSingleton::setInstance(&favoritesManager);
    ClipboardHistorySingleton::setInstance(&clipboardHistory);
    NotificationManagerSingleton::setInstance(&notificationManager);
    TrayServiceSingleton::setInstance(&trayService);
    ShortcutsSingleton::setInstance(&shortcutManager);
    SystemStatsSingleton::setInstance(&systemStats);

    engine.loadFromModule("NashiUI", "Main");

    if (engine.rootObjects().isEmpty())
        return EXIT_FAILURE;

    QProcess powerDevil;
    const QString powerDevilPath = qEnvironmentVariable("NASHI_POWERDEVIL");
    if (!powerDevilPath.isEmpty() && qEnvironmentVariableIsEmpty("NASHI_SKIP_HELPERS")) {
        auto *bus = QDBusConnection::sessionBus().interface();
        if (bus && !bus->isServiceRegistered(QStringLiteral("org.kde.Solid.PowerManagement")).value()) {
            powerDevil.setProcessChannelMode(QProcess::ForwardedChannels);
            QObject::connect(&powerDevil, &QProcess::errorOccurred, &app, [&powerDevil]() {
                qWarning() << "Nashi PowerDevil:" << powerDevil.errorString();
            });
            powerDevil.start(powerDevilPath, {});
        }
    }

    QProcess xembedProxy;
    if (nashiSession && !qEnvironmentVariableIsEmpty("DISPLAY")
        && qEnvironmentVariableIsEmpty("NASHI_SKIP_HELPERS")) {
        QString proxyPath = QStandardPaths::findExecutable(QStringLiteral("xembedsniproxy"));
        const QString libexecPath = QStringLiteral("/usr/libexec/xembedsniproxy");
        if (proxyPath.isEmpty() && QFileInfo(libexecPath).isExecutable())
            proxyPath = libexecPath;
        if (!proxyPath.isEmpty()) {
            xembedProxy.setProcessChannelMode(QProcess::ForwardedChannels);
            xembedProxy.start(proxyPath, {});
        }
    }

    QProcess filesAutomount;
    if (nashiSession && qEnvironmentVariableIsEmpty("NASHI_SKIP_HELPERS")) {
        QString filesPath = QCoreApplication::applicationDirPath() + QStringLiteral("/nashi-files");
        if (!QFileInfo(filesPath).isExecutable())
            filesPath = QStringLiteral(NASHI_BUILD_DIR "/apps/files/nashi-files");
        if (!QFileInfo(filesPath).isExecutable())
            filesPath = QStringLiteral(NASHI_FILES_BIN);
        if (QFileInfo(filesPath).isExecutable()) {
            filesAutomount.setProcessChannelMode(QProcess::ForwardedChannels);
            filesAutomount.start(filesPath, {QStringLiteral("--platform"), QStringLiteral("offscreen"), QStringLiteral("--automount")});
        }
    }

    if (nashiSession && qEnvironmentVariableIsEmpty("NASHI_SKIP_AUTOSTART"))
        startSessionApplications(&app);

    const int result = app.exec();
    for (auto *helper : {&xembedProxy, &powerDevil, &filesAutomount}) {
        if (helper->state() != QProcess::NotRunning) {
            helper->terminate();
            helper->waitForFinished(1500);
        }
    }
    return result;
}
