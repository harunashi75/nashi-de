#include "terminalwindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QIcon>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("nashi-terminal"));
    app.setApplicationDisplayName(QStringLiteral("Nashi Terminal"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.Terminal"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Terminal.svg")));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Terminal de Nashi"));
    parser.addHelpOption();
    const QCommandLineOption workdir(QStringLiteral("workdir"),
        QStringLiteral("Dossier de démarrage de la session."), QStringLiteral("dossier"));
    parser.addOption(workdir);
    // Commande tapée dans le shell à l'ouverture (mises à jour de Réglages) ;
    // le shell reste ouvert ensuite, pour lire le résultat
    const QCommandLineOption command({ QStringLiteral("e"), QStringLiteral("command") },
        QStringLiteral("Commande lancée dans le shell à l’ouverture."), QStringLiteral("commande"));
    parser.addOption(command);
    parser.process(app);

    QString directory = QDir::homePath();
    QString error;
    if (parser.isSet(workdir)) {
        const QFileInfo requested(parser.value(workdir));
        if (requested.isDir() && requested.isExecutable()) {
            directory = requested.absoluteFilePath();
        } else {
            error = QStringLiteral("Impossible d’ouvrir le dossier « %1 ».").arg(parser.value(workdir));
        }
    }

    TerminalWindow window(directory, error, parser.value(command));
    window.show();
    return app.exec();
}
