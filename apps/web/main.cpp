#include "pagemanager.h"
#include "translations.h"
#include "weblogic.h"

#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStandardPaths>
#include <QTimer>
#include <QtWebEngineQuick/QQuickWebEngineDownloadRequest>
#include <QtWebEngineQuick/QQuickWebEngineProfile>
#include <QtWebEngineQuick/QtWebEngineQuick>

#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

using namespace Qt::StringLiterals;

namespace {

// Sans page ouverte, le service s'arrête après ce délai
constexpr int IdleMinutes = 10;

}

int main(int argc, char *argv[])
{
    QtWebEngineQuick::initialize();
    QGuiApplication app(argc, argv);
    app.setApplicationName(u"nashi-web"_s);
    app.setApplicationDisplayName(u"Nashi Web"_s);
    app.setOrganizationName(u"Nashi"_s);
    app.setDesktopFileName(u"org.nashi.Web"_s);
    app.setWindowIcon(QIcon(u":/nashi/icons/org.nashi.Web.svg"_s));
    QQuickStyle::setStyle(u"Basic"_s);
    Nashi::loadTranslations(app, u"nashi-web"_s);

    QCommandLineParser parser;
    parser.setApplicationDescription(QCoreApplication::translate("main", "Le Web de Nashi OS"));
    parser.addHelpOption();
    const QCommandLineOption service(u"service"_s,
        QCoreApplication::translate("main", "Démarre sans page (appelé par D-Bus)."));
    parser.addOption(service);
    parser.addPositionalArgument(u"urls"_s, QCoreApplication::translate("main", "Adresses à ouvrir."),
        QCoreApplication::translate("main", "[adresses…]"));
    parser.process(app);

    // Déjà lancé : on lui confie les adresses
    auto bus = QDBusConnection::sessionBus();
    const QString name = QLatin1String(PageManager::Name);
    if (bus.interface() && bus.interface()->isServiceRegistered(name)) {
        for (const QString &argument : parser.positionalArguments()) {
            bus.call(QDBusMessage::createMethodCall(name, QLatin1String(PageManager::Path), name, u"Open"_s)
                << WebLogic::addressFrom(argument).toString());
        }
        return EXIT_SUCCESS;
    }

    app.setQuitOnLastWindowClosed(false);

    // Un profil nommé, gardé sur disque (~/.local/share/Nashi/nashi-web) :
    // cookies, connexions et cache survivent à l'arrêt du service. Le profil
    // par défaut de Qt WebEngine est privé et oubliait tout.
    auto *profile = new QQuickWebEngineProfile(u"nashi-web"_s, &app);
    profile->setPersistentCookiesPolicy(QQuickWebEngineProfile::AllowPersistentCookies);
    profile->setHttpCacheType(QQuickWebEngineProfile::DiskHttpCache);

    // Les téléchargements vont dans le dossier Téléchargements
    const QString downloads = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    QObject::connect(profile, &QQuickWebEngineProfile::downloadRequested, &app,
        [downloads](QQuickWebEngineDownloadRequest *download) {
            download->setDownloadDirectory(downloads);
            download->accept();
        });

    QQmlApplicationEngine engine;
    PageManager pages(&engine, profile);
    if (!pages.publish()) {
        qWarning("Nashi Web : service D-Bus indisponible.");
        return EXIT_FAILURE;
    }

    for (const QString &argument : parser.positionalArguments()) {
        const QUrl url = WebLogic::resolve(argument);
        if (url.isValid())
            pages.Open(url.toString());
        else
            pages.Search(argument);
    }

    // Sans page, le service s'éteint de lui-même (le moteur Web pèse lourd)
    QTimer idle;
    idle.setSingleShot(true);
    idle.setInterval(IdleMinutes * 60 * 1000);
    QObject::connect(&idle, &QTimer::timeout, &app, [&app, &pages] {
        if (pages.pageCount() == 0)
            app.quit();
    });
    const auto watch = [&idle, &pages] {
        if (pages.pageCount() == 0)
            idle.start();
        else
            idle.stop();
    };
    QObject::connect(&pages, &PageManager::pagesChanged, &app, watch);
    watch();
    return app.exec();
}
