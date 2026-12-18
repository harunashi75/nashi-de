#include <QCommandLineParser>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStandardPaths>

#include <QtQml/qqmlextensionplugin.h>

#include "controls/bluetoothcontrol.h"
#include "controls/displaycontrol.h"
#include "controls/networkcontrol.h"
#include "controls/powercontrol.h"
#include "controls/wifinetworks.h"
#include "settingssingletons.h"
#include "translations.h"

// Thème et composants Nashi (kit/), embarqués dans le binaire
Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    // L'assistant du premier lancement est une application à part pour le
    // bureau : son propre identifiant (org.nashi.Welcome), donc sa propre
    // icône et son propre bouton dans le dock, comme GNOME Tour. Même
    // binaire que Réglages, dont il réutilise les pages.
    const bool welcome = app.arguments().contains(QStringLiteral("--welcome"));

    app.setApplicationName(welcome ? QStringLiteral("nashi-welcome") : QStringLiteral("nashi-settings"));
    app.setApplicationDisplayName(welcome ? QStringLiteral("Bienvenue dans Nashi")
                                          : QStringLiteral("Nashi Settings"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setApplicationVersion(QStringLiteral(NASHI_VERSION));

    // Relie la fenêtre à son .desktop (icône du dock, regroupement des
    // fenêtres par le shell)
    QGuiApplication::setDesktopFileName(welcome ? QStringLiteral("org.nashi.Welcome")
                                                : QStringLiteral("org.nashi.Settings"));
    QGuiApplication::setWindowIcon(QIcon(welcome ? QStringLiteral(":/nashi/icons/org.nashi.Welcome.svg")
                                                 : QStringLiteral(":/nashi/icons/org.nashi.Settings.svg")));

    // Style « Basic » : les apps Nashi dessinent tout elles-mêmes
    // (NashiKit), sans hériter de Breeze.
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    Nashi::loadTranslations(app, QStringLiteral("nashi-settings"));
    if (welcome)
        app.setApplicationDisplayName(QCoreApplication::translate("main", "Bienvenue dans Nashi"));

    // Les mêmes fichiers qu'Airi
    AiriSettings airiSettings(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
        + QStringLiteral("/Nashi/nashi-airi"));
    AiriSettingsSingleton::setInstance(&airiSettings);

    WebSettings webSettings;
    WebSettingsSingleton::setInstance(&webSettings);
    MemorySettings memorySettings(MemorySettings::defaultPath());
    MemorySettingsSingleton::setInstance(&memorySettings);

    // Le même fichier que le bureau (Nashi Core)
    PermissionSettings permissionSettings(Core::PermissionStore::defaultPath());
    PermissionSettingsSingleton::setInstance(&permissionSettings);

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
                       QCoreApplication::translate("main", "Page affichée à l’ouverture."),
                       QStringLiteral("id") });
    // --welcome : assistant au premier lancement, ouvert par le shell
    parser.addOption({ QStringLiteral("welcome"),
                       QCoreApplication::translate("main", "Assistant au premier lancement.") });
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
