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

// Le Lecteur (Calme, design/calme/apps.html) : Nashi PDF, Photos et Media
// en une seule application. On ouvre une chose ; la surface s'adapte.
int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("nashi-reader"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.Reader"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Reader.svg")));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    Nashi::loadTranslations(app, QStringLiteral("nashi-reader"));
    app.setApplicationDisplayName(QCoreApplication::translate("main", "Lecteur"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QCoreApplication::translate("main", "Lecteur de Nashi : pages, tableaux, images et films"));
    parser.addHelpOption();
    parser.addPositionalArgument(QStringLiteral("fichiers"),
        QCoreApplication::translate("main", "Ce qu'il faut ouvrir : PDF, images, audio, vidéo ou dossiers."),
        QCoreApplication::translate("main", "[fichiers…]"));
    const QCommandLineOption newTable(QStringLiteral("new-table"),
        QCoreApplication::translate("main", "Ouvrir un tableau neuf de ce nom."),
        QCoreApplication::translate("main", "nom"));
    parser.addOption(newTable);
    const QCommandLineOption newPage(QStringLiteral("new-page"),
        QCoreApplication::translate("main", "Ouvrir une page neuve de ce nom."),
        QCoreApplication::translate("main", "nom"));
    parser.addOption(newPage);
    parser.process(app);

    QList<QUrl> files;
    for (const QString &argument : parser.positionalArguments())
        files << QUrl::fromUserInput(argument, QDir::currentPath(), QUrl::AssumeLocalFile);

    QQmlApplicationEngine engine;
    QVariantMap properties { { QStringLiteral("initialFiles"), QVariant::fromValue(files) } };
    if (parser.isSet(newTable))
        properties.insert(QStringLiteral("newTable"), parser.value(newTable));
    if (parser.isSet(newPage))
        properties.insert(QStringLiteral("newPage"), parser.value(newPage));
    engine.setInitialProperties(properties);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiReader", "Main");
    return app.exec();
}
