#include "kwinbridge.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDBusServiceWatcher>
#include <QDebug>
#include <QFileInfo>

namespace
{
constexpr auto KWinService = "org.kde.KWin";
constexpr auto ScriptingPath = "/Scripting";
constexpr auto ScriptingInterface = "org.kde.kwin.Scripting";
constexpr auto PluginName = "nashi-bridge";
constexpr auto NashiService = "org.nashi.Desktop";
constexpr auto BridgePath = "/KWinBridge";

QDBusInterface scripting()
{
    return QDBusInterface(
        QString::fromLatin1(KWinService),
        QString::fromLatin1(ScriptingPath),
        QString::fromLatin1(ScriptingInterface),
        QDBusConnection::sessionBus()
    );
}
}

QString KWinBridge::findScript()
{
    const QString fromEnv =
        qEnvironmentVariable("NASHI_KWIN_SCRIPT");

    if (!fromEnv.isEmpty())
        return fromEnv;

    const QString relative =
        QStringLiteral("kwin/nashi-bridge/contents/code/main.js");

    QStringList candidates;

    // Lancé depuis son dossier de build (directement ou par un lien
    // symbolique) : le script des sources, pour développer sans
    // réinstaller.
    if (
        QFileInfo(QCoreApplication::applicationDirPath()).canonicalFilePath()
        == QFileInfo(QStringLiteral(NASHI_BUILD_DIR)).canonicalFilePath()
    ) {
        candidates << QStringLiteral(NASHI_SOURCE_DIR "/") + relative;
    }

    // Emplacement installé (cmake --install)
    candidates << QStringLiteral(NASHI_INSTALL_DATA_DIR "/") + relative;

    for (const QString &path : candidates) {
        if (QFileInfo::exists(path))
            return QFileInfo(path).absoluteFilePath();
    }

    return {};
}

KWinBridge::KWinBridge(QObject *parent)
    : QObject(parent)
{
    // Un script KWin abandonne un appel D-Bus sans réponse au bout de
    // 25 s : on répond toujours avant (au pire avec une liste vide).
    m_pollTimeout.setSingleShot(true);
    m_pollTimeout.setInterval(20000);

    connect(
        &m_pollTimeout,
        &QTimer::timeout,
        this,
        &KWinBridge::answerPoll
    );

    if (qEnvironmentVariableIsSet("NASHI_NO_KWIN_BRIDGE"))
        return;

    QDBusConnection bus = QDBusConnection::sessionBus();
    QDBusConnectionInterface *busInterface = bus.interface();

    if (!busInterface || !busInterface->isServiceRegistered(
            QString::fromLatin1(KWinService))) {
        qWarning()
            << "Nashi KWinBridge: KWin introuvable sur D-Bus,"
            << "les fenêtres ne seront pas suivies";
        return;
    }

    // Seul ce processus pourra appeler org.nashi.KWinBridge. Suivi en
    // continu au cas où KWin redémarrerait.
    m_kwinOwner =
        busInterface->serviceOwner(QString::fromLatin1(KWinService));

    m_kwinWatcher = new QDBusServiceWatcher(
        QString::fromLatin1(KWinService),
        bus,
        QDBusServiceWatcher::WatchForOwnerChange,
        this
    );

    connect(
        m_kwinWatcher,
        &QDBusServiceWatcher::serviceOwnerChanged,
        this,
        [this](const QString &, const QString &, const QString &newOwner)
        {
            m_kwinOwner = newOwner;
        }
    );

    // L'interface doit exister avant que le script ne démarre
    if (!registerEndpoint())
        return;

    forgetLegacyShortcuts();
    loadScript();
}

bool KWinBridge::registerEndpoint()
{
    QDBusConnection bus = QDBusConnection::sessionBus();

    if (!bus.registerService(QString::fromLatin1(NashiService))) {
        qWarning()
            << "Nashi KWinBridge: impossible d'enregistrer"
            << NashiService << ":" << bus.lastError().message();
        return false;
    }

    // ExportScriptableSlots : seuls pushWindows et pollCommands
    if (!bus.registerObject(
            QString::fromLatin1(BridgePath),
            this,
            QDBusConnection::ExportScriptableSlots)) {
        qWarning()
            << "Nashi KWinBridge: impossible d'exporter"
            << BridgePath << ":" << bus.lastError().message();
        return false;
    }

    return true;
}

// Les anciennes versions passaient par un faux raccourci global de
// KWin pour réveiller le script ; il restait dans kglobalshortcutsrc.
void KWinBridge::forgetLegacyShortcuts()
{
    for (const auto *name : { "Nashi Window Command", "Nova Window Command" }) {
        QDBusMessage message = QDBusMessage::createMethodCall(
            QStringLiteral("org.kde.kglobalaccel"),
            QStringLiteral("/kglobalaccel"),
            QStringLiteral("org.kde.KGlobalAccel"),
            QStringLiteral("unregister")
        );

        message << QStringLiteral("kwin") << QString::fromLatin1(name);

        QDBusConnection::sessionBus().asyncCall(message);
    }
}

void KWinBridge::loadScript()
{
    const QString script = findScript();

    if (script.isEmpty()) {
        qWarning()
            << "Nashi KWinBridge: script nashi-bridge introuvable";
        return;
    }

    QDBusInterface kwin = scripting();

    if (!kwin.isValid()) {
        qWarning() << "Nashi KWinBridge: /Scripting indisponible";
        return;
    }

    // Retire une éventuelle instance restée d'un lancement précédent
    kwin.call(
        QStringLiteral("unloadScript"),
        QString::fromLatin1(PluginName)
    );

    const QDBusReply<int> id = kwin.call(
        QStringLiteral("loadScript"),
        script,
        QString::fromLatin1(PluginName)
    );

    if (!id.isValid() || id.value() < 0) {
        qWarning()
            << "Nashi KWinBridge: chargement refusé pour" << script;
        return;
    }

    kwin.call(QStringLiteral("start"));

    m_loaded = true;

    qInfo() << "Nashi KWinBridge: script chargé" << script;
}

KWinBridge::~KWinBridge()
{
    if (!m_loaded)
        return;

    QDBusInterface kwin = scripting();

    if (kwin.isValid()) {
        kwin.call(
            QStringLiteral("unloadScript"),
            QString::fromLatin1(PluginName)
        );
    }
}

bool KWinBridge::isLoaded() const
{
    return m_loaded;
}

bool KWinBridge::callerIsKWin()
{
    // Appel direct depuis le shell (C++)
    if (!calledFromDBus())
        return true;

    const QString sender = message().service();

    if (!m_kwinOwner.isEmpty() && sender == m_kwinOwner)
        return true;

    qWarning()
        << "Nashi KWinBridge: appel refusé de" << sender
        << "(" << message().member() << ")";

    sendErrorReply(
        QDBusError::AccessDenied,
        QStringLiteral("org.nashi.KWinBridge est réservé à KWin")
    );

    return false;
}

void KWinBridge::pushWindows(const QString &json)
{
    if (!callerIsKWin())
        return;

    QString error;

    const std::optional<QVariantList> windows =
        WindowBridge::parseWindows(json.toUtf8(), &error);

    if (!windows) {
        qWarning()
            << "Nashi KWinBridge: instantané des fenêtres invalide:"
            << error;
        return;
    }

    emit windowsReceived(*windows);
}

QString KWinBridge::pollCommands()
{
    if (!callerIsKWin())
        return {};

    if (!m_commands.isEmpty()) {
        const QByteArray json = WindowBridge::encodeCommands(m_commands);
        m_commands.clear();
        return QString::fromUtf8(json);
    }

    // Une seule attente à la fois : la précédente reçoit []
    answerPoll();

    setDelayedReply(true);
    m_poll = message();
    m_pollPending = true;
    m_pollTimeout.start();

    return {};
}

void KWinBridge::answerPoll()
{
    if (!m_pollPending)
        return;

    m_pollPending = false;
    m_pollTimeout.stop();

    const QByteArray json = WindowBridge::encodeCommands(m_commands);
    m_commands.clear();

    QDBusConnection::sessionBus().send(
        m_poll.createReply(QString::fromUtf8(json))
    );
}

void KWinBridge::sendCommand(
    const QString &action, const QString &window, const QString &desktop)
{
    const std::optional<WindowBridge::Command> command =
        WindowBridge::makeCommand(action, window, desktop);

    if (!command) {
        qWarning()
            << "Nashi KWinBridge: commande ignorée:" << action << window;
        return;
    }

    queue(*command);
}

void KWinBridge::placeWindow(const QString &window, const QRect &rect)
{
    if (const auto command = WindowBridge::makePlacement(window, rect))
        queue(*command);
}

void KWinBridge::setSurfaceAnimations(bool enabled)
{
    QDBusMessage message = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.KWin"),
        QStringLiteral("/Effects"),
        QStringLiteral("org.kde.kwin.Effects"),
        enabled ? QStringLiteral("loadEffect") : QStringLiteral("unloadEffect"));
    message << QStringLiteral("nashi-morph");
    QDBusConnection::sessionBus().asyncCall(message);
}

void KWinBridge::queue(const WindowBridge::Command &command)
{
    if (!m_loaded) {
        qWarning()
            << "Nashi KWinBridge: script KWin absent, commande ignorée:"
            << command.action;
        return;
    }

    m_commands.append(command);

    // Script bloqué ou absent : on ne garde que les plus récentes
    constexpr qsizetype MaxQueuedCommands = 64;

    while (m_commands.size() > MaxQueuedCommands)
        m_commands.removeFirst();

    answerPoll();
}
