#include "torrentremote.h"
#include "torrentsession.h"
#include "translations.h"

#include <QTimer>
#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDir>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QSettings>
#include <QStandardPaths>

#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

using namespace Qt::StringLiterals;

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(u"nashi-torrent"_s);
    app.setOrganizationName(u"Nashi"_s);
    app.setDesktopFileName(u"org.nashi.Torrent"_s);
    app.setWindowIcon(QIcon(u":/nashi/icons/org.nashi.Torrent.svg"_s));
    QQuickStyle::setStyle(u"Basic"_s);
    Nashi::loadTranslations(app, u"nashi-torrent"_s);
    app.setApplicationDisplayName(u"Torrent"_s);

    QCommandLineParser parser;
    parser.setApplicationDescription(QCoreApplication::translate("main", "Télécharge des torrents"));
    parser.addHelpOption();
    parser.addPositionalArgument(u"torrents"_s, QCoreApplication::translate("main", "Liens magnet ou fichiers .torrent."),
                                 u"[torrents…]"_s);
    parser.process(app);

    QStringList sources;
    for (const QString &argument : parser.positionalArguments()) {
        sources << (argument.startsWith(u"magnet:"_s) || argument.startsWith(u"file:"_s)
                        ? argument : QDir::current().absoluteFilePath(argument));
    }

    // Une seule instance : deux sessions se disputeraient les mêmes fichiers
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.isConnected() && !bus.registerService(u"org.nashi.Torrent"_s)) {
        QDBusMessage message = QDBusMessage::createMethodCall(
            u"org.nashi.Torrent"_s, u"/Torrent"_s, u"org.nashi.Torrent"_s, u"Open"_s);
        message << sources;
        bus.call(message);
        return 0;
    }

    QSettings settings;
    TorrentSession::Options options;
    options.stateDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + u"/transfers"_s;
    options.savePath = settings.value(u"savePath"_s,
        QStandardPaths::writableLocation(QStandardPaths::DownloadLocation)).toString();
    TorrentSession session(options);
    session.setSeedAfter(settings.value(u"seedAfter"_s, false).toBool());
    QObject::connect(&session, &TorrentSession::savePathChanged, &app,
        [&] { settings.setValue(u"savePath"_s, session.savePath()); });
    QObject::connect(&session, &TorrentSession::seedAfterChanged, &app,
        [&] { settings.setValue(u"seedAfter"_s, session.seedAfter()); });
    QObject::connect(&session, &TorrentSession::finished, &app, [](const QString &name) {
        QDBusMessage notify = QDBusMessage::createMethodCall(u"org.freedesktop.Notifications"_s,
            u"/org/freedesktop/Notifications"_s, u"org.freedesktop.Notifications"_s, u"Notify"_s);
        notify << u"Torrent"_s << uint(0) << u"org.nashi.Torrent"_s
               << QCoreApplication::translate("main", "Téléchargement terminé") << name.toHtmlEscaped()
               << QStringList() << QVariantMap { { u"desktop-entry"_s, u"org.nashi.Torrent"_s } } << -1;
        QDBusConnection::sessionBus().asyncCall(notify);
    });

    TorrentRemote remote;
    remote.summary = [&session] { return session.summary(); };
    QObject::connect(&remote, &TorrentRemote::pauseRequested, &session,
        [&session](bool paused) { paused ? session.pauseAll() : session.resumeAll(); });
    bus.registerObject(u"/Torrent"_s, &remote,
        QDBusConnection::ExportScriptableSlots | QDBusConnection::ExportScriptableSignals);
    // Au plus une annonce par seconde, et seulement si quelque chose a bougé
    QTimer announce;
    QString announced;
    QObject::connect(&announce, &QTimer::timeout, &remote, [&remote, &session, &announced] {
        const QString summary = session.summary();
        if (summary == announced)
            return;
        announced = summary;
        emit remote.Changed();
    });
    announce.start(1000);

    QQmlApplicationEngine engine;
    engine.setInitialProperties({
        { u"session"_s, QVariant::fromValue(&session) },
        { u"remote"_s, QVariant::fromValue(&remote) },
        { u"startSources"_s, sources },
    });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiTorrent", "Main");
    const int result = app.exec();
    session.shutdown();
    return result;
}
