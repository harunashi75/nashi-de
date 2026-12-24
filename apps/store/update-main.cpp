// nashi-store-update : met tout le système à jour pour le Store, sans
// terminal. Une seule action, aucune option.
//
//   pkexec nashi-store-update     lance le service nashi-update et rend la main
//
// La mise à jour tourne dans ce service du système (systemd-run) : ni un
// plantage du bureau ni une fermeture de session ne la coupent, et l'ordinateur
// ne se met pas en veille. Sa sortie est dans /run/nashi-update/log, que le
// Store lit ; les lignes « :nashi: » viennent d'ici.
//
// Le téléchargement se fait avec une copie des bases de pacman : l'arrêter ne
// change rien au système. L'installation, elle, ne s'arrête pas.

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <pty.h>
#include <string>
#include <sys/stat.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>
#include <vector>

namespace
{
const char *const runFolder = "/run/nashi-update";
const char *const databases = "/var/lib/nashi-update";

[[noreturn]] void fail(const char *message)
{
    std::fprintf(stderr, "error: %s\n", message);
    std::exit(2);
}

void say(const std::string &text)
{
    const std::string line = ":nashi: " + text + "\n";
    for (std::size_t done = 0; done < line.size();) {
        const ssize_t n = write(STDOUT_FILENO, line.data() + done, line.size() - done);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            return;
        done += std::size_t(n);
    }
}

// Un dossier de root que tout le monde peut lire
void rootFolder(const char *path)
{
    mkdir(path, 0755);
    struct stat info {};
    if (lstat(path, &info) != 0 || !S_ISDIR(info.st_mode) || info.st_uid != 0 || (info.st_mode & 022))
        fail("bad folder");
}

unsigned long userId(const char *text)
{
    if (!text || !*text)
        fail("missing user");
    char *end = nullptr;
    errno = 0;
    const unsigned long uid = std::strtoul(text, &end, 10);
    if (errno != 0 || *end != '\0')
        fail("bad user");
    return uid;
}

[[noreturn]] void execute(std::vector<std::string> args)
{
    std::vector<char *> argp;
    for (std::string &arg : args)
        argp.push_back(arg.data());
    argp.push_back(nullptr);
    execv(argp.front(), argp.data());
    std::perror(argp.front());
    _exit(127);
}

// Lancé par pkexec : confie la mise à jour à systemd
[[noreturn]] void start()
{
    const unsigned long uid = userId(std::getenv("PKEXEC_UID"));
    rootFolder(runFolder);
    char self[PATH_MAX];
    const ssize_t length = readlink("/proc/self/exe", self, sizeof self - 1);
    if (length <= 0)
        fail("cannot find itself");
    self[length] = '\0';
    clearenv();
    setenv("PATH", "/usr/bin", 1);
    // Un seul service de ce nom : une seconde mise à jour est refusée.
    // SIGCONT et le long délai : un arrêt de l'ordinateur attend pacman
    execute({"/usr/bin/systemd-run", "--unit=nashi-update", "--collect", "--quiet",
             "--description=Nashi OS update",
             "--property=Type=exec", "--property=StandardInput=null",
             "--property=StandardOutput=truncate:" + std::string(runFolder) + "/log",
             "--property=StandardError=inherit",
             "--property=KillSignal=SIGCONT", "--property=TimeoutStopSec=15min",
             "--", "/usr/bin/systemd-inhibit", "--what=sleep:shutdown:idle:handle-lid-switch",
             "--who=Nashi OS", "--why=Updating the system", "--mode=block",
             self, "run", std::to_string(uid)});
}

bool exists(const std::string &path)
{
    struct stat info {};
    return !path.empty() && lstat(path.c_str(), &info) == 0;
}

// pacman, dans un terminal factice : il écrit alors ligne par ligne. Sa sortie
// est recopiée. Avec stopFile, il s'arrête dès que ce fichier existe (et
// stopped devient vrai).
int pacman(const std::vector<std::string> &options, const std::string &stopFile = {}, bool *stopped = nullptr)
{
    std::vector<std::string> args = {"/usr/bin/pacman"};
    args.insert(args.end(), options.begin(), options.end());
    args.insert(args.end(), {"--noconfirm", "--noprogressbar", "--color", "never"});

    winsize size {};
    size.ws_row = 50;
    size.ws_col = 400;
    int terminal = -1;
    const pid_t child = forkpty(&terminal, nullptr, nullptr, &size);
    if (child < 0) {
        std::perror("forkpty");
        return 1;
    }
    if (child == 0)
        execute(args);

    char buffer[4096];
    for (;;) {
        pollfd wait {terminal, POLLIN, 0};
        const int ready = poll(&wait, 1, 250);
        if (stopped && !*stopped && exists(stopFile)) {
            *stopped = true;
            kill(child, SIGINT);
        }
        if (ready < 0 && errno != EINTR)
            break;
        if (ready <= 0)
            continue;
        const ssize_t n = read(terminal, buffer, sizeof buffer);
        if (n < 0 && errno == EINTR)
            continue;
        // EIO : pacman a fini
        if (n <= 0)
            break;
        for (ssize_t done = 0; done < n;) {
            const ssize_t w = write(STDOUT_FILENO, buffer + done, std::size_t(n - done));
            if (w < 0 && errno == EINTR)
                continue;
            // Plus de place pour le journal : pacman, lui, continue
            if (w <= 0)
                break;
            done += w;
        }
    }
    int status = 0;
    while (waitpid(child, &status, 0) < 0 && errno == EINTR) {
    }
    close(terminal);
    return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
}

int run(unsigned long uid)
{
    clearenv();
    setenv("PATH", "/usr/bin", 1);
    setenv("HOME", "/root", 1);
    setenv("TERM", "dumb", 1);
    // En anglais, pour que le Store lise la sortie
    setenv("LC_ALL", "C", 1);

    // Une copie des bases, avec la vraie liste des paquets installés
    rootFolder(databases);
    const std::string local = std::string(databases) + "/local";
    if (!exists(local) && symlink("/var/lib/pacman/local", local.c_str()) != 0)
        fail("cannot prepare databases");
    // Laissé par une coupure de courant : ce service est seul à s'en servir
    unlink((std::string(databases) + "/db.lck").c_str());

    // Le dossier de la personne qui a demandé : elle seule peut arrêter
    const std::string stopFile = "/run/user/" + std::to_string(uid) + "/nashi-update-stop";
    bool stopped = false;
    say("download");
    // Un échec ici n'arrête rien : pacman redira ensuite ce qui ne va pas
    pacman({"-Syuw", "--dbpath", databases, "--logfile", "/dev/null"}, stopFile, &stopped);
    if (stopped || exists(stopFile)) {
        say("stopped");
        return 0;
    }

    say("install");
    // Les clés d'Arch d'abord : trop vieilles, elles refuseraient les paquets
    int code = pacman({"-Sy", "--needed", "archlinux-keyring"});
    if (code == 0) {
        say("system");
        code = pacman({"-Su"});
    }
    say("done " + std::to_string(code));
    return code;
}
}

int main(int argc, char *argv[])
{
    umask(022);
    if (geteuid() != 0)
        fail("must be root");
    if (argc == 1)
        start();
    // Seulement depuis le service lancé par start()
    if (argc == 3 && std::strcmp(argv[1], "run") == 0 && std::getenv("INVOCATION_ID") && !std::getenv("PKEXEC_UID"))
        return run(userId(argv[2]));
    std::fprintf(stderr, "usage: nashi-store-update\n");
    return 2;
}
