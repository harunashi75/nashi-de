#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QIcon>

#include "applauncher.h"
#include "appscanner.h"
#include "controls/audiocontrol.h"
#include "controls/networkcontrol.h"
#include "controls/bluetoothcontrol.h"
#include "controls/displaycontrol.h"
#include "controls/powercontrol.h"
#include "taskmanager.h"
#include "managers/thememanager.h"
#include "appfiltermodel.h"
#include "favoritesmanager.h"
#include "managers/notificationmanager.h"
#include "services/notificationservice.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    app.setApplicationName("Nova");
    app.setApplicationDisplayName("Nova Desktop");
    app.setOrganizationName("Nova");

    QIcon::setThemeName("breeze");

    AppLauncher appLauncher;
    AppListModel appListModel;
    AppFilterModel appFilterModel;
    AudioControl audioControl(&app);
    NetworkControl networkControl(&app);
    BluetoothControl bluetoothControl(&app);
    DisplayControl displayControl(&app);
    PowerControl powerControl(&app);
    TaskManager taskManager;
    ThemeManager themeManager(&app);
    FavoritesManager favoritesManager;
    NotificationManager notificationManager;
    NotificationService notificationService(
        &notificationManager,
        &app
    );

    appFilterModel.setSourceModel(&appListModel);

    QQmlApplicationEngine engine;

    QObject::connect(
        &appLauncher,
        &AppLauncher::applicationLaunched,
        &appListModel,
        &AppListModel::refreshUsage
    );

    engine.rootContext()->setContextProperty(
        "AppLauncher",
        &appLauncher
    );

    engine.rootContext()->setContextProperty(
        "AppListModel",
        &appListModel
    );

    engine.rootContext()->setContextProperty(
        "AppFilterModel",
        &appFilterModel
    );

    engine.rootContext()->setContextProperty(
        "AudioControl",
        &audioControl
    );

    engine.rootContext()->setContextProperty(
        "NetworkControl",
        &networkControl
    );

    engine.rootContext()->setContextProperty(
        "BluetoothControl",
        &bluetoothControl
    );

    engine.rootContext()->setContextProperty(
        "DisplayControl",
        &displayControl
    );

    engine.rootContext()->setContextProperty(
        "PowerControl",
        &powerControl
    );

    engine.rootContext()->setContextProperty(
        "TaskManager",
        &taskManager
    );

    engine.rootContext()->setContextProperty(
        "ThemeManager",
        &themeManager
    );

    engine.rootContext()->setContextProperty(
        "FavoritesManager",
        &favoritesManager
    );

    engine.rootContext()->setContextProperty(
        "NotificationManager",
        &notificationManager
    );

    engine.rootContext()->setContextProperty(
        "NotificationService",
        &notificationService
    );

    engine.loadFromModule("NovaUI", "Main");

    if (engine.rootObjects().isEmpty())
        return EXIT_FAILURE;

    return app.exec();
}