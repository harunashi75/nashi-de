#include "ptysession.h"

#include <QCoreApplication>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QTimer>

#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <pwd.h>
#include <pty.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>

namespace {
// La fermeture du maître envoie SIGHUP. Récolter le shell sans bloquer l'interface.
void reapChild(pid_t pid)
{
    const pid_t result = ::waitpid(pid, nullptr, WNOHANG);
    if (result == 0 || (result < 0 && errno == EINTR))
        QTimer::singleShot(50, QCoreApplication::instance(), [pid] { reapChild(pid); });
}
}

PtySession::PtySession(QObject *parent)
    : QObject(parent)
{
}

PtySession::~PtySession()
{
    if (m_fd >= 0)
        ::close(m_fd);
    if (m_pid > 0)
        reapChild(m_pid);
}

QString PtySession::resolveShell(const QString &preferredShell)
{
    const auto executable = [](const QString &path) {
        const QFileInfo file(path);
        return file.isAbsolute() && file.isFile() && file.isExecutable();
    };
    if (!preferredShell.isEmpty())
        return executable(preferredShell) ? preferredShell : QString();
    const QString envShell = qEnvironmentVariable("SHELL");
    if (executable(envShell))
        return envShell;
    const passwd *user = ::getpwuid(::getuid());
    const QString loginShell = user ? QFile::decodeName(user->pw_shell) : QString();
    return executable(loginShell) ? loginShell : QStandardPaths::findExecutable(QStringLiteral("bash"));
}

bool PtySession::start(const QString &directory, const QString &preferredShell)
{
    if (running())
        return false;
    const QString path = resolveShell(preferredShell);
    if (path.isEmpty())
        return false;
    m_shellName = QFileInfo(path).fileName();
    const QByteArray shell = QFile::encodeName(path);
    const QByteArray shellName = QFile::encodeName(m_shellName);
    QList<QByteArray> arguments {shellName};
    if (m_shellName == QStringLiteral("bash")) {
        // Garder le bashrc utilisateur et enregistrer les commandes dès le retour à l'invite.
        static constexpr char init[] = R"bash(
if [[ -r $HOME/.bashrc ]]; then
    . "$HOME/.bashrc"
fi
__nashi_history_append() {
    local status=$?
    if [[ -o history && -n ${HISTFILE-} ]]; then
        builtin history -a
    fi
    return "$status"
}
shopt -s histappend
if [[ $(declare -p PROMPT_COMMAND 2>/dev/null) != declare\ -*r*\ PROMPT_COMMAND=* ]]; then
    PROMPT_COMMAND=("${PROMPT_COMMAND[@]}" __nashi_history_append)
fi
)bash";
        if (m_bashRc.open()) {
            if (m_bashRc.write(init, sizeof init - 1) == sizeof init - 1 && m_bashRc.flush())
                arguments << QByteArray("--rcfile") << QFile::encodeName(m_bashRc.fileName());
            m_bashRc.close();
        }
    }
    arguments << QByteArray("-i");
    QList<char *> argv;
    for (QByteArray &argument : arguments)
        argv.append(argument.data());
    argv.append(nullptr);

    auto environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("SHELL"), path);
    environment.insert(QStringLiteral("TERM"), QStringLiteral("xterm-256color"));
    environment.insert(QStringLiteral("COLORTERM"), QStringLiteral("truecolor"));

    // Tout est préparé avant le fork : l'enfant n'appelle que chdir et execve.
    QList<QByteArray> env;
    for (const QString &key : environment.keys())
        env.append(QFile::encodeName(key + QLatin1Char('=') + environment.value(key)));
    QList<char *> envp;
    for (QByteArray &entry : env)
        envp.append(entry.data());
    envp.append(nullptr);

    const QByteArray cwd = QFile::encodeName(directory);
    const QByteArray home = QFile::encodeName(environment.value(QStringLiteral("HOME"), QStringLiteral("/")));

    termios attributes {};
    attributes.c_iflag = ICRNL | IUTF8;
    attributes.c_oflag = OPOST | ONLCR;
    attributes.c_lflag = ISIG | ICANON | IEXTEN | ECHO | ECHOE | ECHOK | ECHOCTL | ECHOKE;
    attributes.c_cflag = CS8 | CREAD | CLOCAL;
    cfsetispeed(&attributes, B38400);
    cfsetospeed(&attributes, B38400);
    attributes.c_cc[VINTR] = 3;
    attributes.c_cc[VQUIT] = 28;
    attributes.c_cc[VSUSP] = 26;
    attributes.c_cc[VEOF] = 4;
    attributes.c_cc[VERASE] = 127;
    attributes.c_cc[VKILL] = 21;
    attributes.c_cc[VWERASE] = 23;
    attributes.c_cc[VREPRINT] = 18;
    attributes.c_cc[VLNEXT] = 22;
    attributes.c_cc[VSTART] = 17;
    attributes.c_cc[VSTOP] = 19;
    attributes.c_cc[VMIN] = 1;

    winsize size {};
    size.ws_col = static_cast<unsigned short>(m_columns);
    size.ws_row = static_cast<unsigned short>(m_rows);

    char **const childArgv = argv.data();
    char **const childEnv = envp.data();
    int master = -1;
    const pid_t pid = forkpty(&master, nullptr, &attributes, &size);
    if (pid < 0)
        return false;
    if (pid == 0) {
        if (::chdir(cwd.constData()) != 0 && ::chdir(home.constData()) != 0)
            ::chdir("/");
        ::execve(shell.constData(), childArgv, childEnv);
        _exit(127);
    }

    m_fd = master;
    m_pid = pid;
    ::fcntl(m_fd, F_SETFL, ::fcntl(m_fd, F_GETFL) | O_NONBLOCK);
    ::fcntl(m_fd, F_SETFD, FD_CLOEXEC);
    m_notifier = new QSocketNotifier(m_fd, QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &PtySession::readable);
    m_writeNotifier = new QSocketNotifier(m_fd, QSocketNotifier::Write, this);
    m_writeNotifier->setEnabled(false);
    connect(m_writeNotifier, &QSocketNotifier::activated, this, &PtySession::flushWrites);
    return true;
}

void PtySession::readable()
{
    char buffer[65536];
    for (int reads = 0; reads < 16; ++reads) {
        const ssize_t count = ::read(m_fd, buffer, sizeof buffer);
        if (count > 0) {
            emit data(QByteArray(buffer, static_cast<qsizetype>(count)));
            continue;
        }
        if (count < 0 && errno == EINTR)
            continue;
        if (count < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
            return;
        reap();   // fin du shell (EIO) ou fermeture
        return;
    }
}

void PtySession::reap()
{
    m_notifier->setEnabled(false);
    m_writeNotifier->setEnabled(false);
    ::close(m_fd);
    m_fd = -1;
    m_pending.clear();
    reapChild(m_pid);
    m_pid = -1;
    emit finished();
}

int PtySession::foregroundProcess() const
{
    const pid_t foreground = m_fd >= 0 && running() ? tcgetpgrp(m_fd) : -1;
    return foreground > 0 && foreground != m_pid ? foreground : -1;
}

bool PtySession::hasJobs() const
{
    if (!running())
        return false;
    if (busy())
        return true;

    QDirIterator processes(QStringLiteral("/proc"), QDir::Dirs | QDir::NoDotAndDotDot);
    while (processes.hasNext()) {
        const QString path = processes.next();
        bool numeric = false;
        const int pid = processes.fileName().toInt(&numeric);
        if (!numeric || pid == m_pid)
            continue;

        QFile stat(path + QStringLiteral("/stat"));
        if (!stat.open(QIODevice::ReadOnly))
            continue;
        const QByteArray line = stat.readAll();
        const qsizetype end = line.lastIndexOf(')');
        if (end < 0)
            continue;
        // /proc/<pid>/stat : état, parent, groupe, session après le nom.
        const auto fields = line.mid(end + 2).split(' ');
        if (fields.size() >= 4 && fields[0] != "Z" && fields[3].toInt() == m_pid)
            return true;
    }
    return false;
}

bool PtySession::terminateForeground(int expectedGroup)
{
    return expectedGroup > 0 && foregroundProcess() == expectedGroup && ::kill(-expectedGroup, SIGTERM) == 0;
}

QString PtySession::currentDirectory() const
{
    if (m_pid <= 0)
        return {};
    return QFile::symLinkTarget(QStringLiteral("/proc/%1/cwd").arg(m_pid));
}

void PtySession::write(const QByteArray &bytes)
{
    if (m_fd < 0)
        return;
    m_pending.append(bytes);
    flushWrites();
}

void PtySession::flushWrites()
{
    qsizetype done = 0;
    while (done < m_pending.size()) {
        const ssize_t count = ::write(m_fd, m_pending.constData() + done, size_t(m_pending.size() - done));
        if (count > 0) {
            done += count;
            continue;
        }
        if (count < 0 && errno == EINTR)
            continue;
        if (count == 0 || errno == EAGAIN || errno == EWOULDBLOCK)
            break;
        // Le notifier de lecture récupérera la fin de session et la sortie restante.
        done = m_pending.size();
        break;
    }
    m_pending.remove(0, done);
    m_writeNotifier->setEnabled(!m_pending.isEmpty());
}

void PtySession::resize(int columns, int rows)
{
    m_columns = qBound(2, columns, 65535);
    m_rows = qBound(2, rows, 65535);
    if (m_fd < 0)
        return;
    winsize size {};
    size.ws_col = static_cast<unsigned short>(m_columns);
    size.ws_row = static_cast<unsigned short>(m_rows);
    ::ioctl(m_fd, TIOCSWINSZ, &size);
}
