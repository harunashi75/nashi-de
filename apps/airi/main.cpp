#include "assistant.h"
#include "systemactions.h"
#include "translations.h"

#include <QDir>
#include <QGuiApplication>
#include <QIcon>
#include <QLockFile>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStandardPaths>

#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("nashi-airi"));
    app.setApplicationDisplayName(QStringLiteral("Airi"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.Airi"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Airi.svg")));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    Nashi::loadTranslations(app, QStringLiteral("nashi-airi"));

    // Une seule instance écrit les données
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(directory);
    QLockFile lock(directory + QStringLiteral("/airi.lock"));
    lock.setStaleLockTime(0);
    if (!lock.tryLock()) {
        qWarning("Airi est déjà ouverte.");
        return EXIT_FAILURE;
    }

    SystemActions actions;
    Assistant assistant(directory, &actions);

    QQmlApplicationEngine engine;
    engine.setInitialProperties({ { QStringLiteral("assistant"), QVariant::fromValue(&assistant) } });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiAiri", "Main");
    return app.exec();
}
