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
    app.setApplicationName(QStringLiteral("nashi-pdf"));
    app.setApplicationDisplayName(QStringLiteral("Nashi PDF"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.PDF"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.PDF.svg")));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    Nashi::loadTranslations(app, QStringLiteral("nashi-pdf"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QCoreApplication::translate("main", "Lecteur PDF de Nashi"));
    parser.addHelpOption();
    parser.addPositionalArgument(QCoreApplication::translate("main", "fichier"), QCoreApplication::translate("main", "Document PDF à ouvrir."),
        QCoreApplication::translate("main", "[fichier]"));
    parser.process(app);

    QUrl document;
    if (!parser.positionalArguments().isEmpty()) {
        document = QUrl::fromUserInput(parser.positionalArguments().first(),
            QDir::currentPath(), QUrl::AssumeLocalFile);
    }

    QQmlApplicationEngine engine;
    engine.setInitialProperties({ { QStringLiteral("initialDocument"), document } });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiPdf", "Main");
    return app.exec();
}
