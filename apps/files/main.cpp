#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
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
    app.setApplicationName(QStringLiteral("nashi-files"));
    app.setApplicationDisplayName(QStringLiteral("Nashi Files"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.Files"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Files.svg")));
    QIcon::setThemeName(QStringLiteral("breeze"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Gestionnaire de fichiers de Nashi"));
    parser.addHelpOption();
    parser.addPositionalArgument(QStringLiteral("dossier"), QStringLiteral("Dossier local à ouvrir."), QStringLiteral("[dossier]"));
    parser.process(app);

    QString location = QDir::homePath();
    QString error;
    if (!parser.positionalArguments().isEmpty()) {
        const QString argument = parser.positionalArguments().first();
        const QUrl url = QUrl::fromUserInput(argument, QDir::currentPath(), QUrl::AssumeLocalFile);
        const QFileInfo info(url.toLocalFile());
        if (url.isLocalFile() && info.isDir() && info.isReadable() && info.isExecutable())
            location = info.absoluteFilePath();
        else
            error = QStringLiteral("Impossible d’ouvrir « %1 ».").arg(argument);
    }

    QQmlApplicationEngine engine;
    engine.setInitialProperties({
        { QStringLiteral("initialFolder"), QUrl::fromLocalFile(location) },
        { QStringLiteral("initialError"), error },
    });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiFiles", "Main");
    return app.exec();
}
