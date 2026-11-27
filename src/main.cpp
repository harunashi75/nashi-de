#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QIcon>
#include <QDir>
#include <QFile>
#include <QStandardPaths>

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
#include "services/shortcutmanager.h"

// Le projet s'appelait Nova : reprend les réglages et les favoris
// existants (~/.config/Nova -> ~/.config/Nashi) au premier lancement.
// Ne fait rien si Nashi a déjà sa configuration.
static void migrateLegacyConfig()
{
    const QString base = QStandardPaths::writableLocation(
        QStandardPaths::GenericConfigLocation
    );

    const QDir oldDir(base + QStringLiteral("/Nova"));
    const QDir newDir(base + QStringLiteral("/Nashi"));

    if (!oldDir.exists() || newDir.exists())
        return;

    QDir().mkpath(newDir.absolutePath());

    const QList<QPair<QString, QString>> files = {
        { QStringLiteral("Nova.conf"), QStringLiteral("Nashi.conf") },
        { QStringLiteral("NovaDesktop.conf"), QStringLiteral("NashiDesktop.conf") },
    };

    for (const auto &f : files) {
        if (oldDir.exists(f.first)) {
            QFile::copy(
                oldDir.filePath(f.first),
                newDir.filePath(f.second)
            );
        }
    }
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    app.setApplicationName("Nashi");
    app.setApplicationDisplayName("Nashi Desktop");
    app.setOrganizationName("Nashi");

    migrateLegacyConfig();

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

    ShortcutManager shortcutManager;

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

    engine.rootContext()->setContextProperty(
        "Shortcuts",
        &shortcutManager
    );

    engine.loadFromModule("NashiUI", "Main");

    if (engine.rootObjects().isEmpty())
        return EXIT_FAILURE;

    return app.exec();
}