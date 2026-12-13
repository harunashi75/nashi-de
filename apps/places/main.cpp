#include "archivesession.h"
#include "fileactions.h"
#include "filelocation.h"
#include "placewords.h"
#include "translations.h"
#include "udisksclient.h"
#include "usbsession.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDir>
#include <QFileInfo>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QUrl>
#include <QtQml/qqml.h>

#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

// Lieux (design/calme/apps.html) : tes dossiers, tes archives, tes clés et
// tes disques, tous des lieux. Remplace Fichiers, Archives, Disques et Clé
// USB ; « --automount » garde le rôle discret de Fichiers dans la session.
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("nashi-places"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.Places"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Places.svg")));
    QIcon::setThemeName(QStringLiteral("Nashi"));
    QIcon::setFallbackThemeName(QStringLiteral("breeze"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    Nashi::loadTranslations(app, QStringLiteral("nashi-places"));
    app.setApplicationDisplayName(QCoreApplication::translate("main", "Lieux"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QCoreApplication::translate("main", "Lieux de Nashi : dossiers, archives, clés et disques"));
    parser.addHelpOption();
    parser.addOption({QStringLiteral("automount"), QCoreApplication::translate("main", "Surveiller les volumes amovibles pour la session.")});
    parser.addOption({{QStringLiteral("c"), QStringLiteral("compress")},
                      QCoreApplication::translate("main", "Compresse les fichiers donnés, à côté d’eux.")});
    parser.addOption({{QStringLiteral("x"), QStringLiteral("extract-here")},
                      QCoreApplication::translate("main", "Extrait l’archive donnée à côté d’elle.")});
    parser.addPositionalArgument(QCoreApplication::translate("main", "lieu"),
        QCoreApplication::translate("main", "Dossier, archive, image disque ou adresse SMB/SFTP à ouvrir."),
        QCoreApplication::translate("main", "[lieu…]"));
    parser.process(app);

    if (parser.isSet(QStringLiteral("automount"))) {
        if (!QDBusConnection::sessionBus().registerService(QStringLiteral("org.nashi.Places.Automount")))
            return EXIT_FAILURE;
        FileActions actions;
        app.setQuitOnLastWindowClosed(false);
        actions.startAutoMountMonitor();
        return app.exec();
    }

    QList<QUrl> things;
    for (const QString &argument : parser.positionalArguments())
        things << QUrl::fromUserInput(argument, QDir::currentPath(), QUrl::AssumeLocalFile);

    // Ce qui s'ouvre : un dossier, ou le dossier d'une archive (on y entre)
    // ou d'une image disque (« grave une image » l'attend)
    QUrl location = QUrl::fromLocalFile(QDir::homePath());
    QString enter;
    QString error;
    const bool job = parser.isSet(QStringLiteral("compress")) || parser.isSet(QStringLiteral("extract-here"));
    if (!things.isEmpty()) {
        const QUrl url = things.first();
        const QFileInfo info(url.toLocalFile());
        if (isNetworkLocation(url)) {
            location = url;
        } else if (isFileLocation(url) && info.isDir() && info.isReadable() && info.isExecutable()) {
            location = QUrl::fromLocalFile(info.absoluteFilePath());
        } else if (isFileLocation(url) && info.isFile()) {
            location = QUrl::fromLocalFile(info.absolutePath());
            if (!job)
                enter = info.absoluteFilePath();
        } else {
            error = QCoreApplication::translate("main", "Impossible d’ouvrir « %1 ».").arg(url.toDisplayString(QUrl::RemovePassword));
        }
    }

    qmlRegisterType<ArchiveSession>("NashiArchive", 1, 0, "ArchiveSession");
    UDisksClient disks;
    UsbSession usb(&disks);

    QQmlApplicationEngine engine;
    engine.setInitialProperties({
        { QStringLiteral("initialFolder"), location },
        { QStringLiteral("initialThing"), enter },
        { QStringLiteral("initialError"), error },
        { QStringLiteral("initialJob"), parser.isSet(QStringLiteral("compress")) ? QStringLiteral("compress")
                                        : parser.isSet(QStringLiteral("extract-here")) ? QStringLiteral("extract")
                                        : QString() },
        { QStringLiteral("initialJobFiles"), QVariant::fromValue(job ? things : QList<QUrl>()) },
        { QStringLiteral("disks"), QVariant::fromValue(&disks) },
        { QStringLiteral("usb"), QVariant::fromValue(&usb) },
    });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiPlaces", "Main");
    return app.exec();
}
