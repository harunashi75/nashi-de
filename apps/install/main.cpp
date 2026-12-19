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
    app.setApplicationName(QStringLiteral("nashi-install"));
    app.setApplicationDisplayName(QStringLiteral("Nashi OS"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.Install"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Install.svg")));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    Nashi::loadTranslations(app, QStringLiteral("nashi-install"));
    // Sa langue est celle choisie sur sa première page (Installer::setLanguage),
    // qu'il annonce lui-même au reste du live
    Nashi::ignoreLanguageChanges(app);

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiInstall", "Main");
    return app.exec();
}
