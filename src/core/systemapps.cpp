// Ouvrir, fermer et arrêter des applications : la partie de SystemCapabilities
// qui connaît les fenêtres et les processus
#include "systemcapabilities.h"

#include "systemcommon.h"

#include "appnames.h"

#include <KApplicationTrader>
#include <KIO/ApplicationLauncherJob>
#include <KService>

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QTimer>

#include <csignal>
#include <unistd.h>

using namespace Qt::StringLiterals;

namespace Core {

// Le nom exact, puis l'application Nashi, puis tout ce qui contient le
// mot, puis une faute de frappe près : le premier groupe non vide
KService::List matching(const QString &name)
{
    const QString wanted = IntentEngine::fold(name);
    const KService::List services = KApplicationTrader::query([](const KService::Ptr &service) {
        // Airi est hors du menu, mais « ouvre Airi » montre son historique
        return service && service->isApplication()
            && (!service->noDisplay() || service->desktopEntryName() == "org.nashi.Airi"_L1);
    });

    KService::List exact, nashi, containing, close, elsewhere;
    for (const KService::Ptr &service : services) {
        const QString label = IntentEngine::fold(service->name());
        const QString id = IntentEngine::fold(service->desktopEntryName());
        if (label == wanted || id == wanted)
            exact.append(service);
        if (id == "org.nashi."_L1 + wanted || label == "nashi "_L1 + wanted)
            nashi.append(service);
        if (wanted.size() >= 3 && (label.contains(wanted)
                || IntentEngine::fold(service->genericName()).contains(wanted)))
            containing.append(service);
        if (wanted.size() >= 4 && IntentEngine::oneTypoApart(label, wanted))
            close.append(service);
    }

    for (const KService::List &found : { exact, nashi, containing }) {
        if (!found.isEmpty())
            return found;
    }
    // Pas dans la langue du menu : son nom d'origine et ses mots-clés, lus
    // dans le fichier .desktop (toutes les langues y sont)
    for (const KService::Ptr &service : services) {
        if (!service->entryPath().isEmpty() && AppNames::matches(service->entryPath(), wanted))
            elsewhere.append(service);
    }
    for (const KService::List &found : { elsewhere, close }) {
        if (!found.isEmpty())
            return found;
    }
    return {};
}

namespace {

// Ce que le bureau ne ferme jamais en bloc : lui-même et sa session
bool isShell(const QString &desktopId)
{
    const QString id = desktopId.toLower();
    return id.isEmpty() || id.startsWith(u"org.nashi.desktop"_s) || id.startsWith(u"org.nashi.session"_s)
        || id.startsWith(u"org.nashi.greeter"_s) || id.startsWith(u"org.nashi.lockscreen"_s);
}

}

ActionResult SystemCapabilities::apps(const Intent &intent)
{
    const QString kind = intent.kind;
    if (kind == "app.open"_L1)
        return openApplication(intent.value);
    if (kind == "app.id"_L1)
        return launch(intent.value);
    if (kind == "app.close"_L1)
        return closeApplication(intent.value);
    if (kind == "app.close.id"_L1)
        return closeDesktopId(intent.value);
    return surface(kind.mid(8), intent.value);
}

ActionResult SystemCapabilities::launch(const QString &desktopId)
{
    const KService::Ptr service = KService::serviceByDesktopName(desktopId);
    if (!service)
        return failure(tr("Je ne trouve plus cette application."));
    (new KIO::ApplicationLauncherJob(service))->start();
    return { tr("J’ouvre %1.").arg(service->name()), {}, true };
}

ActionResult SystemCapabilities::openApplication(const QString &name)
{
    const KService::List found = matching(name);
    if (found.isEmpty())
        return failure(tr("Je ne trouve pas d’application « %1 ».").arg(name));
    if (found.size() == 1)
        return launch(found.first()->desktopEntryName());
    ActionResult result { tr("Plusieurs applications correspondent. Laquelle ?") };
    for (const KService::Ptr &service : found.mid(0, 6))
        result.choices.append({ service->desktopEntryName(), service->name() });
    return result;
}

// Seules les applications ouvertes comptent. Fermer revient à cliquer
// sur la croix : l'application peut proposer d'enregistrer
// Les fenêtres dont le titre contient ce nom (un site n'a pas d'application) :
// leur identifiant, « window:<id> » pour une fenêtre du navigateur
QList<QPair<QString, QString>> SystemCapabilities::windowsByTitle(const QString &name) const
{
    QList<QPair<QString, QString>> found;
    const QString wanted = IntentEngine::fold(name);
    if (!m_controls.windows || wanted.size() < 2)
        return found;
    for (const QVariant &entry : m_controls.windows()) {
        const QVariantMap window = entry.toMap();
        const QString id = window.value(u"desktopFileName"_s).toString();
        const QString title = window.value(u"title"_s).toString();
        if (isShell(id) || !IntentEngine::fold(title).contains(wanted))
            continue;
        const bool page = id.compare(u"firefox"_s, Qt::CaseInsensitive) == 0;
        const QString target = page ? u"window:"_s + window.value(u"internalId"_s).toString() : id;
        found.append({ target, title });
    }
    return found;
}

ActionResult SystemCapabilities::closeApplication(const QString &name)
{
    KService::List running;
    for (const KService::Ptr &service : matching(name)) {
        if (m_controls.countWindows && m_controls.countWindows(service->desktopEntryName()) > 0)
            running.append(service);
    }
    if (running.isEmpty())
        return failure(tr("Je ne vois pas « %1 » parmi les applications ouvertes.").arg(name));
    if (running.size() == 1)
        return closeDesktopId(running.first()->desktopEntryName());
    ActionResult result { tr("Plusieurs applications correspondent. Laquelle ?") };
    result.choiceKind = u"app.close.id"_s;
    for (const KService::Ptr &service : running.mid(0, 6))
        result.choices.append({ service->desktopEntryName(), service->name() });
    return result;
}

ActionResult SystemCapabilities::closeDesktopId(const QString &desktopId)
{
    if (!m_controls.closeWindows || m_controls.closeWindows(desktopId) == 0)
        return failure(tr("Je n’ai pas pu la fermer."));
    const KService::Ptr service = KService::serviceByDesktopName(desktopId);
    return { tr("Je ferme %1.").arg(service ? service->name() : desktopId) };
}

namespace {

// « Netflix et Discord », « Netflix, Discord » : les noms à garder
QStringList splitNames(const QString &text)
{
    static const QRegularExpression separator(uR"(\s*(?:,|\bet\b|\band\b|&)\s*)"_s,
        QRegularExpression::CaseInsensitiveOption);
    QStringList names;
    for (const QString &name : text.split(separator, Qt::SkipEmptyParts)) {
        if (!name.trimmed().isEmpty())
            names.append(name.trimmed());
    }
    return names;
}

// Heure de démarrage du processus, pour ne pas viser un autre qui reprendrait
// le même numéro. 0 s'il n'existe plus
quint64 startTime(qint64 pid)
{
    QFile stat(u"/proc/%1/stat"_s.arg(pid));
    if (!stat.open(QIODevice::ReadOnly))
        return 0;
    const QByteArray data = stat.readAll();
    // Le nom (2e champ) est entre parenthèses et peut contenir des espaces
    const qsizetype close = data.lastIndexOf(')');
    if (close < 0)
        return 0;
    const QList<QByteArray> fields = data.mid(close + 2).split(' ');
    return fields.size() > 19 ? fields.at(19).toULongLong() : 0;
}

qint64 parentOf(qint64 pid)
{
    QFile stat(u"/proc/%1/stat"_s.arg(pid));
    if (!stat.open(QIODevice::ReadOnly))
        return 0;
    const QByteArray data = stat.readAll();
    const qsizetype close = data.lastIndexOf(')');
    const QList<QByteArray> fields = data.mid(close + 2).split(' ');
    return fields.size() > 1 ? fields.at(1).toLongLong() : 0;
}

// Le processus et tout ce qu'il a lancé
QList<qint64> processTree(qint64 root)
{
    QHash<qint64, QList<qint64>> children;
    const QStringList entries = QDir(u"/proc"_s).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &entry : entries) {
        bool number = false;
        const qint64 pid = entry.toLongLong(&number);
        if (number)
            children[parentOf(pid)].append(pid);
    }
    QList<qint64> tree { root };
    for (qsizetype at = 0; at < tree.size(); ++at)
        tree.append(children.value(tree.at(at)));
    return tree;
}

}

// Les applications qui ont une fenêtre, sans le bureau
QList<SystemCapabilities::RunningApp> SystemCapabilities::runningApps() const
{
    QList<RunningApp> apps;
    if (!m_controls.windows)
        return apps;
    for (const QVariant &entry : m_controls.windows()) {
        const QVariantMap window = entry.toMap();
        QString id = window.value(u"desktopFileName"_s).toString();
        if (isShell(id))
            continue;
        RunningApp *app = nullptr;
        for (RunningApp &known : apps) {
            if (known.id.compare(id, Qt::CaseInsensitive) == 0)
                app = &known;
        }
        if (!app) {
            const KService::Ptr service = KService::serviceByDesktopName(id);
            const QString title = window.value(u"title"_s).toString();
            RunningApp created;
            created.id = id;
            created.name = service ? service->name() : (title.isEmpty() ? id : title);
            apps.append(created);
            app = &apps.last();
        }
        const qint64 pid = window.value(u"pid"_s).toLongLong();
        app->titles.append(window.value(u"title"_s).toString());
        if (pid > 1 && !app->pids.contains(pid))
            app->pids.append(pid);
    }
    return apps;
}

// Tout sauf ce qu'on garde (« netflix et discord »)
QList<SystemCapabilities::RunningApp> SystemCapabilities::appsToClose(const QString &keep) const
{
    const QStringList keepNames = splitNames(keep);
    QList<RunningApp> result;
    for (const RunningApp &app : runningApps()) {
        bool kept = false;
        for (const QString &name : keepNames) {
            const QString wanted = IntentEngine::fold(name);
            bool match = IntentEngine::fold(app.name).contains(wanted) || IntentEngine::fold(app.id).contains(wanted);
            for (const KService::Ptr &service : matching(name))
                match = match || service->desktopEntryName().compare(app.id, Qt::CaseInsensitive) == 0;
            // « garde YouTube » : la fenêtre du navigateur qui le montre
            for (const QString &title : app.titles)
                match = match || IntentEngine::fold(title).contains(wanted);
            kept = kept || match;
        }
        if (!kept)
            result.append(app);
    }
    return result;
}

ActionResult SystemCapabilities::closeAll(const Intent &intent)
{
    if (!m_controls.closeWindows)
        return failure(tr("Le bureau Nashi ne répond pas : je ne vois pas les fenêtres."));
    const QList<RunningApp> apps = appsToClose(intent.value);
    if (apps.isEmpty())
        return failure(tr("Il n’y a rien à fermer."));
    QStringList names;
    for (const RunningApp &app : apps) {
        m_controls.closeWindows(app.id);
        names.append(app.name);
    }
    return { tr("Je ferme %1.").arg(names.join(u", "_s)) };
}

ActionResult SystemCapabilities::quitProcesses(const Intent &intent)
{
    const QString wanted = IntentEngine::fold(intent.value);
    QList<qint64> roots;
    QStringList names;
    QStringList ids;
    for (const KService::Ptr &service : matching(intent.value))
        ids.append(service->desktopEntryName());
    for (const RunningApp &app : runningApps()) {
        const bool match = ids.contains(app.id, Qt::CaseInsensitive)
            || IntentEngine::fold(app.name).contains(wanted) || IntentEngine::fold(app.id).contains(wanted);
        if (!match)
            continue;
        names.append(app.name);
        roots.append(app.pids);
    }
    if (roots.isEmpty())
        return failure(tr("Je ne vois pas « %1 » parmi les applications ouvertes.").arg(intent.value));

    // Le processus et ses enfants, jamais le bureau ni ce qui le porte
    QList<std::pair<qint64, quint64>> targets;
    const qint64 self = getpid();
    QSet<qint64> protectedPids { self };
    for (qint64 up = parentOf(self); up > 1 && !protectedPids.contains(up); up = parentOf(up))
        protectedPids.insert(up);
    for (const qint64 root : std::as_const(roots)) {
        for (const qint64 pid : processTree(root)) {
            if (pid > 1 && !protectedPids.contains(pid))
                targets.append({ pid, startTime(pid) });
        }
    }
    if (targets.isEmpty())
        return failure(tr("Je ne peux pas arrêter ces processus."));
    for (const auto &[pid, started] : std::as_const(targets))
        ::kill(static_cast<pid_t>(pid), SIGTERM);
    // Ceux qui ne répondent pas à la demande polie sont arrêtés ensuite
    QTimer::singleShot(2500, [targets] {
        for (const auto &[pid, started] : targets) {
            if (started != 0 && startTime(pid) == started)
                ::kill(static_cast<pid_t>(pid), SIGKILL);
        }
    });
    return { tr("J’arrête les processus de %1.").arg(names.join(u", "_s)) };
}

}
