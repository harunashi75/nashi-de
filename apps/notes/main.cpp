#include "notestore.h"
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
    app.setApplicationName(QStringLiteral("nashi-notes"));
    app.setApplicationDisplayName(QStringLiteral("Nashi Notes"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.Notes"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Notes.svg")));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    Nashi::loadTranslations(app, QStringLiteral("nashi-notes"));

    NoteStore store(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/notes.json"));

    QQmlApplicationEngine engine;
    engine.setInitialProperties({ { QStringLiteral("store"), QVariant::fromValue(&store) } });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiNotes", "Main");
    return app.exec();
}
