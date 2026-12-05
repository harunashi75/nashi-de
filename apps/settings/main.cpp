#include <QCommandLineParser>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

#include <QtQml/qqmlextensionplugin.h>

#include "controls/bluetoothcontrol.h"
#include "controls/displaycontrol.h"
#include "controls/networkcontrol.h"
#include "controls/powercontrol.h"
#include "controls/wifinetworks.h"
#include "settingssingletons.h"

// Thème et composants Nashi (kit/), embarqués dans le binaire
Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    app.setApplicationName(QStringLiteral("nashi-settings"));
    app.setApplicationDisplayName(QStringLiteral("Nashi Settings"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setApplicationVersion(QStringLiteral(NASHI_VERSION));

    // Relie la fenêtre à org.nashi.Settings.desktop (icône du dock,
    // regroupement des fenêtres par le shell)
    QGuiApplication::setDesktopFileName(QStringLiteral("org.nashi.Settings"));
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Settings.svg")));

    // Style « Basic » : les apps Nashi dessinent tout elles-mêmes
    // (NashiKit), sans hériter de Breeze.
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    DisplayControl displayControl;

    DisplayControlSingleton::setInstance(&displayControl);

    NetworkControl networkControl;
    WifiNetworks wifiNetworks;
    BluetoothControl bluetoothControl;
    PowerControl powerControl;

    NetworkControlSingleton::setInstance(&networkControl);
    WifiNetworksSingleton::setInstance(&wifiNetworks);
    BluetoothControlSingleton::setInstance(&bluetoothControl);
    PowerControlSingleton::setInstance(&powerControl);

    // --page <id> : page ouverte au lancement (menu du bureau du shell,
    // « Paramètres d'affichage » → display)
    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addOption({ QStringLiteral("page"),
                       QStringLiteral("Page affichée à l'ouverture."),
                       QStringLiteral("id") });
    // --welcome : assistant au premier lancement, ouvert par le shell
    parser.addOption({ QStringLiteral("welcome"),
                       QStringLiteral("Assistant au premier lancement.") });
    parser.process(app);

    QQmlApplicationEngine engine;

    if (parser.isSet(QStringLiteral("page"))) {
        engine.setInitialProperties({
            { QStringLiteral("page"), parser.value(QStringLiteral("page")) }
        });
    }

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(EXIT_FAILURE); },
        Qt::QueuedConnection
    );

    engine.loadFromModule("NashiSettings",
        parser.isSet(QStringLiteral("welcome")) ? "Welcome" : "Main");

    return app.exec();
}
