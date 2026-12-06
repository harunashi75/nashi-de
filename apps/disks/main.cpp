#include "translations.h"
#include "udisksclient.h"

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("nashi-disks"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.Disks"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Disks.svg")));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    Nashi::loadTranslations(app, QStringLiteral("nashi-disks"));
    app.setApplicationDisplayName(QCoreApplication::translate("main", "Disques"));

    UDisksClient client;

    QQmlApplicationEngine engine;
    engine.setInitialProperties({ { QStringLiteral("client"), QVariant::fromValue(&client) } });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiDisks", "Main");
    return app.exec();
}
