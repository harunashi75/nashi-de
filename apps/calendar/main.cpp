#include "eventstore.h"
#include "translations.h"

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStandardPaths>

#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("nashi-calendar"));
    app.setApplicationDisplayName(QStringLiteral("Nashi Calendar"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.Calendar"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Calendar.svg")));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    Nashi::loadTranslations(app, QStringLiteral("nashi-calendar"));

    EventStore store(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/events.json"));

    QQmlApplicationEngine engine;
    engine.setInitialProperties({ { QStringLiteral("store"), QVariant::fromValue(&store) } });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiCalendar", "Main");
    return app.exec();
}
