// nashi-login-config : enregistre les réglages de l'écran de connexion.
// Lancé en root par Nashi Settings (pkexec), la demande sur l'entrée
// standard (voir loginconfig.h). Aucun argument.

#include "loginconfig.h"

#include <QCoreApplication>
#include <QFile>

#include <cstdio>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QFile input;
    if (!input.open(stdin, QIODevice::ReadOnly))
        return EXIT_FAILURE;
    // Une image en base64, et un peu de marge
    const QByteArray request = input.read(64 * 1024 * 1024);

    const QString error = LoginConfig::apply(request, LoginConfig::systemPaths());
    if (error.isEmpty())
        return EXIT_SUCCESS;
    std::fprintf(stderr, "%s\n", qPrintable(error));
    return EXIT_FAILURE;
}
