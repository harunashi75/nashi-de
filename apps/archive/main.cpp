#include "archivesession.h"

#include <QCommandLineParser>
#include <QDir>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QtQml/qqml.h>
#include <QQuickStyle>
#include <QUrl>

#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("nashi-archive"));
    app.setApplicationDisplayName(QStringLiteral("Nashi Archive"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.Archive"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Archive.svg")));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Gestionnaire d'archives de Nashi"));
    parser.addHelpOption();
    parser.addOption({{QStringLiteral("c"), QStringLiteral("compress")},
                      QStringLiteral("Prépare une nouvelle archive avec les fichiers donnés.")});
    parser.addOption({{QStringLiteral("x"), QStringLiteral("extract-here")},
                      QStringLiteral("Extrait l'archive à côté d'elle, sans ouvrir de fenêtre de choix.")});
    parser.addPositionalArgument(QStringLiteral("fichiers"),
                                 QStringLiteral("Archive à ouvrir, ou fichiers à compresser avec --compress."),
                                 QStringLiteral("[fichiers…]"));
    parser.process(app);

    QList<QUrl> urls;
    for (const QString &argument : parser.positionalArguments())
        urls << QUrl::fromUserInput(argument, QDir::currentPath(), QUrl::AssumeLocalFile);

    // Hors du module QML : la bibliothèque de base sert aussi aux tests
    qmlRegisterUncreatableType<ArchiveSession>("NashiArchive", 1, 0, "ArchiveSession",
                                               QStringLiteral("Créé par l'application"));
    ArchiveSession session;
    QQmlApplicationEngine engine;
    engine.setInitialProperties({
        {QStringLiteral("session"), QVariant::fromValue(&session)},
        {QStringLiteral("initialFiles"), QVariant::fromValue(urls)},
        {QStringLiteral("composeFirst"), parser.isSet(QStringLiteral("compress"))},
        {QStringLiteral("extractFirst"), parser.isSet(QStringLiteral("extract-here"))},
    });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiArchive", "Main");
    return app.exec();
}
