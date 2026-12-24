#include "systemupdater.h"

#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

SystemUpdater::SystemUpdater(QObject *parent)
    : QObject(parent)
    , m_programs {
          {QStandardPaths::findExecutable(u"pkexec"_s), QStringLiteral(NASHI_STORE_UPDATE)},
          {QStandardPaths::findExecutable(u"systemctl"_s), u"is-active"_s, u"--quiet"_s, u"nashi-update.service"_s},
          u"/run/nashi-update/log"_s,
          QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation) + u"/nashi-update-stop"_s,
      }
{
    m_poll.setInterval(300);
    connect(&m_poll, &QTimer::timeout, this, &SystemUpdater::read);
}

bool SystemUpdater::available() const
{
    for (const QString &program : m_programs.start) {
        // pkexec introuvable, ou l'assistant pas installé
        if (program.isEmpty() || (program.startsWith(u'/') && !QFileInfo(program).isExecutable()))
            return false;
    }
    return !m_programs.start.isEmpty();
}

bool SystemUpdater::stoppable() const
{
    return m_following && !m_stopping && m_progress.phase == StoreLogic::UpdateProgress::Download;
}

bool SystemUpdater::start()
{
    if (running() || !available())
        return false;
    QFile::remove(m_programs.stop);
    m_progress = {};
    m_asking = true;
    auto *process = new QProcess(this);
    connect(process, &QProcess::finished, this, [this, process](int code, QProcess::ExitStatus status) {
        process->deleteLater();
        m_asking = false;
        if (status == QProcess::NormalExit && code == 0)
            follow();
        // pkexec : fenêtre fermée (126), mot de passe refusé (127)
        else if (code == 126 || code == 127)
            end(false, true, {});
        else
            end(false, false, tr("La mise à jour n’a pas pu démarrer. Une autre est peut-être en cours."));
    });
    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        process->deleteLater();
        m_asking = false;
        end(false, false, tr("Impossible de lancer pkexec."));
    });
    process->start(m_programs.start.first(), m_programs.start.mid(1));
    emit changed();
    return true;
}

void SystemUpdater::stop()
{
    if (!stoppable())
        return;
    QFile file(m_programs.stop);
    if (!file.open(QIODevice::WriteOnly))
        return;
    m_stopping = true;
    emit changed();
}

void SystemUpdater::resume()
{
    if (running() || m_programs.active.isEmpty() || !QFileInfo::exists(m_programs.log))
        return;
    auto *process = new QProcess(this);
    connect(process, &QProcess::finished, this, [this, process](int code, QProcess::ExitStatus status) {
        process->deleteLater();
        if (status == QProcess::NormalExit && code == 0 && !running())
            follow();
    });
    connect(process, &QProcess::errorOccurred, process, &QObject::deleteLater);
    process->start(m_programs.active.first(), m_programs.active.mid(1));
}

void SystemUpdater::follow()
{
    m_progress = {};
    m_offset = 0;
    m_partial.clear();
    m_quiet = 0;
    m_stopping = false;
    m_following = true;
    m_poll.start();
    emit changed();
}

void SystemUpdater::read()
{
    QFile file(m_programs.log);
    if (!file.open(QIODevice::ReadOnly) || !file.seek(m_offset))
        return askAlive();
    const QByteArray data = file.readAll();
    if (data.isEmpty())
        return askAlive();
    m_quiet = 0;
    m_offset += data.size();
    m_partial += data;
    bool news = false;
    for (qsizetype at = m_partial.indexOf('\n'); at >= 0; at = m_partial.indexOf('\n')) {
        news = m_progress.read(QString::fromUtf8(m_partial.left(at))) || news;
        m_partial.remove(0, at + 1);
    }
    using Progress = StoreLogic::UpdateProgress;
    if (m_progress.phase == Progress::Stopped)
        return end(false, true, {});
    if (m_progress.phase == Progress::Done)
        return end(m_progress.exitCode == 0, false,
                   m_progress.exitCode == 0 ? QString() : StoreLogic::updateFailure(m_progress));
    if (news)
        emit changed();
}

// Plus rien dans le journal : le service tourne-t-il encore ? Sinon, il a été
// tué, et la fin ne viendra pas
void SystemUpdater::askAlive()
{
    if (++m_quiet < 10 || m_checkingAlive || m_programs.active.isEmpty())
        return;
    m_quiet = 0;
    m_checkingAlive = true;
    auto *process = new QProcess(this);
    const qint64 seen = m_offset;
    connect(process, &QProcess::finished, this, [this, process, seen](int code) {
        process->deleteLater();
        m_checkingAlive = false;
        // La fin a pu s'écrire entre-temps
        if (code == 0 || !m_following || QFileInfo(m_programs.log).size() > seen)
            return;
        end(false, false, tr("La mise à jour s’est arrêtée avant la fin. Relance-la : elle reprendra où elle en était."));
    });
    connect(process, &QProcess::errorOccurred, this, [this, process] {
        process->deleteLater();
        m_checkingAlive = false;
    });
    process->start(m_programs.active.first(), m_programs.active.mid(1));
}

void SystemUpdater::end(bool ok, bool cancelled, const QString &error)
{
    m_poll.stop();
    m_following = false;
    m_stopping = false;
    QFile::remove(m_programs.stop);
    emit changed();
    emit finished(ok, cancelled, error);
}
