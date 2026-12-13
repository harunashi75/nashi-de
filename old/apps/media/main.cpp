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
    app.setApplicationName(QStringLiteral("nashi-media"));
    app.setApplicationDisplayName(QStringLiteral("Nashi Media"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.Media"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Media.svg")));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    Nashi::loadTranslations(app, QStringLiteral("nashi-media"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QCoreApplication::translate("main", "Lecteur audio et vidéo de Nashi"));
    parser.addHelpOption();
    parser.addPositionalArgument(QStringLiteral("media"),
        QCoreApplication::translate("main", "Fichiers ou dossiers à lire."), QCoreApplication::translate("main", "[médias…]"));
    parser.process(app);

    QList<QUrl> media;
    for (const QString &argument : parser.positionalArguments())
        media << QUrl::fromUserInput(argument, QDir::currentPath(), QUrl::AssumeLocalFile);

    QQmlApplicationEngine engine;
    engine.setInitialProperties({ { QStringLiteral("initialMedia"), QVariant::fromValue(media) } });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiMedia", "Main");
    return app.exec();
}
