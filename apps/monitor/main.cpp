#include "processmodel.h"
#include "resourcemonitor.h"
#include "translations.h"

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("nashi-monitor"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.Monitor"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Monitor.svg")));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    Nashi::loadTranslations(app, QStringLiteral("nashi-monitor"));
    app.setApplicationDisplayName(QCoreApplication::translate("main", "Moniteur système"));

    ResourceMonitor monitor;
    ProcessModel processes;

    QQmlApplicationEngine engine;
    engine.setInitialProperties({
        { QStringLiteral("monitor"), QVariant::fromValue(&monitor) },
        { QStringLiteral("processes"), QVariant::fromValue(&processes) },
    });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiMonitor", "Main");
    return app.exec();
}
