#include "aurbackend.h"
#include "catalog.h"
#include "flatpakbackend.h"
#include "pacmanbackend.h"
#include "store.h"
#include "storeservice.h"
#include "translations.h"

#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>

#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

using namespace Qt::StringLiterals;

// Store (design/calme/logiciels.html) : les logiciels de Flathub et d'Arch.
// « --service » : sans fenêtre, pour la ligne (D-Bus org.nashi.Store) ;
// la fenêtre vient avec Show.
int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(u"nashi-store"_s);
    app.setOrganizationName(u"Nashi"_s);
    app.setDesktopFileName(u"org.nashi.Store"_s);
    app.setWindowIcon(QIcon(u":/nashi/icons/org.nashi.Store.svg"_s));
    QQuickStyle::setStyle(u"Basic"_s);
    Nashi::loadTranslations(app, u"nashi-store"_s);
    app.setApplicationDisplayName(QCoreApplication::translate("main", "Store"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QCoreApplication::translate("main", "Les logiciels de Flathub et d’Arch"));
    parser.addHelpOption();
    parser.addOption({u"service"_s, QCoreApplication::translate("main", "Attendre la ligne, sans fenêtre.")});
    parser.addOption({u"updates"_s, QCoreApplication::translate("main", "Ouvrir les mises à jour.")});
    parser.addOption({u"installed"_s, QCoreApplication::translate("main", "Ouvrir les logiciels installés.")});
    parser.addPositionalArgument(u"app"_s, QCoreApplication::translate("main", "Le logiciel à montrer (son identifiant AppStream)."),
                                 u"[app]"_s);
    parser.process(app);

    const bool service = parser.isSet(u"service"_s);
    const QString page = parser.isSet(u"updates"_s) ? u"updates"_s
        : parser.isSet(u"installed"_s) ? u"installed"_s : u"discover"_s;
    const QString id = parser.positionalArguments().value(0);

    StoreCatalog catalog;
    FlatpakBackend flatpak;
    PacmanBackend pacman;
    AurBackend aur(&pacman);
    Store store(&catalog, &flatpak, &pacman);
    store.setAur(&aur);
    // Le bureau et Réglages, installés à côté ou dans ce build
    StoreService bus(&store, {
        QCoreApplication::applicationDirPath() + u"/nashi-desktop"_s,
        QStringLiteral(NASHI_DESKTOP_BIN),
        QStringLiteral(NASHI_DESKTOP_BUILD_BIN),
        QCoreApplication::applicationDirPath() + u"/nashi-settings"_s,
        QStringLiteral(NASHI_SETTINGS_BIN),
        QStringLiteral(NASHI_SETTINGS_BUILD_BIN),
    });

    // Déjà ouvert : c'est lui qui montre
    if (!bus.registerOnBus()) {
        if (!service) {
            auto message = QDBusMessage::createMethodCall(QLatin1String(StoreService::Service),
                QLatin1String(StoreService::Path), QLatin1String(StoreService::Service), u"Show"_s);
            message << page << id << QString();
            QDBusConnection::sessionBus().call(message, QDBus::Block, 3000);
        }
        return EXIT_SUCCESS;
    }
    store.start();

    QQmlApplicationEngine engine;
    engine.setInitialProperties({
        {u"store"_s, QVariant::fromValue(&store)},
        {u"service"_s, QVariant::fromValue(&bus)},
        {u"initialPage"_s, page},
        {u"initialApp"_s, id},
        {u"visible"_s, !service},
    });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiStore", "Main");

    // La fin d'une opération lancée depuis la ligne : une notification, si
    // la fenêtre n'est pas sous les yeux
    QObject::connect(&store, &Store::done, &app, [&](const QString &appId, const QString &verb, bool ok, const QString &error) {
        const auto roots = engine.rootObjects();
        const auto *window = roots.isEmpty() ? nullptr : qobject_cast<QQuickWindow *>(roots.first());
        if (window && window->isVisible() && window->isActive())
            return;
        const QVariantMap details = store.details(appId);
        const QString name = details.value(u"name"_s, appId).toString();
        const QString title = details.value(u"review"_s).toBool() ? QCoreApplication::translate("main", "%1 attend ta lecture").arg(name)
            : !ok ? QCoreApplication::translate("main", "%1 : ça n’a pas marché").arg(name)
            : verb == "install"_L1 ? QCoreApplication::translate("main", "%1 est là").arg(name)
            : verb == "update"_L1 ? QCoreApplication::translate("main", "%1 est à jour").arg(name)
            : QCoreApplication::translate("main", "%1 est retiré").arg(name);
        QDBusMessage notify = QDBusMessage::createMethodCall(u"org.freedesktop.Notifications"_s,
            u"/org/freedesktop/Notifications"_s, u"org.freedesktop.Notifications"_s, u"Notify"_s);
        notify << QCoreApplication::translate("main", "Store") << uint(0) << u"org.nashi.Store"_s << title
               << (ok ? QString() : error.toHtmlEscaped()) << QStringList()
               << QVariantMap{{u"desktop-entry"_s, u"org.nashi.Store"_s}} << -1;
        QDBusConnection::sessionBus().asyncCall(notify);
    });

    // Sans fenêtre et sans rien en cours, le Store s'en va
    app.setQuitOnLastWindowClosed(false);
    QTimer idle;
    idle.setInterval(service ? 120000 : 5000);
    QObject::connect(&idle, &QTimer::timeout, &app, [&] {
        const auto roots = engine.rootObjects();
        const auto *window = roots.isEmpty() ? nullptr : qobject_cast<QQuickWindow *>(roots.first());
        // exit() et non quit() : quit() demande d'abord aux fenêtres de se
        // fermer, et celle-ci refuse (elle se cache)
        if ((!window || !window->isVisible()) && !store.busy())
            QCoreApplication::exit(0);
    });
    idle.start();
    return app.exec();
}
