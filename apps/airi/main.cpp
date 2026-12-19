#include "airiservice.h"
#include "assistant.h"
#include "coreclient.h"
#include "language.h"
#include "translations.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDir>
#include <QGuiApplication>
#include <QIcon>
#include <QLockFile>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTimer>

#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

using namespace Qt::StringLiterals;

namespace {

// Le temps que les contrôles lisent l'état du système (Bluetooth,
// luminosité…) avant la première demande
constexpr int ServiceStartDelay = 800;

}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(u"nashi-airi"_s);
    app.setApplicationDisplayName(u"Airi"_s);
    app.setOrganizationName(u"Nashi"_s);
    app.setDesktopFileName(u"org.nashi.Airi"_s);
    app.setWindowIcon(QIcon(u":/nashi/icons/org.nashi.Airi.svg"_s));
    QQuickStyle::setStyle(u"Basic"_s);
    Nashi::loadTranslations(app, u"nashi-airi"_s);

    // --service : démarrée par D-Bus ou systemd, sans fenêtre
    const bool service = app.arguments().contains(u"--service"_s);
    if (service)
        app.setQuitOnLastWindowClosed(false);

    // Déjà ouverte : on lui demande sa fenêtre
    auto bus = QDBusConnection::sessionBus();
    const QString name = QLatin1String(AiriService::Name);
    if (bus.interface() && bus.interface()->isServiceRegistered(name)) {
        if (!service) {
            bus.call(QDBusMessage::createMethodCall(name, QLatin1String(AiriService::Path), name, u"Show"_s));
        }
        return EXIT_SUCCESS;
    }

    // Une seule instance écrit les données
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(directory);
    QLockFile lock(directory + u"/airi.lock"_s);
    lock.setStaleLockTime(0);
    if (!lock.tryLock()) {
        qWarning("Airi est déjà ouverte.");
        return EXIT_FAILURE;
    }

    CoreClient actions;
    Assistant assistant(directory, &actions);
    QObject::connect(Nashi::LanguageNotifier::instance(), &Nashi::LanguageNotifier::changed,
                     &assistant, &Assistant::followLanguage);
    // Seul le bureau lui confie des phrases (installé, ou dans ce build)
    AiriService dbus(&assistant, { QCoreApplication::applicationDirPath() + u"/nashi-desktop"_s,
                                   QStringLiteral(NASHI_DESKTOP_BIN), QStringLiteral(NASHI_DESKTOP_BUILD_BIN) });

    QQmlApplicationEngine engine;
    engine.setInitialProperties({ { u"assistant"_s, QVariant::fromValue(&assistant) } });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);

    // La fenêtre n'est créée que lorsqu'on la demande
    const auto showWindow = [&engine] {
        if (engine.rootObjects().isEmpty())
            engine.loadFromModule("NashiAiri", "Main");
        if (auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0))) {
            window->show();
            window->raise();
            window->requestActivate();
        }
    };
    QObject::connect(&dbus, &AiriService::showRequested, &app, showWindow);

    const auto publish = [&bus, &dbus, name] {
        if (!bus.registerObject(QLatin1String(AiriService::Path), &dbus,
                QDBusConnection::ExportAllSlots) || !bus.registerService(name))
            qWarning("Airi : service D-Bus indisponible.");
    };
    if (service) {
        QTimer::singleShot(ServiceStartDelay, &app, publish);
    } else {
        publish();
        showWindow();
    }
    return app.exec();
}
