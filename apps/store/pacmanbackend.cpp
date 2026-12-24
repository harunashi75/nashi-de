#include "pacmanbackend.h"

#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>

#include <memory>

using namespace Qt::StringLiterals;

namespace
{
// Une commande en lecture seule, en anglais pour qu'on puisse la lire
QProcess *start(QObject *parent, const QString &program, const QStringList &args,
                const QHash<QString, QString> &extra = {})
{
    auto *process = new QProcess(parent);
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert(u"LC_ALL"_s, u"C"_s);
    for (auto it = extra.cbegin(); it != extra.cend(); ++it)
        env.insert(it.key(), it.value());
    process->setProcessEnvironment(env);
    process->setProcessChannelMode(QProcess::SeparateChannels);
    QObject::connect(process, &QProcess::finished, process, &QObject::deleteLater);
    process->start(program, args);
    return process;
}
}

PacmanBackend::PacmanBackend(QObject *parent)
    : QObject(parent)
    , m_pacman(QStandardPaths::findExecutable(u"pacman"_s))
    , m_checkupdates(QStandardPaths::findExecutable(u"checkupdates"_s))
{
    const QString pkexec = QStandardPaths::findExecutable(u"pkexec"_s);
    if (!pkexec.isEmpty())
        m_privileged = {pkexec, QStringLiteral(NASHI_STORE_PACMAN)};
}

bool PacmanBackend::canChange() const
{
    return available() && m_privileged.size() >= 1
        && (m_privileged.size() < 2 || QFileInfo(m_privileged.at(1)).isExecutable());
}

void PacmanBackend::setPrograms(const QString &pacman, const QStringList &privileged, const QString &checkupdates)
{
    m_pacman = pacman;
    m_privileged = privileged;
    m_checkupdates = checkupdates;
}

void PacmanBackend::refresh()
{
    if (!available()) {
        emit refreshed();
        return;
    }
    QProcess *process = start(this, m_pacman, {u"-Qq"_s});
    connect(process, &QProcess::finished, this, [this, process] {
        QSet<QString> installed;
        for (const QByteArray &line : process->readAllStandardOutput().split('\n')) {
            if (!line.trimmed().isEmpty())
                installed.insert(QString::fromUtf8(line.trimmed()));
        }
        m_installed = std::move(installed);
        // Puis ceux qui ne viennent d'aucun dépôt
        QProcess *foreign = start(this, m_pacman, {u"-Qm"_s});
        connect(foreign, &QProcess::finished, this, [this, foreign] {
            QHash<QString, QString> found;
            for (const QByteArray &line : foreign->readAllStandardOutput().split('\n')) {
                const QStringList parts = QString::fromUtf8(line).simplified().split(u' ');
                if (parts.size() == 2 && m_installed.contains(parts.first()))
                    found.insert(parts.first(), parts.last());
            }
            m_foreign = std::move(found);
            emit refreshed();
        });
    });
}

void PacmanBackend::describe(const QStringList &packages)
{
    if (!available() || packages.isEmpty()) {
        emit described();
        return;
    }
    // Un paquet absent des dépôts fait échouer pacman -Si, sans empêcher
    // les autres d'être décrits
    QProcess *process = start(this, m_pacman, QStringList{u"-Si"_s, u"--"_s} + packages);
    connect(process, &QProcess::finished, this, [this, process] {
        QHash<QString, PacmanInfo> info;
        QString name;
        PacmanInfo current;
        const auto flush = [&] {
            if (!name.isEmpty() && !info.contains(name))
                info.insert(name, current);
            name.clear();
            current = {};
        };
        for (const QByteArray &raw : process->readAllStandardOutput().split('\n')) {
            const QString line = QString::fromUtf8(raw);
            if (line.trimmed().isEmpty()) {
                flush();
                continue;
            }
            const qsizetype colon = line.indexOf(u':');
            if (colon < 0 || line.startsWith(u' '))
                continue;
            const QString key = line.left(colon).trimmed();
            const QString value = line.mid(colon + 1).trimmed();
            if (key == "Repository"_L1)
                current.repo = value;
            else if (key == "Name"_L1)
                name = value;
            else if (key == "Version"_L1)
                current.version = value;
            else if (key == "Licenses"_L1)
                current.license = value;
            else if (key == "Installed Size"_L1)
                current.installedSize = StoreLogic::pacmanSize(value);
        }
        flush();
        m_info = std::move(info);
        emit described();
    });
}

void PacmanBackend::checkUpdates()
{
    if (m_checkupdates.isEmpty()) {
        emit updatesChecked();
        return;
    }
    // Sa copie des bases, gardée d'une fois sur l'autre : pacman y lit ensuite
    // les tailles
    const QString databases = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)
        + u"/nashi-store/checkup-db"_s;
    QDir().mkpath(databases);
    QProcess *process = start(this, m_checkupdates, {u"--nocolor"_s}, {{u"CHECKUPDATES_DB"_s, databases}});
    connect(process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            m_updatesKnown = false;
            emit updatesChecked();
        }
    });
    connect(process, &QProcess::finished, this, [this, process, databases](int code) {
        // 2 : rien à mettre à jour
        m_updatesKnown = code == 0 || code == 2;
        if (!m_updatesKnown) {
            emit updatesChecked();
            return;
        }
        m_systemPackages = StoreLogic::systemPackages(process->readAllStandardOutput());
        m_updates = int(m_systemPackages.size());
        if (m_systemPackages.isEmpty() || !available()) {
            emit updatesChecked();
            return;
        }
        QProcess *sizes = start(this, m_pacman,
            {u"-Sup"_s, u"--dbpath"_s, databases, u"--print-format"_s, u"%n %s"_s});
        connect(sizes, &QProcess::finished, this, [this, sizes] {
            QHash<QString, qint64> found;
            for (const QByteArray &line : sizes->readAllStandardOutput().split('\n')) {
                const QStringList parts = QString::fromUtf8(line).simplified().split(u' ');
                if (parts.size() == 2)
                    found.insert(parts.first(), parts.last().toLongLong());
            }
            for (StoreLogic::SystemPackage &package : m_systemPackages)
                package.size = found.value(package.name);
            emit updatesChecked();
        });
    });
}

int PacmanBackend::run(const QString &verb, const QStringList &packages)
{
    const int operation = ++m_next;
    m_queue.append({operation, verb, packages});
    if (!m_running)
        startNext();
    return operation;
}

void PacmanBackend::cancel(int operation)
{
    // pacman en root ne s'arrête pas d'ici : seulement ce qui attend
    for (qsizetype i = 0; i < m_queue.size(); ++i) {
        if (m_queue.at(i).operation == operation) {
            m_queue.removeAt(i);
            emit finished(operation, false, tr("Arrêté."));
            return;
        }
    }
}

void PacmanBackend::startNext()
{
    if (m_queue.isEmpty())
        return;
    const Job job = m_queue.takeFirst();
    const bool files = job.verb.startsWith("local"_L1);
    for (const QString &package : job.packages) {
        if (files ? StoreLogic::packageOfFile(package).isEmpty() : !StoreLogic::validPackageName(package)) {
            emit finished(job.operation, false, tr("Nom de paquet refusé : %1").arg(package));
            startNext();
            return;
        }
    }
    if (!canChange() || m_privileged.isEmpty()) {
        emit finished(job.operation, false, tr("pkexec manque : impossible d’installer depuis Arch."));
        startNext();
        return;
    }

    m_runningOperation = job.operation;
    auto state = std::make_shared<StoreLogic::PacmanProgress>();
    // L'assistant compte d'abord les paquets (pacman -Sp) pour la jauge
    if (job.verb == "install"_L1 || job.verb == "deps"_L1) {
        QProcess *count = start(this, m_pacman, QStringList{u"-Sp"_s, u"--print-format"_s, u"%n"_s, u"--"_s} + job.packages);
        connect(count, &QProcess::finished, this, [count, state] {
            int total = 0;
            for (const QByteArray &line : count->readAllStandardOutput().split('\n'))
                total += line.trimmed().isEmpty() ? 0 : 1;
            if (state->total == 0)
                state->total = total;
        });
    }

    m_running = new QProcess(this);
    m_running->setProcessChannelMode(QProcess::MergedChannels);
    const int operation = job.operation;
    connect(m_running, &QProcess::readyReadStandardOutput, this, [this, state, operation] {
        while (m_running->canReadLine()) {
            if (state->read(QString::fromUtf8(m_running->readLine())))
                emit progress(operation, state->fraction());
        }
    });
    connect(m_running, &QProcess::finished, this, [this, state, operation](int code, QProcess::ExitStatus status) {
        const QString rest = QString::fromUtf8(m_running->readAll());
        for (const QString &line : rest.split(u'\n'))
            state->read(line);
        m_running->deleteLater();
        m_running = nullptr;
        const bool ok = status == QProcess::NormalExit && code == 0;
        emit finished(operation, ok, ok ? QString() : StoreLogic::pacmanFailure(code, state->error));
        startNext();
    });
    connect(m_running, &QProcess::errorOccurred, this, [this, operation](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart || !m_running)
            return;
        m_running->deleteLater();
        m_running = nullptr;
        emit finished(operation, false, tr("Impossible de lancer pkexec."));
        startNext();
    });
    emit progress(operation, -1);
    const QStringList args = m_privileged.mid(1) + QStringList{job.verb} + job.packages;
    m_running->start(m_privileged.first(), args);
}
