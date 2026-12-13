#include "translations.h"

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
    app.setApplicationName(QStringLiteral("nashi-shot"));
    app.setApplicationDisplayName(QStringLiteral("Nashi Shot"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.Shot"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Shot.svg")));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    Nashi::loadTranslations(app, QStringLiteral("nashi-shot"));

    // Mêmes lettres que Spectacle
    QCommandLineParser parser;
    parser.setApplicationDescription(QCoreApplication::translate("main", "Capture d'écran Nashi"));
    parser.addHelpOption();
    const QCommandLineOption full({ "f", "fullscreen" }, QCoreApplication::translate("main", "Capturer tous les écrans."));
    const QCommandLineOption monitor({ "m", "current" }, QCoreApplication::translate("main", "Capturer l'écran actuel."));
    const QCommandLineOption active({ "a", "activewindow" }, QCoreApplication::translate("main", "Capturer la fenêtre active."));
    const QCommandLineOption pick({ "u", "window" }, QCoreApplication::translate("main", "Capturer une fenêtre désignée d'un clic."));
    const QCommandLineOption region({ "r", "region" }, QCoreApplication::translate("main", "Capturer une zone."));
    const QCommandLineOption background({ "b", "background" }, QCoreApplication::translate("main", "Enregistrer sans ouvrir la fenêtre."));
    const QCommandLineOption copy({ "c", "clipboard" }, QCoreApplication::translate("main", "Avec -b : copier au lieu d'enregistrer."));
    const QCommandLineOption keep({ "k", "keep" }, QCoreApplication::translate("main", "Avec -c : garder aussi l'image dans Images."));
    const QCommandLineOption quiet({ "n", "nonotify" }, QCoreApplication::translate("main", "Avec -b : sans notification."));
    const QCommandLineOption output({ "o", "output" }, QCoreApplication::translate("main", "Avec -b : fichier de sortie."), QCoreApplication::translate("main", "fichier"));
    const QCommandLineOption delay({ "d", "delay" }, QCoreApplication::translate("main", "Délai avant la capture, en millisecondes."), "ms");
    parser.addOptions({ full, monitor, active, pick, region, background, copy, keep, quiet, output, delay });
    parser.process(app);

    // Ordre du menu « Que capturer » ; -1 : ouvrir sans capturer
    const QList<QCommandLineOption> modes { full, monitor, active, pick, region };
    int startMode = -1;
    for (int index = 0; index < modes.size(); ++index) {
        if (parser.isSet(modes.at(index)))
            startMode = index;
    }
    const bool inBackground = parser.isSet(background);
    if (inBackground) {
        if (startMode < 0)
            startMode = 0;
        // Le programme quitte lui-même, une fois la capture traitée
        app.setQuitOnLastWindowClosed(false);
    }

    QQmlApplicationEngine engine;
    engine.setInitialProperties({
        { "startMode", startMode },
        { "startDelay", qBound(0, parser.value(delay).toInt(), 60000) },
        { "background", inBackground },
        { "backgroundCopy", parser.isSet(copy) },
        { "backgroundKeep", parser.isSet(keep) },
        { "backgroundNotify", !parser.isSet(quiet) },
        { "backgroundOutput", parser.isSet(output)
                ? QDir::current().absoluteFilePath(parser.value(output)) : QString() },
    });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiShot", "Main");
    return app.exec();
}
