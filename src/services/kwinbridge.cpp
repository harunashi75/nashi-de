#include "kwinbridge.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDebug>
#include <QFileInfo>

namespace
{
constexpr auto KWinService = "org.kde.KWin";
constexpr auto ScriptingPath = "/Scripting";
constexpr auto ScriptingInterface = "org.kde.kwin.Scripting";
constexpr auto PluginName = "nashi-bridge";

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
    if (qEnvironmentVariableIsSet("NASHI_NO_KWIN_BRIDGE"))
        return;

    QDBusConnectionInterface *bus =
        QDBusConnection::sessionBus().interface();

    if (!bus || !bus->isServiceRegistered(
            QString::fromLatin1(KWinService))) {
        qWarning()
            << "Nashi KWinBridge: KWin introuvable sur D-Bus,"
            << "les fenêtres ne seront pas suivies";
        return;
    }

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
