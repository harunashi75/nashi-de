#include "udisksclient.h"
#include "usbsession.h"

#include <QCommandLineParser>
#include <QDir>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("nashi-usb"));
    app.setApplicationDisplayName(QStringLiteral("Clé USB"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.Usb"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Usb.svg")));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Écrit une image ISO sur une clé USB, ou formate une clé"));
    parser.addHelpOption();
    parser.addPositionalArgument(QStringLiteral("image"), QStringLiteral("Image à écrire."),
                                 QStringLiteral("[image]"));
    parser.process(app);

    UDisksClient client;
    UsbSession session(&client);
    if (!parser.positionalArguments().isEmpty())
        session.chooseImage(QDir::current().absoluteFilePath(parser.positionalArguments().first()));

    QQmlApplicationEngine engine;
    engine.setInitialProperties({
        { QStringLiteral("client"), QVariant::fromValue(&client) },
        { QStringLiteral("session"), QVariant::fromValue(&session) },
    });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiUsb", "Main");
    return app.exec();
}
