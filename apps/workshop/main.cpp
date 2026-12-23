#include "translations.h"

#include <QCommandLineParser>
#include <QDir>
#include <QGuiApplication>
#include <QIcon>
#include <QMimeDatabase>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QUrl>

#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

// L'Atelier (Calme, design/calme/atelier.html) : créer. Une page ou un
// tableau, chacun dans sa surface ; le Lecteur consulte, Lieux retrouve.
int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("nashi-workshop"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.Workshop"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Workshop.svg")));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    Nashi::loadTranslations(app, QStringLiteral("nashi-workshop"));
    app.setApplicationDisplayName(QCoreApplication::translate("main", "Atelier"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QCoreApplication::translate("main", "Atelier de Nashi : pages et tableaux"));
    parser.addHelpOption();
    parser.addPositionalArgument(QStringLiteral("fichiers"),
        QCoreApplication::translate("main", "Les pages (.odt) et tableaux (.ods) à ouvrir."),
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

    // Ce qui n'est ni une page ni un tableau ne s'ouvre pas ici
    QList<QUrl> pages, tables;
    const QMimeDatabase mimes;
    for (const QString &argument : parser.positionalArguments()) {
        const QUrl url = QUrl::fromUserInput(argument, QDir::currentPath(), QUrl::AssumeLocalFile);
        const QMimeType type = mimes.mimeTypeForUrl(url);
        if (type.inherits(QStringLiteral("application/vnd.oasis.opendocument.text")))
            pages << url;
        else if (type.inherits(QStringLiteral("application/vnd.oasis.opendocument.spreadsheet")))
            tables << url;
        else
            qWarning("nashi-workshop : ni une page ni un tableau : %s", qPrintable(argument));
    }
    if (!parser.positionalArguments().isEmpty() && pages.isEmpty() && tables.isEmpty())
        return EXIT_FAILURE;

    QQmlApplicationEngine engine;
    QVariantMap properties {
        { QStringLiteral("initialPages"), QVariant::fromValue(pages) },
        { QStringLiteral("initialTables"), QVariant::fromValue(tables) },
    };
    if (parser.isSet(newTable))
        properties.insert(QStringLiteral("newTable"), parser.value(newTable));
    if (parser.isSet(newPage))
        properties.insert(QStringLiteral("newPage"), parser.value(newPage));
    engine.setInitialProperties(properties);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiWorkshop", "Main");
    return app.exec();
}
