#include "updatewatcher.h"

#include <QRegularExpression>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

UpdateWatcher::UpdateWatcher(QObject *parent, const QString &program)
    : QObject(parent)
    , m_program(program.isEmpty() ? QStandardPaths::findExecutable(u"checkupdates"_s) : program)
{
    connect(&m_timer, &QTimer::timeout, this, &UpdateWatcher::check);
    connect(&m_process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        const int count = status == QProcess::NormalExit ? countFrom(code, m_process.readAllStandardOutput()) : -1;
        // En cas d'échec (réseau absent), le dernier chiffre connu reste affiché
        if (count < 0 || count == m_count)
            return;
        m_count = count;
        emit countChanged();
    });
}

void UpdateWatcher::start(int delay, int interval)
{
    if (m_program.isEmpty())
        return;
    m_timer.setInterval(interval);
    QTimer::singleShot(delay, this, [this] {
        check();
        m_timer.start();
    });
}

void UpdateWatcher::check()
{
    if (m_program.isEmpty() || m_process.state() != QProcess::NotRunning)
        return;
    m_process.start(m_program, { u"--nocolor"_s });
}

int UpdateWatcher::countPackages(const QByteArray &output)
{
    static const QRegularExpression line(u"^\\S+\\s+\\S+\\s+->\\s+\\S+$"_s);
    int count = 0;
    for (const QByteArray &raw : output.split('\n')) {
        if (line.match(QString::fromUtf8(raw).trimmed()).hasMatch())
            ++count;
    }
    return count;
}

int UpdateWatcher::countFrom(int exitCode, const QByteArray &output)
{
    if (exitCode == 2)
        return 0;
    if (exitCode != 0)
        return -1;
    const int count = countPackages(output);
    // Une sortie qu'on ne comprend pas n'est pas « rien à faire »
    return count == 0 && !output.trimmed().isEmpty() ? -1 : count;
}
