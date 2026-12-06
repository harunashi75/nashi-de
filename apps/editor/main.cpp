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
    app.setApplicationName(QStringLiteral("nashi-editor"));
    app.setApplicationDisplayName(QStringLiteral("Nashi Editor"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.Editor"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Editor.svg")));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    Nashi::loadTranslations(app, QStringLiteral("nashi-editor"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QCoreApplication::translate("main", "Éditeur de texte et de code de Nashi"));
    parser.addHelpOption();
    parser.addPositionalArgument(QStringLiteral("chemins"),
        QCoreApplication::translate("main", "Fichiers à ouvrir, ou un dossier à afficher comme projet."),
        QCoreApplication::translate("main", "[chemins…]"));
    parser.process(app);

    // Chemins absolus ; les URL file:// des gestionnaires de fichiers aussi
    QStringList paths;
    for (const QString &argument : parser.positionalArguments()) {
        const QUrl url = QUrl::fromUserInput(argument, QDir::currentPath(), QUrl::AssumeLocalFile);
        if (url.isLocalFile())
            paths.append(QDir::cleanPath(url.toLocalFile()));
    }

    QQmlApplicationEngine engine;
    engine.setInitialProperties({ { QStringLiteral("initialPaths"), paths } });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiEditor", "Main");
    return app.exec();
}
