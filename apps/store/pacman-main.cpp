// nashi-store-pacman : installe ou retire des paquets d'Arch pour le Store.
// Lancé en root par pkexec (org.nashi.store.pacman) :
//
//   nashi-store-pacman install <paquet>...      depuis les dépôts
//   nashi-store-pacman deps <paquet>...         depuis les dépôts, comme dépendances
//   nashi-store-pacman remove <paquet>...
//   nashi-store-pacman local <fichier>...       construits depuis l'AUR
//   nashi-store-pacman local-deps <fichier>...  idem, comme dépendances
//
// Rien d'autre : pas d'option de pacman, pas de mise à jour du système (elle
// se fait dans un terminal, où pacman peut poser ses questions). Les noms
// sont vérifiés avant d'appeler pacman. Un fichier construit doit être un
// paquet, dans ~/.cache/nashi-store/aur de la personne qui a lancé pkexec et
// à elle : il est copié (par son descripteur ouvert, pour qu'on ne puisse pas
// le remplacer entre la vérification et pacman) dans un dossier de root.

#include "storelogic.h"

#include <QString>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <limits.h>
#include <pwd.h>
#include <string>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

namespace
{
const char *const copies = "/var/cache/nashi-store";

[[noreturn]] void fail(const char *message)
{
    std::fprintf(stderr, "error: %s\n", message);
    std::exit(2);
}

// Le dossier où le Store construit les paquets de l'AUR, pour celui qui a
// demandé
std::string buildFolder()
{
    const char *uidText = std::getenv("PKEXEC_UID");
    if (!uidText || !*uidText)
        fail("PKEXEC_UID is missing");
    char *end = nullptr;
    const unsigned long uid = std::strtoul(uidText, &end, 10);
    if (*end != '\0')
        fail("bad PKEXEC_UID");
    const passwd *user = getpwuid(uid_t(uid));
    if (!user || !user->pw_dir)
        fail("unknown user");
    char resolved[PATH_MAX];
    const std::string folder = std::string(user->pw_dir) + "/.cache/nashi-store/aur";
    if (!realpath(folder.c_str(), resolved))
        fail("no build folder");
    return std::string(resolved) + "/";
}

uid_t requester()
{
    return uid_t(std::strtoul(std::getenv("PKEXEC_UID"), nullptr, 10));
}

// Vérifie un paquet construit et le copie chez root ; rend le chemin de la copie
std::string adopt(const char *path, const std::string &folder)
{
    if (StoreLogic::packageOfFile(QString::fromUtf8(path)).isEmpty())
        fail("not a package file");
    char resolved[PATH_MAX];
    if (!realpath(path, resolved) || std::strncmp(resolved, folder.c_str(), folder.size()) != 0)
        fail("package outside the build folder");
    const int in = open(resolved, O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
    if (in < 0)
        fail("cannot open package");
    struct stat info {};
    if (fstat(in, &info) != 0 || !S_ISREG(info.st_mode) || info.st_uid != requester())
        fail("package is not a file of the requester");

    mkdir(copies, 0700);
    struct stat dir {};
    if (lstat(copies, &dir) != 0 || !S_ISDIR(dir.st_mode) || dir.st_uid != 0)
        fail("bad copy folder");
    const char *name = std::strrchr(resolved, '/') + 1;
    const std::string target = std::string(copies) + "/" + name;
    unlink(target.c_str());
    const int out = open(target.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (out < 0)
        fail("cannot copy package");
    char buffer[1 << 16];
    for (;;) {
        const ssize_t n = read(in, buffer, sizeof buffer);
        if (n == 0)
            break;
        if (n < 0) {
            if (errno == EINTR)
                continue;
            fail("cannot read package");
        }
        for (ssize_t done = 0; done < n;) {
            const ssize_t w = write(out, buffer + done, size_t(n - done));
            if (w < 0) {
                if (errno == EINTR)
                    continue;
                fail("cannot copy package");
            }
            done += w;
        }
    }
    close(in);
    if (close(out) != 0)
        fail("cannot copy package");
    return target;
}
}

int main(int argc, char *argv[])
{
    if (argc < 3) {
        std::fprintf(stderr, "usage: nashi-store-pacman install|deps|remove|local|local-deps <package>...\n");
        return 2;
    }
    const std::string verb = argv[1];
    const bool files = verb == "local" || verb == "local-deps";
    std::vector<std::string> args = {"pacman"};
    if (verb == "install")
        args.insert(args.end(), {"-S", "--needed"});
    else if (verb == "deps")
        args.insert(args.end(), {"-S", "--needed", "--asdeps"});
    else if (verb == "remove")
        // Et ses dépendances que plus rien n'utilise
        args.insert(args.end(), {"-Rs"});
    else if (verb == "local")
        args.insert(args.end(), {"-U"});
    else if (verb == "local-deps")
        args.insert(args.end(), {"-U", "--asdeps"});
    else
        fail("unknown action");
    args.insert(args.end(), {"--noconfirm", "--noprogressbar", "--"});

    std::vector<std::string> adopted;
    const std::string folder = files ? buildFolder() : std::string();
    for (int i = 2; i < argc; ++i) {
        if (files) {
            adopted.push_back(adopt(argv[i], folder));
            args.push_back(adopted.back());
        } else {
            if (!StoreLogic::validPackageName(QString::fromUtf8(argv[i])))
                fail("invalid package name");
            args.push_back(argv[i]);
        }
    }

    // Un environnement propre, en anglais pour que le Store lise la sortie
    clearenv();
    setenv("PATH", "/usr/bin", 1);
    setenv("LC_ALL", "C", 1);

    std::vector<char *> argp;
    for (std::string &arg : args)
        argp.push_back(arg.data());
    argp.push_back(nullptr);
    if (adopted.empty()) {
        execv("/usr/bin/pacman", argp.data());
        std::perror("pacman");
        return 1;
    }

    // Les copies s'effacent après pacman
    std::fflush(nullptr);
    const pid_t child = fork();
    if (child < 0) {
        std::perror("fork");
        return 1;
    }
    if (child == 0) {
        execv("/usr/bin/pacman", argp.data());
        std::perror("pacman");
        _exit(1);
    }
    int status = 0;
    while (waitpid(child, &status, 0) < 0 && errno == EINTR) {
    }
    for (const std::string &copy : adopted)
        unlink(copy.c_str());
    return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
}
