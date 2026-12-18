#include "downloads.h"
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

    // Seuls les adresses http(s) et les sites connus (« youtube ») s'ouvrent.
    // Le reste (un chemin, un file://…) est ignoré : en faire une recherche
    // enverrait le texte, et peut-être un nom de dossier, au moteur de recherche.
    QList<QUrl> addresses;
    for (const QString &argument : parser.positionalArguments()) {
        const QUrl url = WebLogic::resolve(argument);
        if (url.isValid())
            addresses.append(url);
        else
            qWarning("Nashi Web : « %s » n'est pas une adresse web, ignoré.", qUtf8Printable(argument));
    }

    // Déjà lancé : on lui confie les adresses
    auto bus = QDBusConnection::sessionBus();
    const QString name = QLatin1String(PageManager::Name);
    if (bus.interface() && bus.interface()->isServiceRegistered(name)) {
        for (const QUrl &url : std::as_const(addresses))
            bus.call(QDBusMessage::createMethodCall(name, QLatin1String(PageManager::Path), name, u"Open"_s) << url.toString());
        return EXIT_SUCCESS;
    }

    app.setQuitOnLastWindowClosed(false);

    // Un profil nommé, gardé sur disque (~/.local/share/Nashi/nashi-web) :
    // cookies, connexions et cache survivent à l'arrêt du service. Le profil
    // par défaut de Qt WebEngine est privé et oubliait tout.
    auto *profile = new QQuickWebEngineProfile(u"nashi-web"_s, &app);
    // Réglages › Web : on peut préférer tout oublier à chaque fois
    profile->setPersistentCookiesPolicy(WebLogic::keepLogins() ? QQuickWebEngineProfile::AllowPersistentCookies
                                                                : QQuickWebEngineProfile::NoPersistentCookies);
    profile->setHttpCacheType(QQuickWebEngineProfile::DiskHttpCache);

    // Les téléchargements vont dans le dossier Téléchargements, montrés par
    // des notifications
    Downloads downloads(QStandardPaths::writableLocation(QStandardPaths::DownloadLocation));
    QObject::connect(profile, &QQuickWebEngineProfile::downloadRequested, &downloads, &Downloads::add);

    QQmlApplicationEngine engine;
    PageManager pages(&engine, profile);
    pages.watchDownloads(&downloads);
    if (!pages.publish()) {
        qWarning("Nashi Web : service D-Bus indisponible.");
        return EXIT_FAILURE;
    }

    for (const QUrl &url : std::as_const(addresses))
        pages.Open(url.toString());

    // Sans page ni téléchargement, le service s'éteint de lui-même (le moteur
    // Web pèse lourd)
    QTimer idle;
    idle.setSingleShot(true);
    idle.setInterval(IdleMinutes * 60 * 1000);
    const auto unused = [&pages, &downloads] { return pages.pageCount() == 0 && downloads.active() == 0; };
    QObject::connect(&idle, &QTimer::timeout, &app, [&app, unused] {
        if (unused())
            app.quit();
    });
    const auto watch = [&idle, unused] {
        if (unused())
            idle.start();
        else
            idle.stop();
    };
    QObject::connect(&pages, &PageManager::pagesChanged, &app, watch);
    QObject::connect(&downloads, &Downloads::activeChanged, &app, watch);
    watch();
    return app.exec();
}
