#include "translations.h"

#include <QCommandLineParser>
#include <QDir>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QUrl>

#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("nashi-photos"));
    app.setApplicationDisplayName(QStringLiteral("Nashi Photos"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.Photos"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Photos.svg")));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    Nashi::loadTranslations(app, QStringLiteral("nashi-photos"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QCoreApplication::translate("main", "Visionneuse d'images de Nashi"));
    parser.addHelpOption();
    parser.addPositionalArgument(QStringLiteral("images"),
        QCoreApplication::translate("main", "Images ou dossier à ouvrir."), QCoreApplication::translate("main", "[images…]"));
    parser.process(app);

    QList<QUrl> images;
    for (const QString &argument : parser.positionalArguments())
        images << QUrl::fromUserInput(argument, QDir::currentPath(), QUrl::AssumeLocalFile);

    QQmlApplicationEngine engine;
    engine.setInitialProperties({ { QStringLiteral("initialImages"), QVariant::fromValue(images) } });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiPhotos", "Main");
    return app.exec();
}
