// nashi-greeter : écran de connexion de Nashi, lancé par greetd dans
// KWin (nashi-greeter-session). « nashi-greeter --demo » en montre
// l'aperçu dans une fenêtre, depuis n'importe quel bureau.

#include "greeter.h"
#include "translations.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QTimer>

#include <QtQml/qqmlextensionplugin.h>

#include <cstdio>

Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

using namespace Qt::StringLiterals;

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(u"nashi-greeter"_s);
    app.setApplicationDisplayName(u"Nashi Login Manager"_s);
    app.setOrganizationName(u"Nashi"_s);
    QQuickStyle::setStyle(u"Basic"_s);
    Nashi::loadTranslations(app, u"nashi-greeter"_s);

    const bool demo = app.arguments().contains(u"--demo"_s);
    Greeter::Options options {
        demo ? QString() : qEnvironmentVariable("GREETD_SOCK"),
        u"/etc/passwd"_s,
        { u"/usr/local/share/wayland-sessions"_s, u"/usr/share/wayland-sessions"_s },
        demo ? u"/dev/null"_s : u"/var/cache/nashi-greeter/state.ini"_s,
        LoginConfig::systemPaths().directory,
    };
    // Sans greetd, ne jamais retomber en silence sur le faux mot de passe
    if (!demo && options.socketPath.isEmpty()) {
        std::fputs("nashi-greeter: GREETD_SOCK is not set (use --demo for a preview)\n", stderr);
        return EXIT_FAILURE;
    }

    Greeter greeter(options);
    // greetd lance la session quand ce processus et KWin se terminent
    // Le temps du saut vers le bureau
    QObject::connect(&greeter, &Greeter::started, &app,
        [&app] { QTimer::singleShot(600, &app, &QCoreApplication::quit); });

    QQmlApplicationEngine engine;
    engine.setInitialProperties({ { u"greeter"_s, QVariant::fromValue(&greeter) } });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiGreeter", "Main");
    return app.exec();
}
