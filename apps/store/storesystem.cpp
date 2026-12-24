#include "store.h"

// La mise à jour du système : ce que la surface en montre, et ses suites

#include "pacmanbackend.h"
#include "services/systemupdate.h"
#include "storelogic.h"
#include "systemupdater.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QStandardPaths>

#include <algorithm>

using namespace Qt::StringLiterals;
using StoreLogic::SystemPackage;
using StoreLogic::UpdateProgress;

namespace
{
QString nashiTerminal()
{
    const QString here = QCoreApplication::applicationDirPath();
    const QString found = QStandardPaths::findExecutable(u"nashi-terminal"_s, {here, here + u"/../terminal"_s});
    return found.isEmpty() ? QStandardPaths::findExecutable(u"nashi-terminal"_s) : found;
}
}

void Store::setUpdater(SystemUpdater *updater)
{
    m_updater = updater;
    connect(updater, &SystemUpdater::changed, this, &Store::bump);
    connect(updater, &SystemUpdater::finished, this, &Store::systemFinished);
}

bool Store::busy() const
{
    return !m_operations.isEmpty() || (m_updater && m_updater->running());
}

bool Store::updatesKnown() const
{
    return m_checking == 0 && (!m_pacman || m_pacman->updatesKnown());
}

int Store::totalUpdates() const
{
    return updateCount() + std::max(0, systemUpdates());
}

bool Store::kernelUpdate() const
{
    if (!m_pacman)
        return false;
    const QList<SystemPackage> &packages = m_pacman->systemPackages();
    return std::any_of(packages.cbegin(), packages.cend(), [](const SystemPackage &package) {
        return StoreLogic::packageGroup(package.name) == "kernel"_L1;
    });
}

QString Store::updateSize() const
{
    // Seulement le système : Flathub ne dit que la taille entière
    qint64 size = 0;
    if (m_pacman) {
        for (const SystemPackage &package : m_pacman->systemPackages())
            size += package.size;
    }
    return StoreLogic::sizeText(size);
}

QVariantMap Store::systemUpdate() const
{
    if (!m_updater || !m_updater->running())
        return {{u"state"_s, QString()}};
    const UpdateProgress &progress = m_updater->progress();
    const bool installing = progress.phase == UpdateProgress::Install;
    const int done = installing ? int(progress.started.size()) : progress.downloaded;
    return {
        {u"state"_s, m_updater->asking() ? u"asking"_s
            : !installing ? u"download"_s
            : progress.finishing ? u"finishing"_s : u"install"_s},
        {u"done"_s, done},
        {u"total"_s, progress.total},
        {u"fraction"_s, progress.total > 0 ? double(done) / progress.total : -1.0},
        {u"size"_s, StoreLogic::sizeText(progress.downloadSize)},
        {u"stoppable"_s, m_updater->stoppable()},
        {u"stopping"_s, m_updater->stopping()},
    };
}

QVariantList Store::systemRows() const
{
    if (!m_pacman)
        return {};
    const bool running = m_updater && m_updater->running() && !m_updater->asking();
    const UpdateProgress progress = running ? m_updater->progress() : UpdateProgress {};
    QVariantList rows;
    for (const QString &group : {u"nashi"_s, u"kernel"_s, u"other"_s}) {
        QList<SystemPackage> packages;
        for (const SystemPackage &package : m_pacman->systemPackages()) {
            if (StoreLogic::packageGroup(package.name) == group)
                packages.append(package);
        }
        if (packages.isEmpty())
            continue;
        QStringList names;
        qint64 size = 0;
        int begun = 0;
        int done = 0;
        for (const SystemPackage &package : std::as_const(packages)) {
            names.append(package.name);
            size += package.size;
            begun += progress.started.contains(package.name) ? 1 : 0;
            done += progress.finished(package.name) ? 1 : 0;
        }
        const SystemPackage &first = packages.first();
        const bool finished = running && done == packages.size();
        const bool current = running && !finished && begun > 0;
        rows.append(QVariantMap {
            {u"id"_s, group},
            {u"name"_s, group == "nashi"_L1 ? u"Nashi OS"_s
                : group == "kernel"_L1 ? tr("Noyau Linux") : tr("%n autre(s) paquet(s)", "", int(packages.size()))},
            {u"kind"_s, group == "other"_L1 ? tr("d’Arch") : first.from + u" → "_s + first.to},
            {u"info"_s, finished ? tr("à jour") : current ? tr("installation") : running ? QString() : StoreLogic::sizeText(size)},
            {u"names"_s, names},
            {u"busy"_s, current},
            {u"done"_s, finished},
            {u"progress"_s, double(done) / packages.size()},
        });
    }
    return rows;
}

bool Store::updateSystem()
{
    // Une installation du Store tient déjà pacman
    if (!m_updater || busy() || !m_updater->available())
        return false;
    m_outcome.clear();
    m_everything = false;
    return m_updater->start();
}

bool Store::updateEverything()
{
    if (busy())
        return false;
    if (systemUpdates() <= 0) {
        m_outcome.clear();
        return updateAll() > 0;
    }
    if (!updateSystem())
        return false;
    m_everything = true;
    return true;
}

void Store::stopSystemUpdate()
{
    if (m_updater)
        m_updater->stop();
}

void Store::systemFinished(bool ok, bool cancelled, const QString &error)
{
    const bool everything = std::exchange(m_everything, false);
    if (cancelled) {
        bump();
        return;
    }
    const QStringList &started = m_updater->progress().started;
    m_outcome = {
        {u"ok"_s, ok},
        {u"count"_s, int(started.size())},
        {u"restart"_s, ok ? StoreLogic::restartAfter(started) : QString()},
        {u"kernel"_s, std::any_of(started.cbegin(), started.cend(), [](const QString &name) {
            return StoreLogic::packageGroup(name) == "kernel"_L1;
        })},
        {u"error"_s, error},
        {u"untouched"_s, !ok && started.isEmpty()},
    };
    // Les logiciels ensuite, seulement si le système va bien
    if (ok && everything)
        updateAll();
    if (m_pacman)
        m_pacman->refresh();
    checkUpdates();
    emit systemDone(ok);
}

void Store::dismissOutcome()
{
    m_outcome.clear();
    bump();
}

bool Store::updateInTerminal()
{
    return SystemUpdate::start(nashiTerminal());
}

void Store::endSession(const QString &what) const
{
    // La personne vient de le demander : déjà confirmé
    auto message = QDBusMessage::createMethodCall(u"org.nashi.Core"_s, u"/org/nashi/Core"_s, u"org.nashi.Core"_s, u"Run"_s);
    message << (what == "reboot"_L1 ? u"session.reboot"_s : u"session.logout"_s) << QString() << false << true;
    QDBusConnection::sessionBus().asyncCall(message);
}
