#include "eventstore.h"
#include "icsimport.h"
#include "translations.h"

#include <QDir>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStandardPaths>
#include <QUrl>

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

    IcsImport importer(&store);
    // « nashi-calendar fichier.ics » : la fenêtre propose de l'importer
    const QStringList arguments = app.arguments().mid(1);
    const QUrl file = arguments.isEmpty() ? QUrl()
        : QUrl::fromUserInput(arguments.first(), QDir::currentPath(), QUrl::AssumeLocalFile);

    QQmlApplicationEngine engine;
    engine.setInitialProperties({ { QStringLiteral("store"), QVariant::fromValue(&store) },
                                  { QStringLiteral("importer"), QVariant::fromValue(&importer) },
                                  { QStringLiteral("initialFile"), file } });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiCalendar", "Main");
    return app.exec();
}
