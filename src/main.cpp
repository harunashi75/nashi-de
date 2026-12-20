#include <memory>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QIcon>
#include <QDesktopServices>
#include <QProcess>
#include <QDBusConnection>
#include <QDir>
#include <csignal>
#include <QFile>
#include <KSignalHandler>
#include <QScreen>
#include <QSettings>
#include <QTimer>
#include <QJsonArray>
#include <QJsonObject>
#include <QStandardPaths>

#include "controls/reminderlist.h"
#include "applauncher.h"
#include "homeinfo.h"
#include "welcomestate.h"
#include "services/screenorder.h"
#include "services/decorationtheme.h"
#include "appscanner.h"
#include "controls/audiocontrol.h"
#include "controls/networkcontrol.h"
#include "controls/bluetoothcontrol.h"
#include "controls/displaycontrol.h"
#include "controls/mediacontrol.h"
#include "controls/powercontrol.h"
#include "taskmanager.h"
#include "thememanager.h"
#include "appfiltermodel.h"
#include "language.h"
#include "translations.h"
#include "managers/notificationmanager.h"
#include "services/activityfile.h"
#include "services/notificationservice.h"
#include "services/shortcutmanager.h"
#include "services/powerfallback.h"
#include "services/kwinbridge.h"
#include "core/coreservice.h"
#include "core/nashicore.h"
#include "core/permissions.h"
#include "core/systemcapabilities.h"
#include "core/webcapabilities.h"
#include "core/activities.h"
#include "core/memory.h"
#include "core/objects.h"
#include "core/journal.h"
#include "nightlightsettings.h"
#include "desktopcapabilities.h"
#include "machinecapabilities.h"
#include "resourcemonitor.h"
#include "devicecapabilities.h"
#include "storecapabilities.h"
#include "services/systemupdate.h"
#include "udisksclient.h"
#include "notestore.h"
#include "spatial/spatialcontroller.h"
#include "sessionprotocol.h"
#include "services/trayservice.h"
#include "controls/appcontrolsclient.h"
#include "qmlsingletons.h"

#include <QtQml/qqmlextensionplugin.h>

#include <KService>

// Thème et composants partagés (kit/), embarqués dans le binaire
Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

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

    QGuiApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    QCoreApplication::setQuitLockEnabled(false);
    const QString readyPath = qEnvironmentVariable(NashiSession::ReadyFileVariable);
    qunsetenv(NashiSession::ReadyFileVariable);

    // Toute l'interface est dessinée sur mesure : on part du style de
    // base de Qt. Le style KDE (org.kde.desktop, imposé par la session
    // pour les autres applications) ferait disparaître les icônes.
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    app.setApplicationName("Nashi");
    app.setApplicationDisplayName("Nashi Desktop");
    app.setOrganizationName("Nashi");
    app.setApplicationVersion(QStringLiteral(NASHI_VERSION));
    Nashi::loadTranslations(app, QStringLiteral("nashi-desktop"));

    migrateLegacyConfig();

    // Premier lancement d'une vraie session : assistant d'accueil. Lu
    // avant que l'interface n'enregistre ses préférences.
    bool showWelcome = false;
    if (!readyPath.isEmpty()) {
        QSettings preferences(QStringLiteral("Nashi"), QStringLiteral("NashiDesktop"));
        showWelcome = WelcomeState::shouldShow(preferences);
    }
    auto *signalHandler = KSignalHandler::self();
    signalHandler->watchSignal(SIGTERM);
    signalHandler->watchSignal(SIGINT);
    QObject::connect(signalHandler, &KSignalHandler::signalReceived, &app, [&](int signal) {
        if (signal == SIGTERM || signal == SIGINT)
            app.quit();
    });

    QIcon::setThemeName("Nashi");
    QIcon::setFallbackThemeName("breeze");

    AppLauncher appLauncher;
    LauncherSearch launcherSearch;
    IntentEngine intentEngine;
    // Réglages › Région : la barre « Demande » comprend aussi la nouvelle langue
    QObject::connect(Nashi::LanguageNotifier::instance(), &Nashi::LanguageNotifier::changed,
                     &intentEngine, [&intentEngine] { intentEngine.loadLanguage(QLocale()); });
    ScreenOrder screenOrder;
    screenOrder.load();
    AppListModel appListModel;
    AppFilterModel appFilterModel;
    AudioControl audioControl(&app);
    NetworkControl networkControl(&app);
    WifiNetworks wifiNetworks(&app);
    BluetoothControl bluetoothControl(&app);
    DisplayControl displayControl(&app);
    MediaControl mediaControl(&app);
    PowerControl powerControl(&app);
    powerControl.setManagedSession(!readyPath.isEmpty());
    const bool nashiSession = qEnvironmentVariable("XDG_SESSION_DESKTOP") == QStringLiteral("Nashi");
    if (nashiSession) {
        powerControl.lockOnLidClose();
        displayControl.watchBrightnessKeys();
    }
    WorkspaceControl workspaceControl(&app);
    TaskManager taskManager;
    // Processeur, mémoire, disques, réseau, GPU : « la machine », mesurés
    // seulement quand elle est montrée
    ResourceMonitor resourceMonitor;
    // Le même fichier que Nashi Calendar (organisation et nom de l'application)
    HomeInfo homeInfo(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
        + QStringLiteral("/Nashi/nashi-calendar/events.json"),
        QStandardPaths::writableLocation(QStandardPaths::DownloadLocation));

    // Charge le script KWin et lui expose org.nashi.Desktop, réservé à
    // KWin. Fenêtres : KWin -> pont -> TaskManager ; commandes :
    // TaskManager -> pont -> KWin.
    KWinBridge kwinBridge;

    QDBusConnection::sessionBus().registerObject(QStringLiteral("/Windows"), &taskManager,
        QDBusConnection::ExportScriptableSlots);

    AppRemote appRemote;
    AppControlsClient appControls;
    TableClient tableClient;
    AiriRemote airiRemote;
    BusyProcess busyProcess;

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

    QObject::connect(&taskManager, &TaskManager::askFocusRequested, &kwinBridge,
        [&kwinBridge](const QString &action, const QString &screen) {
            kwinBridge.sendCommand(action, QString(), screen);
        });

    QObject::connect(
        &taskManager,
        &TaskManager::windowMoveRequested,
        &kwinBridge,
        [&kwinBridge](const QString &window, const QString &desktop) {
            kwinBridge.sendCommand(QStringLiteral("move"), window, desktop);
        }
    );
    // Nashi Spatial : activé par défaut, le choix est mémorisé
    Spatial::Controller spatial;
    taskManager.setArranger([&spatial](const QString &action, const QString &window) {
        return spatial.command(action, window);
    });
    QObject::connect(&spatial, &Spatial::Controller::statesChanged, &taskManager, &TaskManager::setSpatialStates);
    QObject::connect(&spatial, &Spatial::Controller::restoreRequested, &taskManager, &TaskManager::restoreWindow);
    QObject::connect(&taskManager, &TaskManager::spatialFocusRequested, &spatial, &Spatial::Controller::toggleFocus);
    QObject::connect(&kwinBridge, &KWinBridge::windowsReceived, &spatial, &Spatial::Controller::setWindows);
    QObject::connect(&spatial, &Spatial::Controller::placementRequested, &kwinBridge, &KWinBridge::placeWindow);
    QObject::connect(&spatial, &Spatial::Controller::bareRequested, &kwinBridge,
        [&kwinBridge](const QString &window) { kwinBridge.sendCommand(QStringLiteral("bare"), window); });
    QObject::connect(&spatial, &Spatial::Controller::releaseRequested, &kwinBridge,
        [&kwinBridge](const QString &window) { kwinBridge.sendCommand(QStringLiteral("release"), window); });
    QObject::connect(&spatial, &Spatial::Controller::syncRequested, &kwinBridge,
        [&kwinBridge] { kwinBridge.sendCommand(QStringLiteral("sync"), QString()); });
    // L'interrupteur des Réglages et le raccourci passent par ThemeManager,
    // qui surveille le fichier partagé
    ThemeManager preferences;
    // Transitions des surfaces : l'effet KWin n'est chargé qu'avec Spatial
    const auto followMotion = [&preferences, &kwinBridge] {
        kwinBridge.setSurfaceAnimations(preferences.spatial() && !preferences.reduceMotion());
    };
    QObject::connect(&preferences, &ThemeManager::spatialChanged, &app, followMotion);
    QObject::connect(&preferences, &ThemeManager::reduceMotionChanged, &app, followMotion);
    followMotion();
    const auto followSpatial = [&preferences, &spatial, &taskManager] {
        spatial.setEnabled(preferences.spatial());
        taskManager.setSpatialEnabled(preferences.spatial());
    };
    QObject::connect(&preferences, &ThemeManager::spatialChanged, &app, followSpatial);
    followSpatial();

    // Nashi Core : les demandes de la barre « Demande » et d'Airi y passent,
    // et org.nashi.Core les offre aux autres composants
    Core::NashiCore core(&intentEngine);
    // Les activités remplacent les espaces : ce sur quoi on travaille, rangé
    // et repris tel quel
    Core::Activities activities(Core::Activities::defaultPath(), {
        .windows = [&taskManager] { return taskManager.windows(); },
        .launchApp = [&appLauncher](const QString &id) { appLauncher.launch(id); },
        .closeWindow = [&taskManager](const QString &id) { taskManager.closeWindow(id); },
        // Une fenêtre revenue avec l'activité : réduite si elle l'était ; sa
        // position et sa taille seulement sans Nashi Spatial, qui dispose
        // lui-même les fenêtres
        .place = [&taskManager, &kwinBridge, &preferences](const QString &id, const Core::Activities::Item &place) {
            if (place.minimized) {
                taskManager.minimizeWindow(id);
                return;
            }
            if (preferences.spatial())
                return;
            if (place.maximized)
                kwinBridge.sendCommand(QStringLiteral("maximize"), id);
            else if (place.rect.isValid())
                kwinBridge.placeWindow(id, place.rect);
        },
    });
    // La veilleuse de KWin, pour son contrôle éphémère (Réglages a la sienne)
    NightLightSettings nightLight;
    Core::SystemCapabilities systemCapabilities({
        .audio = &audioControl,
        .bluetooth = &bluetoothControl,
        .display = &displayControl,
        .media = &mediaControl,
        .network = &networkControl,
        .power = &powerControl,
        .wifi = &wifiNetworks,
        .theme = &preferences,
        .countWindows = [&taskManager](const QString &id) { return taskManager.Count(id); },
        .closeWindows = [&taskManager](const QString &id) { return taskManager.Close(id); },
        .surfaceAction = [&taskManager](const QString &action, const QString &id) {
            return taskManager.Surface(action, id);
        },
        .spatialEnabled = [&preferences] { return preferences.spatial(); },
        .setSpatialEnabled = [&preferences](bool on) { preferences.setSpatial(on); },
        .windows = [&taskManager] { return taskManager.windows(); },
        // Nashi Spatial, hibernation : les activités gardent ce qui dort
        .hibernate = [&taskManager, &activities](const QString &target, QString *key) {
            switch (activities.hibernate(taskManager.windowForApp(target), key)) {
            case Core::Activities::Sleep::Falling:
                return int(Core::SystemCapabilities::Falling);
            case Core::Activities::Sleep::Incompatible:
                return int(Core::SystemCapabilities::Incompatible);
            case Core::Activities::Sleep::Busy:
                return int(Core::SystemCapabilities::Busy);
            default:
                return int(Core::SystemCapabilities::NotOpen);
            }
        },
        .asleep = [&activities] { return activities.asleep(); },
        .wake = [&activities](const QString &key) { return activities.wake(key); },
        .nightLight = [&nightLight] { return nightLight.available() ? (nightLight.active() ? 1 : 0) : -1; },
        .setNightLight = [&nightLight](bool on) { nightLight.setNow(on); },
        .openSettings = [&appLauncher](const QString &page) { appLauncher.openSettings(page); },
    });
    systemCapabilities.registerIn(core);
    core.watch(&nightLight, &NightLightSettings::stateChanged);
    core.watch(&nightLight, &NightLightSettings::settingsChanged);
    // La liste des surfaces suit les fenêtres et l'état de Spatial
    core.watch(&taskManager, &TaskManager::windowsChanged);
    core.watch(&taskManager, &TaskManager::spatialEnabledChanged);
    // Les notes de Nashi Notes : Core y ajoute et en relit
    NoteStore noteStore(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
        + QStringLiteral("/Nashi/nashi-notes/notes.json"));
    DesktopCapabilities desktopCapabilities({
        .launcher = &appLauncher,
        .pdf = &appRemote,
        .appControls = &appControls,
        .home = &homeInfo,
        .search = &launcherSearch,
        .notes = &noteStore,
        .table = &tableClient,
    });
    desktopCapabilities.registerIn(core);
    MachineCapabilities machineCapabilities({ .busy = &busyProcess, .resources = &resourceMonitor });
    machineCapabilities.registerIn(core);
    // Disques et clés (UDisks), et les transferts de Nashi Torrent
    UDisksClient disks;
    // Le résultat d'une éjection arrive plus tard : Airi le dit
    const auto notifyDisks = [](const QString &message) {
        QDBusMessage notify = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.Notifications"),
            QStringLiteral("/org/freedesktop/Notifications"), QStringLiteral("org.freedesktop.Notifications"), QStringLiteral("Notify"));
        notify << QCoreApplication::translate("main", "Lieux") << uint(0) << QStringLiteral("org.nashi.Places")
               << QCoreApplication::translate("main", "Lieux") << message.toHtmlEscaped()
               << QStringList() << QVariantMap { { QStringLiteral("desktop-entry"), QStringLiteral("org.nashi.Places") } } << -1;
        QDBusConnection::sessionBus().asyncCall(notify);
    };
    QObject::connect(&disks, &UDisksClient::done, &app, notifyDisks);
    QObject::connect(&disks, &UDisksClient::failed, &app, notifyDisks);
    // Appel direct : la réponse doit être là quand la barre demande
    const auto torrentCall = [](const QString &method) {
        QDBusMessage message = QDBusMessage::createMethodCall(QStringLiteral("org.nashi.Torrent"),
            QStringLiteral("/Torrent"), QStringLiteral("org.nashi.Torrent"), method);
        message.setAutoStartService(false);
        return QDBusConnection::sessionBus().call(message, QDBus::Block, 300);
    };
    DeviceCapabilities deviceCapabilities({
        .drives = [&disks] { return disks.drives(); },
        .refreshDrives = [&disks] { disks.refresh(); },
        .eject = [&disks](const QString &drive, bool powerOff) {
            powerOff ? disks.powerOff(drive) : disks.eject(drive);
        },
        .transfers = [torrentCall]() -> std::optional<QVariantList> {
            const QDBusMessage reply = torrentCall(QStringLiteral("Transfers"));
            if (reply.type() != QDBusMessage::ReplyMessage)
                return std::nullopt;
            return QJsonDocument::fromJson(reply.arguments().value(0).toString().toUtf8())
                .array().toVariantList();
        },
        .pauseTransfers = [torrentCall](bool paused) {
            torrentCall(paused ? QStringLiteral("PauseAll") : QStringLiteral("ResumeAll"));
        },
    });
    deviceCapabilities.registerIn(core);
    // Le Store (nashi-store) : installer, retirer, mettre à jour par la ligne.
    // Réveillé pendant qu'on tape ; il dit lui-même la fin en notification.
    const auto storeCall = [](const QString &method, const QVariantList &args, bool start, int timeout) {
        QDBusMessage message = QDBusMessage::createMethodCall(QStringLiteral("org.nashi.Store"),
            QStringLiteral("/org/nashi/Store"), QStringLiteral("org.nashi.Store"), method);
        message.setArguments(args);
        message.setAutoStartService(start);
        return QDBusConnection::sessionBus().call(message, QDBus::Block, timeout);
    };
    const auto storeJson = [](const QDBusMessage &reply) {
        return QJsonDocument::fromJson(reply.arguments().value(0).toString().toUtf8());
    };
    StoreCapabilities storeCapabilities({
        .find = [storeCall, storeJson](const QString &query, int limit, bool wait) -> std::optional<QVariantList> {
            // En tapant : seulement un Store déjà prêt, sans attendre
            const QDBusMessage reply = storeCall(QStringLiteral("Find"), { query, limit }, wait, wait ? 30000 : 250);
            if (reply.type() != QDBusMessage::ReplyMessage)
                return std::nullopt;
            return storeJson(reply).array().toVariantList();
        },
        // Le Store répond en 6 s au plus, même sans réseau
        .findAur = [storeCall, storeJson](const QString &query, int limit) -> std::optional<QVariantList> {
            const QDBusMessage reply = storeCall(QStringLiteral("FindAur"), { query, limit }, true, 8000);
            if (reply.type() != QDBusMessage::ReplyMessage)
                return std::nullopt;
            return storeJson(reply).array().toVariantList();
        },
        .details = [storeCall, storeJson](const QString &id) {
            return storeJson(storeCall(QStringLiteral("Details"), { id }, true, 5000)).object().toVariantMap();
        },
        .install = [storeCall](const QString &id, const QString &source) {
            return storeCall(QStringLiteral("Install"), { id, source }, true, 5000).arguments().value(0).toBool();
        },
        .remove = [storeCall](const QString &id) {
            return storeCall(QStringLiteral("Remove"), { id }, true, 5000).arguments().value(0).toBool();
        },
        .update = [storeCall](const QString &id) {
            return storeCall(QStringLiteral("Update"), { id }, true, 5000).arguments().value(0).toBool();
        },
        .cancel = [storeCall](const QString &id) { storeCall(QStringLiteral("Cancel"), { id }, false, 2000); },
        .updateAll = [storeCall]() -> std::optional<int> {
            const QDBusMessage reply = storeCall(QStringLiteral("UpdateAll"), {}, true, 30000);
            if (reply.type() != QDBusMessage::ReplyMessage)
                return std::nullopt;
            return reply.arguments().value(0).toInt();
        },
        .sets = [storeCall, storeJson] {
            const QDBusMessage reply = storeCall(QStringLiteral("Sets"), {}, true, 30000);
            return storeJson(reply).array().toVariantList();
        },
        .installSet = [storeCall](const QString &set) {
            return storeCall(QStringLiteral("InstallSet"), { set }, true, 5000).arguments().value(0).toInt();
        },
        .systemUpdates = [storeCall] {
            const QDBusMessage reply = storeCall(QStringLiteral("SystemUpdates"), {}, false, 1000);
            return reply.type() == QDBusMessage::ReplyMessage ? reply.arguments().value(0).toInt() : -1;
        },
        .updateSystem = [] { return SystemUpdate::start(QStandardPaths::findExecutable(QStringLiteral("nashi-terminal"))); },
        .show = [](const QString &page, const QString &id, const QString &query) {
            QDBusMessage message = QDBusMessage::createMethodCall(QStringLiteral("org.nashi.Store"),
                QStringLiteral("/org/nashi/Store"), QStringLiteral("org.nashi.Store"), QStringLiteral("Show"));
            message << page << id << query;
            QDBusConnection::sessionBus().asyncCall(message);
        },
        // Sans attendre : le Store démarre pendant qu'on finit de taper
        .wake = [] {
            QDBusMessage message = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.DBus"),
                QStringLiteral("/org/freedesktop/DBus"), QStringLiteral("org.freedesktop.DBus"),
                QStringLiteral("StartServiceByName"));
            message << QStringLiteral("org.nashi.Store") << uint(0);
            QDBusConnection::sessionBus().asyncCall(message);
        },
    });
    storeCapabilities.registerIn(core);
    core.watch(&disks, &UDisksClient::drivesChanged);
    // Une clé branchée ou retirée : la ligne le dit (Companion.qml)
    PlugWatch plugWatch;
    QObject::connect(&disks, &UDisksClient::drivesChanged, &plugWatch, [&] { plugWatch.update(disks.drives()); });
    plugWatch.update(disks.drives());
    PlugWatchSingleton::setInstance(&plugWatch);
    // Le Web (nashi-web) : sites, recherches et navigation
    Core::WebCapabilities webCapabilities;
    webCapabilities.registerIn(core);
    activities.registerIn(core);
    QObject::connect(&taskManager, &TaskManager::windowsChanged, &activities, &Core::Activities::windowsChanged);
    // La mémoire : ce sur quoi on a travaillé, et quand (« qu'est-ce que je
    // faisais mardi »). Locale, effacée après 90 jours, en pause sur demande
    Core::Memory memory(Core::Memory::defaultPath(), {
        .items = [&activities] { return activities.snapshot(); },
        .activity = [&activities] { return activities.current(); },
        .appName = [](const QString &id) {
            const KService::Ptr service = KService::serviceByDesktopName(id);
            return service ? service->name() : id;
        },
    });
    // Les fichiers ouverts par les autres apps (GTK, KDE…)
    memory.setRecentlyUsedPath(Core::Memory::defaultRecentlyUsedPath());
    memory.registerIn(core);
    // Le journal de confiance : ce qui a été fait pour toi, par qui, pourquoi
    Core::Journal journal(Core::Journal::defaultPath());
    core.setJournal(&journal);
    journal.registerIn(core);
    QObject::connect(&taskManager, &TaskManager::windowsChanged, &memory, &Core::Memory::windowsChanged);
    QObject::connect(&activities, &Core::Activities::changed, &memory, &Core::Memory::windowsChanged);
    QObject::connect(&homeInfo, &HomeInfo::downloadFinished, &memory, [&memory](const QString &name) {
        memory.record(QStringLiteral("download"), name,
            QStandardPaths::writableLocation(QStandardPaths::DownloadLocation) + u'/' + name);
    });
    // Les autres programmes : leurs demandes sensibles attendent l'accord de
    // l'utilisateur (PermissionPrompt.qml), une fois ou pour toujours
    Core::PermissionStore permissionStore(Core::PermissionStore::defaultPath());
    Core::Permissions permissions(&core, &permissionStore);
    // Airi et Réglages posent eux-mêmes leurs questions : installés à côté
    // du bureau, ou dans ce build
    Core::CoreService coreService(&core, &permissions, {
        QCoreApplication::applicationDirPath() + QStringLiteral("/nashi-airi"),
        QStringLiteral(NASHI_AIRI_BIN),
        QStringLiteral(NASHI_AIRI_BUILD_BIN),
        QCoreApplication::applicationDirPath() + QStringLiteral("/nashi-settings"),
        QStringLiteral(NASHI_SETTINGS_BIN),
        QStringLiteral(NASHI_SETTINGS_BUILD_BIN),
    });
    if (!coreService.publish())
        qWarning("Nashi Core : service D-Bus indisponible.");
    // Calme : un seul espace. Les espaces de travail ne sont plus montrés ;
    // ceux qui restent d'avant sont retirés un à un (KWin garde leurs
    // fenêtres sur l'espace qui reste). Sous Plasma, les bureaux restent à
    // Plasma
    if (nashiSession) {
        const auto keepOneSpace = [&workspaceControl] {
            if (workspaceControl.count() > 1)
                workspaceControl.remove(workspaceControl.count() - 1);
        };
        QObject::connect(&workspaceControl, &WorkspaceControl::desktopsChanged, &app, keepOneSpace);
        keepOneSpace();
    }
    NotificationManager notificationManager;

    // « Pendant ton absence » : l'écran de verrouillage lit ce journal
    const QString activityPath = Nashi::Activity::defaultPath();
    QObject::connect(&notificationManager, &NotificationManager::notificationAdded, &app,
        [activityPath](const QVariantMap &notification) {
            Nashi::Activity::record(activityPath, QStringLiteral("notification"),
                notification.value(QStringLiteral("appName")).toString(),
                QDateTime::currentMSecsSinceEpoch());
        });
    QObject::connect(&homeInfo, &HomeInfo::downloadFinished, &app, [activityPath](const QString &name) {
        Nashi::Activity::record(activityPath, QStringLiteral("download"), name,
            QDateTime::currentMSecsSinceEpoch());
    });
    QObject::connect(&powerControl, &PowerControl::actionFailed, &notificationManager,
        [&notificationManager](const QString &message) {
            notificationManager.addNotification(QStringLiteral("Nashi"), QObject::tr("Action de session interrompue"),
                                                message, QStringLiteral("dialog-warning"));
        });
    NotificationService notificationService(
        &notificationManager,
        &app
    );

    // Ce qu'Airi a appris de toi, compris aussi par la barre « Demande »
    intentEngine.setLearnedFile(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
        + QStringLiteral("/Nashi/nashi-airi/learned.json"));

    // Les rappels notés par Airi
    ReminderList reminderList(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
        + QStringLiteral("/Nashi/nashi-airi"));
    QObject::connect(&reminderList, &ReminderList::due, &app, [&notificationManager](const QString &text) {
        notificationManager.addNotification(QStringLiteral("Airi"), QObject::tr("Rappel"),
            text, QStringLiteral("org.nashi.Airi"));
    });
    if (nashiSession)
        reminderList.start();

    // Serveur de notifications (org.freedesktop.Notifications). Si un
    // autre (Plasma, dunst…) possède déjà le nom, l'enregistrement échoue
    // avec un avertissement et Nashi continue sans.
    notificationService.registerService();

    followDecorationTheme(&app);
    if (nashiSession)
        preferences.themeAppsOnFirstStart();

    TrayService trayService(&app);
    if (nashiSession)
        trayService.start();

    ClipboardHistory clipboardHistory(nashiSession, &app);
    ShortcutManager shortcutManager(clipboardHistory.available());
    QObject::connect(&shortcutManager, &ShortcutManager::brightnessStepRequested,
        &displayControl, &DisplayControl::stepBrightness);
    // Installation légère : pas de PowerDevil, Nashi éteint l'écran et met
    // en veille lui-même, avec les réglages de la page Énergie
    std::unique_ptr<PowerFallback> powerFallback;
    if (nashiSession && !PowerPolicy::powerDevilInstalled())
        powerFallback = std::make_unique<PowerFallback>();
    // Les objets et les verbes : « ça », c'est la dernière chose qu'on avait
    // devant soi (fichier de la fenêtre au premier plan, page de Nashi Web,
    // téléchargement récent ou texte copié). « compresse ça », « range ça
    // dans Documents »…
    QString lastActiveWindow;
    QObject::connect(&taskManager, &TaskManager::windowsChanged, &app, [&taskManager, &lastActiveWindow] {
        for (const QVariant &entry : taskManager.windows()) {
            const QVariantMap window = entry.toMap();
            if (!window.value(QStringLiteral("active")).toBool())
                continue;
            const QString app = window.value(QStringLiteral("desktopFileName")).toString();
            // La barre et le bureau ne sont pas « ça »
            if (!app.startsWith(QLatin1String("nashi-desktop")) && app != QLatin1String("org.nashi.desktop"))
                lastActiveWindow = window.value(QStringLiteral("internalId")).toString();
        }
    });
    Core::Objects objects({
        .active = [&activities, &lastActiveWindow] {
            return lastActiveWindow.isEmpty() ? Core::Activities::Item {} : activities.itemFor(lastActiveWindow);
        },
        .recentDownload = [&memory] {
            const QDateTime since = QDateTime::currentDateTime().addSecs(-15 * 60);
            const QList<Core::Memory::Entry> &entries = memory.entries();
            for (auto it = entries.crbegin(); it != entries.crend(); ++it) {
                if (it->kind == QLatin1String("download") && it->last >= since)
                    return it->target;
            }
            return QString();
        },
        .clipboard = [&clipboardHistory] { return clipboardHistory.latest(); },
        .appName = [](const QString &id) {
            const KService::Ptr service = KService::serviceByDesktopName(id);
            return service ? service->name() : id;
        },
        .run = [](const QString &program, const QStringList &arguments) {
            return QProcess::startDetached(program, arguments);
        },
        .copyText = [&appLauncher](const QString &text) { appLauncher.copyText(text); },
        .openPath = [](const QString &path) { return QDesktopServices::openUrl(QUrl::fromLocalFile(path)); },
    });
    objects.registerIn(core);
    // Réglages de Spatial, depuis un raccourci ou un menu
    const auto spatialMessage = [&notificationManager](const QString &message) {
        notificationManager.addNotification(QStringLiteral("Nashi"), QStringLiteral("Nashi Spatial"),
            message, QStringLiteral("org.nashi.Settings"));
    };
    const auto resizeSurface = [&spatial, spatialMessage](const QString &window, int step) {
        if (!spatial.changePriority(window, step) && spatial.isLocked(window))
            spatialMessage(QObject::tr("La disposition est verrouillée"));
    };
    const auto lockLayout = [&spatial, spatialMessage](const QString &window) {
        if (spatial.toggleLock(window))
            spatialMessage(spatial.isLocked(window) ? QObject::tr("Disposition verrouillée")
                                                    : QObject::tr("Disposition libérée"));
    };
    QObject::connect(&taskManager, &TaskManager::spatialResizeRequested, &app, resizeSurface);
    QObject::connect(&taskManager, &TaskManager::spatialLockRequested, &app, lockLayout);
    QObject::connect(&shortcutManager, &ShortcutManager::spatialFocusRequested, &app,
        [&spatial] { spatial.toggleFocus(spatial.activeSurface()); });
    QObject::connect(&shortcutManager, &ShortcutManager::spatialResizeRequested, &app,
        [&spatial, resizeSurface](int step) { resizeSurface(spatial.activeSurface(), step); });
    QObject::connect(&shortcutManager, &ShortcutManager::spatialLockRequested, &app,
        [&spatial, lockLayout] { lockLayout(spatial.activeSurface()); });
    QObject::connect(&shortcutManager, &ShortcutManager::spatialToggleRequested, &app,
        [&preferences, spatialMessage] {
            const bool enabled = !preferences.spatial();
            preferences.setSpatial(enabled);
            spatialMessage(enabled ? QObject::tr("Spatial est activé") : QObject::tr("Spatial est désactivé"));
        });
    QObject::connect(&shortcutManager, &ShortcutManager::appRequested, &appLauncher,
        [&appLauncher](const QString &desktopId) { appLauncher.launch(desktopId); });
    QObject::connect(&shortcutManager, &ShortcutManager::screenshotRequested, &app,
        [](const QStringList &arguments) {
            QProcess::startDetached(QStandardPaths::findExecutable(QStringLiteral("nashi-shot")), arguments);
        });
    QObject::connect(&shortcutManager, &ShortcutManager::microphoneToggleRequested, &audioControl, &AudioControl::toggleMicrophone);
    QObject::connect(&shortcutManager, &ShortcutManager::mediaPlayPauseRequested, &mediaControl, &MediaControl::playPause);
    QObject::connect(&shortcutManager, &ShortcutManager::mediaNextRequested, &mediaControl, &MediaControl::next);
    QObject::connect(&shortcutManager, &ShortcutManager::mediaPreviousRequested, &mediaControl, &MediaControl::previous);
    QObject::connect(&shortcutManager, &ShortcutManager::mediaStopRequested, &mediaControl, &MediaControl::stop);

    appFilterModel.setSourceModel(&appListModel);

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
    LauncherSearchSingleton::setInstance(&launcherSearch);
    IntentEngineSingleton::setInstance(&intentEngine);
    ScreenOrderSingleton::setInstance(&screenOrder);
    AppListModelSingleton::setInstance(&appListModel);
    AppFilterModelSingleton::setInstance(&appFilterModel);
    AudioControlSingleton::setInstance(&audioControl);
    NetworkControlSingleton::setInstance(&networkControl);
    WifiNetworksSingleton::setInstance(&wifiNetworks);
    BluetoothControlSingleton::setInstance(&bluetoothControl);
    DisplayControlSingleton::setInstance(&displayControl);
    MediaControlSingleton::setInstance(&mediaControl);
    PowerControlSingleton::setInstance(&powerControl);
    WorkspaceControlSingleton::setInstance(&workspaceControl);
    TaskManagerSingleton::setInstance(&taskManager);
    ClipboardHistorySingleton::setInstance(&clipboardHistory);
    NotificationManagerSingleton::setInstance(&notificationManager);
    TrayServiceSingleton::setInstance(&trayService);
    ShortcutsSingleton::setInstance(&shortcutManager);
    HomeInfoSingleton::setInstance(&homeInfo);
    AppRemoteSingleton::setInstance(&appRemote);
    AiriRemoteSingleton::setInstance(&airiRemote);
    NashiCoreSingleton::setInstance(&core);
    ActivitiesSingleton::setInstance(&activities);
    MemorySingleton::setInstance(&memory);
    JournalSingleton::setInstance(&journal);
    PermissionsSingleton::setInstance(&permissions);
    ReminderListSingleton::setInstance(&reminderList);
    BusyProcessSingleton::setInstance(&busyProcess);

    engine.loadFromModule("NashiUI", "Main");

    // Les fenêtres sont là : l'écran de chargement (nashi-splash) s'efface
    if (nashiSession && !engine.rootObjects().isEmpty()) {
        QTimer::singleShot(0, &app, [] {
            QDBusConnection::sessionBus().registerService(QStringLiteral("org.nashi.ShellReady"));
        });
    }

    if (engine.rootObjects().isEmpty())
        return EXIT_FAILURE;

    // Le protocole layer-shell ferme les surfaces attachées à une sortie
    // retirée. Recréer l’interface recrée aussi ses surfaces Wayland.
    QTimer screenChange;
    screenChange.setSingleShot(true);
    screenChange.setInterval(150);
    const auto scheduleScreenUpdate = [&screenChange] { screenChange.start(); };
    QObject::connect(&app, &QGuiApplication::screenAdded, &screenChange, scheduleScreenUpdate);
    QObject::connect(&app, &QGuiApplication::screenRemoved, &screenChange, scheduleScreenUpdate);
    QObject::connect(&app, &QGuiApplication::primaryScreenChanged, &screenChange, scheduleScreenUpdate);
    // Écran principal changé dans Réglages › Affichage
    QObject::connect(&screenOrder, &ScreenOrder::primaryChanged, &screenChange, scheduleScreenUpdate);
    QObject::connect(&screenChange, &QTimer::timeout, &app, [&] {
        const auto *screen = app.primaryScreen();
        if (!screen || (app.platformName() == QStringLiteral("wayland") && screen->name().isEmpty()))
            return;
        for (auto *root : engine.rootObjects())
            delete root;
        engine.loadFromModule("NashiUI", "Main");
        if (engine.rootObjects().isEmpty())
            app.exit(EXIT_FAILURE);
    });

    // Laisse le bureau apparaître avant l'assistant
    if (showWelcome)
        QTimer::singleShot(2500, &appLauncher, &AppLauncher::openWelcome);

    if (!readyPath.isEmpty()) {
        QFile ready(readyPath);
        if (!ready.open(QIODevice::WriteOnly | QIODevice::NewOnly) && !QFile::exists(readyPath))
            qWarning().noquote() << "Nashi: impossible de signaler le démarrage au superviseur:" << ready.errorString();
    }

    return app.exec();
}
