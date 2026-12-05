#include "fileactions.h"
#include "filelocation.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDir>
#include <QFileInfo>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QUrl>

#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("nashi-files"));
    app.setApplicationDisplayName(QStringLiteral("Nashi Files"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.Files"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Files.svg")));
    QIcon::setThemeName(QStringLiteral("Nashi"));
    QIcon::setFallbackThemeName(QStringLiteral("breeze"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Gestionnaire de fichiers de Nashi"));
    parser.addHelpOption();
    parser.addOption({QStringLiteral("automount"), QStringLiteral("Surveiller les volumes amovibles pour la session.")});
    parser.addPositionalArgument(QStringLiteral("dossier"), QStringLiteral("Dossier ou adresse SMB/SFTP à ouvrir."), QStringLiteral("[dossier]"));
    parser.process(app);

    if (parser.isSet(QStringLiteral("automount"))) {
        if (!QDBusConnection::sessionBus().registerService(QStringLiteral("org.nashi.Files.Automount")))
            return EXIT_FAILURE;
        FileActions actions;
        app.setQuitOnLastWindowClosed(false);
        actions.startAutoMountMonitor();
        return app.exec();
    }

    QUrl location = QUrl::fromLocalFile(QDir::homePath());
    QString error;
    if (!parser.positionalArguments().isEmpty()) {
        const QString argument = parser.positionalArguments().first();
        const QUrl url = QUrl::fromUserInput(argument, QDir::currentPath(), QUrl::AssumeLocalFile);
        const QFileInfo info(url.toLocalFile());
        if (isNetworkLocation(url))
            location = url;
        else if (isFileLocation(url) && info.isDir() && info.isReadable() && info.isExecutable())
            location = QUrl::fromLocalFile(info.absoluteFilePath());
        else
            error = QStringLiteral("Impossible d’ouvrir « %1 ».").arg(url.toDisplayString(QUrl::RemovePassword));
    }

    QQmlApplicationEngine engine;
    engine.setInitialProperties({
        { QStringLiteral("initialFolder"), location },
        { QStringLiteral("initialError"), error },
    });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiFiles", "Main");
    return app.exec();
}
