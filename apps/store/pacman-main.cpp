// nashi-store-pacman : installe ou retire des paquets d'Arch pour le Store.
// Lancé en root par pkexec (org.nashi.store.pacman) :
//
//   nashi-store-pacman install <paquet>...
//   nashi-store-pacman remove <paquet>...
//
// Rien d'autre : pas d'option de pacman, pas de fichier, pas de mise à jour
// du système (elle se fait dans un terminal, où pacman peut poser ses
// questions). Les noms sont vérifiés avant d'appeler pacman.

#include "storelogic.h"

#include <QString>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <vector>

int main(int argc, char *argv[])
{
    if (argc < 3) {
        std::fprintf(stderr, "usage: nashi-store-pacman install|remove <package>...\n");
        return 2;
    }
    const bool install = std::strcmp(argv[1], "install") == 0;
    const bool remove = std::strcmp(argv[1], "remove") == 0;
    if (!install && !remove) {
        std::fprintf(stderr, "error: unknown action\n");
        return 2;
    }

    std::vector<const char *> args = {"pacman"};
    if (install)
        args.insert(args.end(), {"-S", "--needed"});
    else
        // Et ses dépendances que plus rien n'utilise
        args.insert(args.end(), {"-Rs"});
    args.insert(args.end(), {"--noconfirm", "--noprogressbar", "--"});
    for (int i = 2; i < argc; ++i) {
        if (!StoreLogic::validPackageName(QString::fromUtf8(argv[i]))) {
            std::fprintf(stderr, "error: invalid package name\n");
            return 2;
        }
        args.push_back(argv[i]);
    }
    args.push_back(nullptr);

    // Un environnement propre, en anglais pour que le Store lise la sortie
    clearenv();
    setenv("PATH", "/usr/bin", 1);
    setenv("LC_ALL", "C", 1);
    execv("/usr/bin/pacman", const_cast<char *const *>(args.data()));
    std::perror("pacman");
    return 1;
}
