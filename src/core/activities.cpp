#include "activities.h"
#include "openstate.h"

#include "intentengine.h"
#include "language.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QUuid>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Core {

namespace {

// Après une reprise, le temps que les fenêtres reviennent
constexpr int QuietSeconds = 20;
// Les fenêtres bougent par vagues : on garde une fois le calme revenu
constexpr int KeepDelay = 4000;

const QString Web = u"org.nashi.Web"_s;
const QString Terminal = u"org.nashi.Terminal"_s;

QVariantMap row(const QString &title, const QString &subtitle, const QString &kind = {},
                const QString &value = {})
{
    return { { u"glyph"_s, u"action-run"_s }, { u"title"_s, title }, { u"subtitle"_s, subtitle },
             { u"kind"_s, kind }, { u"value"_s, value }, { u"ui"_s, QString() } };
}

ActionResult failure(const QString &message)
{
    ActionResult result { message };
    result.failed = true;
    return result;
}

QString readFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromLocal8Bit(file.readAll());
}

Activities::Process readProcess(qint64 pid)
{
    Activities::Process process;
    if (pid <= 0)
        return process;
    const QString base = u"/proc/%1"_s.arg(pid);
    QFile cmdline(base + u"/cmdline"_s);
    if (cmdline.open(QIODevice::ReadOnly)) {
        const QList<QByteArray> parts = cmdline.readAll().split('\0');
        for (const QByteArray &part : parts) {
            if (!part.isEmpty())
                process.argv.append(QString::fromLocal8Bit(part));
        }
    }
    // Une app Nashi dit ce qu'elle montre : cela remplace ses arguments du lancement
    if (!process.argv.isEmpty()) {
        const auto open = Nashi::OpenState::read(pid, QFileInfo(process.argv.first()).fileName());
        if (open)
            process.argv = QStringList { process.argv.first() } + *open;
    }
    const QStringList children = readFile(base + u"/task/%1/children"_s.arg(pid)).split(u' ', Qt::SkipEmptyParts);
    if (!children.isEmpty()) {
        const QString child = children.first();
        process.childDirectory = QFileInfo(u"/proc/%1/cwd"_s.arg(child)).symLinkTarget();
        process.busy = children.size() > 1
            || !readFile(u"/proc/%1/task/%1/children"_s.arg(child)).simplified().isEmpty();
    }
    return process;
}

QDBusMessage webCall(const QString &method)
{
    return QDBusMessage::createMethodCall(u"org.nashi.Web"_s, u"/org/nashi/Web"_s, u"org.nashi.Web"_s, method);
}

// Seules les apps Nashi sont relancées avec leur ligne de commande
QString nashiProgram(const QString &program)
{
    const QString name = QFileInfo(program).fileName();
    if (!name.startsWith("nashi-"_L1) || name.contains(u'/'))
        return {};
    if (QFileInfo(program).isAbsolute() && QFileInfo(program).isExecutable())
        return program;
    return QStandardPaths::findExecutable(name);
}

QString when(const QDateTime &moment)
{
    const QDate today = QDate::currentDate();
    const QLocale locale;
    if (moment.date() == today)
        return Activities::tr("aujourd’hui à %1").arg(locale.toString(moment.time(), u"HH:mm"_s));
    if (moment.date() == today.addDays(-1))
        return Activities::tr("hier");
    return locale.toString(moment.date(), Activities::tr("d MMMM"));
}

QJsonObject toJson(const Activities::Item &item)
{
    QJsonObject object { { u"kind"_s, item.kind }, { u"title"_s, item.title } };
    if (!item.app.isEmpty())
        object.insert(u"app"_s, item.app);
    if (!item.program.isEmpty()) {
        object.insert(u"program"_s, item.program);
        object.insert(u"arguments"_s, QJsonArray::fromStringList(item.arguments));
    }
    if (!item.url.isEmpty())
        object.insert(u"url"_s, item.url);
    if (item.scroll > 0)
        object.insert(u"scroll"_s, item.scroll);
    if (item.rect.isValid())
        object.insert(u"place"_s, QJsonArray { item.rect.x(), item.rect.y(), item.rect.width(), item.rect.height() });
    if (item.maximized)
        object.insert(u"maximized"_s, true);
    if (item.minimized)
        object.insert(u"minimized"_s, true);
    if (item.hibernated) {
        object.insert(u"hibernated"_s, true);
        object.insert(u"key"_s, item.key);
        object.insert(u"slept"_s, item.slept.toString(Qt::ISODate));
    }
    return object;
}

Activities::Item itemFrom(const QJsonObject &object)
{
    Activities::Item item;
    item.kind = object.value(u"kind"_s).toString();
    item.app = object.value(u"app"_s).toString();
    item.title = object.value(u"title"_s).toString();
    item.program = object.value(u"program"_s).toString();
    for (const QJsonValue &argument : object.value(u"arguments"_s).toArray())
        item.arguments.append(argument.toString());
    item.url = object.value(u"url"_s).toString();
    item.scroll = object.value(u"scroll"_s).toInt();
    const QJsonArray place = object.value(u"place"_s).toArray();
    if (place.size() == 4)
        item.rect = QRect(place.at(0).toInt(), place.at(1).toInt(), place.at(2).toInt(), place.at(3).toInt());
    item.maximized = object.value(u"maximized"_s).toBool();
    item.minimized = object.value(u"minimized"_s).toBool();
    item.hibernated = object.value(u"hibernated"_s).toBool();
    if (item.hibernated) {
        item.key = object.value(u"key"_s).toString();
        if (item.key.isEmpty())
            item.key = QUuid::createUuid().toString(QUuid::Id128).left(12);
        item.slept = QDateTime::fromString(object.value(u"slept"_s).toString(), Qt::ISODate);
    }
    return item;
}

// La place d'une fenêtre, telle que le pont KWin la décrit
void setPlace(Activities::Item *item, const QVariantMap &window)
{
    const QRect rect(window.value(u"x"_s).toInt(), window.value(u"y"_s).toInt(),
                     window.value(u"width"_s).toInt(), window.value(u"height"_s).toInt());
    item->rect = rect.isValid() ? rect : QRect();
    item->maximized = window.value(u"maximized"_s).toBool();
    item->minimized = window.value(u"minimized"_s).toBool();
}

QString appOf(const QVariantMap &window)
{
    const QString app = window.value(u"desktopFileName"_s).toString();
    return app.isEmpty() ? window.value(u"resourceClass"_s).toString() : app;
}

}

Activities::Activities(const QString &path, const Sources &sources, QObject *parent)
    : QObject(parent)
    , m_path(path)
    , m_sources(sources)
{
    if (!m_sources.windows)
        m_sources.windows = [] { return QVariantList(); };
    if (!m_sources.process)
        m_sources.process = readProcess;
    if (!m_sources.pages) {
        m_sources.pages = [] {
            QDBusMessage call = webCall(u"Pages"_s);
            // Sans nashi-web, il n'y a pas de page : on ne le lance pas pour ça
            call.setAutoStartService(false);
            const QDBusMessage reply = QDBusConnection::sessionBus().call(call, QDBus::Block, 2000);
            QVariantList pages;
            if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty())
                return pages;
            const auto list = qdbus_cast<QVariantList>(reply.arguments().first().value<QDBusArgument>());
            for (const QVariant &entry : list)
                pages.append(qdbus_cast<QVariantMap>(entry.value<QDBusArgument>()));
            return pages;
        };
    }
    if (!m_sources.openPage) {
        m_sources.openPage = [](const QString &url, int scroll) {
            QDBusMessage call = webCall(scroll > 0 ? u"OpenAt"_s : u"Open"_s);
            call.setAutoStartService(true);
            call << url;
            if (scroll > 0)
                call << scroll;
            QDBusConnection::sessionBus().asyncCall(call, 5000);
        };
    }
    if (!m_sources.launchApp)
        m_sources.launchApp = [](const QString &) {};
    if (!m_sources.run) {
        m_sources.run = [](const QString &program, const QStringList &arguments) {
            return QProcess::startDetached(program, arguments);
        };
    }
    if (!m_sources.closeWindow)
        m_sources.closeWindow = [](const QString &) {};
    if (!m_sources.place)
        m_sources.place = [](const QString &, const Item &) {};

    m_keepTimer.setSingleShot(true);
    m_keepTimer.setInterval(KeepDelay);
    connect(&m_keepTimer, &QTimer::timeout, this, &Activities::keep);
    connect(Nashi::LanguageNotifier::instance(), &Nashi::LanguageNotifier::changed, this, &Activities::retitle);

    load();
    // La session s'est terminée au milieu d'une activité : ses fenêtres ne
    // sont plus là, on propose de la reprendre
    if (!m_current.isEmpty()) {
        m_proposal = m_current;
        m_current.clear();
        save();
    }
}

QString Activities::defaultPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + u"/nashi/activities.json"_s;
}

QVariantList Activities::list() const
{
    QList<const Activity *> sorted;
    for (const Activity &activity : m_activities)
        sorted.append(&activity);
    std::sort(sorted.begin(), sorted.end(), [](const Activity *a, const Activity *b) { return a->updated > b->updated; });
    QVariantList result;
    for (const Activity *activity : std::as_const(sorted)) {
        result.append(QVariantMap {
            { u"name"_s, activity->name },
            { u"count"_s, activity->items.size() },
            { u"updated"_s, activity->updated },
            { u"current"_s, activity->name == m_current },
        });
    }
    return result;
}

QList<Activities::Item> Activities::snapshot() const
{
    QList<Item> items;
    QSet<qint64> processes;
    QSet<QString> apps;
    for (const QVariant &entry : m_sources.windows()) {
        const QVariantMap window = entry.toMap();
        QString app = window.value(u"desktopFileName"_s).toString();
        if (app.isEmpty())
            app = window.value(u"resourceClass"_s).toString();
        // Le bureau lui-même n'est jamais une fenêtre d'activité
        if (app.isEmpty() || app == Web || app.startsWith("nashi-desktop"_L1) || app == "org.nashi.desktop"_L1)
            continue;
        Item item { u"app"_s, app, window.value(u"title"_s).toString(), {}, {}, {} };
        setPlace(&item, window);
        if (app.startsWith("org.nashi."_L1)) {
            // Une app Nashi : une fois par processus, avec ses fichiers
            const qint64 pid = window.value(u"pid"_s).toLongLong();
            if (pid > 0 && processes.contains(pid))
                continue;
            processes.insert(pid);
            const Process process = m_sources.process(pid);
            if (!process.argv.isEmpty() && !nashiProgram(process.argv.first()).isEmpty()) {
                item.program = process.argv.first();
                item.arguments = process.argv.mid(1);
                if (app == Terminal && !process.childDirectory.isEmpty())
                    item.arguments = { u"--workdir"_s, process.childDirectory };
            }
        } else {
            // Une autre app : relancée depuis son fichier .desktop, une fois
            if (apps.contains(app))
                continue;
            apps.insert(app);
        }
        items.append(item);
    }
    // Les fenêtres de Nashi Web, pour la place de chaque page (par son titre)
    QList<QVariantMap> webWindows;
    for (const QVariant &entry : m_sources.windows()) {
        if (appOf(entry.toMap()) == Web)
            webWindows.append(entry.toMap());
    }
    for (const QVariant &entry : m_sources.pages()) {
        const QVariantMap page = entry.toMap();
        const QString url = page.value(u"url"_s).toString();
        if (url.isEmpty() || url.startsWith("about:"_L1))
            continue;
        Item item { u"web"_s, Web, page.value(u"title"_s).toString(), {}, {}, url, page.value(u"scroll"_s).toInt() };
        for (qsizetype i = 0; i < webWindows.size(); ++i) {
            if (webWindows.at(i).value(u"title"_s).toString() == item.title) {
                setPlace(&item, webWindows.takeAt(i));
                break;
            }
        }
        items.append(item);
    }
    return items;
}

Activities::Item Activities::itemFor(const QString &internalId) const
{
    for (const QVariant &entry : m_sources.windows()) {
        const QVariantMap window = entry.toMap();
        if (window.value(u"internalId"_s).toString() != internalId)
            continue;
        QString app = window.value(u"desktopFileName"_s).toString();
        if (app.isEmpty())
            app = window.value(u"resourceClass"_s).toString();
        if (app.isEmpty() || app.startsWith("nashi-desktop"_L1) || app == "org.nashi.desktop"_L1)
            return {};
        // Nashi Web : la page au premier plan
        if (app == Web) {
            for (const QVariant &candidate : m_sources.pages()) {
                const QVariantMap page = candidate.toMap();
                if (page.value(u"active"_s).toBool())
                    return { u"web"_s, Web, page.value(u"title"_s).toString(), {}, {}, page.value(u"url"_s).toString() };
            }
            return {};
        }
        Item item { u"app"_s, app, window.value(u"title"_s).toString(), {}, {}, {} };
        if (app.startsWith("org.nashi."_L1)) {
            const Process process = m_sources.process(window.value(u"pid"_s).toLongLong());
            if (!process.argv.isEmpty()) {
                item.program = process.argv.first();
                item.arguments = process.argv.mid(1);
                if (app == Terminal && !process.childDirectory.isEmpty())
                    item.arguments = { u"--workdir"_s, process.childDirectory };
            }
        }
        return item;
    }
    return {};
}

QStringList Activities::matching(const QString &text) const
{
    const QString wanted = IntentEngine::fold(text.simplified());
    QStringList names;
    if (wanted.isEmpty())
        return names;
    for (const QVariant &entry : list()) {
        const QString name = entry.toMap().value(u"name"_s).toString();
        const QString folded = IntentEngine::fold(name);
        if (folded == wanted)
            return { name };
        if (folded.startsWith(wanted) || folded.contains(u' ' + wanted))
            names.append(name);
    }
    return names;
}

Activities::Activity *Activities::find(const QString &name)
{
    const QString wanted = IntentEngine::fold(name.simplified());
    for (Activity &activity : m_activities) {
        if (IntentEngine::fold(activity.name) == wanted)
            return &activity;
    }
    return nullptr;
}

const Activities::Activity *Activities::find(const QString &name) const
{
    return const_cast<Activities *>(this)->find(name);
}

void Activities::start(const QString &name) { doStart(name); }
void Activities::resume(const QString &name) { doResume(name); }
void Activities::leave() { doLeave(); }

void Activities::later()
{
    if (m_proposal.isEmpty())
        return;
    m_proposal.clear();
    emit changed();
}

void Activities::windowsChanged()
{
    fallAsleep();
    placeArrivals();
    if (!m_current.isEmpty())
        m_keepTimer.start();
}

void Activities::placeArrivals()
{
    if (m_toPlace.isEmpty())
        return;
    // Ce qui n'est pas revenu à temps n'attend plus
    if (!m_placeUntil.isValid() || QDateTime::currentDateTime() >= m_placeUntil) {
        m_toPlace.clear();
        m_known.clear();
        return;
    }
    for (const QVariant &entry : m_sources.windows()) {
        const QVariantMap window = entry.toMap();
        const QString id = window.value(u"internalId"_s).toString();
        if (id.isEmpty() || m_known.contains(id))
            continue;
        const QString app = appOf(window);
        // La même app ; une app Nashi avec les mêmes fichiers, une page avec
        // le même titre si possible, sinon la première de cette app
        qsizetype chosen = -1;
        for (qsizetype i = 0; i < m_toPlace.size(); ++i) {
            const Item &item = m_toPlace.at(i);
            if (item.app != app)
                continue;
            bool same = item.kind == "web"_L1 && item.title == window.value(u"title"_s).toString();
            if (!item.program.isEmpty()) {
                const Process process = m_sources.process(window.value(u"pid"_s).toLongLong());
                same = process.argv.mid(1) == item.arguments;
            }
            if (same) {
                chosen = i;
                break;
            }
            if (chosen < 0)
                chosen = i;
        }
        if (chosen < 0)
            continue;
        // Une page encore sans titre attendra le sien, si une autre page l'attend
        m_known.insert(id);
        Item place = m_toPlace.takeAt(chosen);
        // Un écran débranché depuis : la fenêtre reste où elle arrive
        const QRect area(window.value(u"areaX"_s).toInt(), window.value(u"areaY"_s).toInt(),
                         window.value(u"areaWidth"_s).toInt(), window.value(u"areaHeight"_s).toInt());
        if (area.isValid() && place.rect.isValid() && !area.intersects(place.rect))
            place.rect = {};
        m_sources.place(id, place);
    }
}

void Activities::keep()
{
    if (m_current.isEmpty())
        return;
    if (m_quietUntil.isValid() && QDateTime::currentDateTime() < m_quietUntil) {
        m_keepTimer.start();
        return;
    }
    Activity *activity = find(m_current);
    if (!activity)
        return;
    const QList<Item> live = snapshot();
    // Tout fermé d'un coup (fin de session) : on garde ce qu'il y avait
    if (live.isEmpty())
        return;
    const QList<Item> items = live + sleeping();
    if (items == activity->items)
        return;
    activity->items = items;
    activity->updated = QDateTime::currentDateTime();
    save();
    emit changed();
}

void Activities::closeAll()
{
    // Une fenêtre qui allait s'endormir est gardée avec l'activité, éveillée
    m_falling.clear();
    for (const QVariant &entry : m_sources.windows()) {
        const QVariantMap window = entry.toMap();
        const QString app = window.value(u"desktopFileName"_s).toString();
        if (app.startsWith("nashi-desktop"_L1))
            continue;
        m_sources.closeWindow(window.value(u"internalId"_s).toString());
    }
}

void Activities::restore(const Activity &activity)
{
    // Les fenêtres déjà là ne sont pas celles qui reviennent
    m_known.clear();
    for (const QVariant &entry : m_sources.windows())
        m_known.insert(entry.toMap().value(u"internalId"_s).toString());
    m_toPlace.clear();
    // Les surfaces endormies restent endormies
    QList<Item> awake;
    for (const Item &item : activity.items) {
        if (!item.hibernated)
            awake.append(item);
    }
    expect(awake);
    for (const Item &item : std::as_const(awake))
        bringBack(item);
}

void Activities::expect(const QList<Item> &items)
{
    for (const Item &item : items) {
        if (item.rect.isValid() || item.maximized || item.minimized)
            m_toPlace.append(item);
    }
    m_placeUntil = QDateTime::currentDateTime().addSecs(QuietSeconds);
}

void Activities::bringBack(const Item &item)
{
    if (item.kind == "web"_L1) {
        m_sources.openPage(item.url, item.scroll);
        return;
    }
    const QString program = item.program.isEmpty() ? QString() : nashiProgram(item.program);
    if (!program.isEmpty() && m_sources.run(program, item.arguments))
        return;
    if (!item.app.isEmpty())
        m_sources.launchApp(item.app);
}

Activities::Sleep Activities::hibernate(const QString &internalId, QString *key)
{
    const QVariantList windows = m_sources.windows();
    QVariantMap window;
    for (const QVariant &entry : windows) {
        if (entry.toMap().value(u"internalId"_s).toString() == internalId) {
            window = entry.toMap();
            break;
        }
    }
    const QString app = appOf(window);
    if (internalId.isEmpty() || app.isEmpty() || app.startsWith("nashi-desktop"_L1) || app == "org.nashi.desktop"_L1)
        return Sleep::NotFound;
    if (m_falling.contains(internalId)) {
        if (key)
            *key = m_falling.value(internalId).item.key;
        return Sleep::Falling;
    }
    const QString title = window.value(u"title"_s).toString();
    Item item;
    if (app == Web) {
        // Une fenêtre par page : la sienne, par son titre
        for (const QVariant &entry : m_sources.pages()) {
            const QVariantMap page = entry.toMap();
            if (page.value(u"title"_s).toString() != title)
                continue;
            const QString url = page.value(u"url"_s).toString();
            if (url.isEmpty() || url.startsWith("about:"_L1))
                return Sleep::Incompatible;
            item = { u"web"_s, Web, title, {}, {}, url, page.value(u"scroll"_s).toInt() };
            break;
        }
        if (item.kind.isEmpty())
            return Sleep::Incompatible;
    } else {
        // Seules les apps Nashi reviennent où elles en étaient, et seulement
        // si ce processus ne montre que cette fenêtre
        if (!app.startsWith("org.nashi."_L1))
            return Sleep::Incompatible;
        const qint64 pid = window.value(u"pid"_s).toLongLong();
        int shown = 0;
        for (const QVariant &entry : windows)
            shown += entry.toMap().value(u"pid"_s).toLongLong() == pid ? 1 : 0;
        if (pid <= 0 || shown > 1)
            return Sleep::Incompatible;
        const Process process = m_sources.process(pid);
        if (process.argv.isEmpty() || nashiProgram(process.argv.first()).isEmpty())
            return Sleep::Incompatible;
        if (app == Terminal && process.busy)
            return Sleep::Busy;
        item = { u"app"_s, app, title, process.argv.first(), process.argv.mid(1) };
        if (app == Terminal && !process.childDirectory.isEmpty())
            item.arguments = { u"--workdir"_s, process.childDirectory };
    }
    setPlace(&item, window);
    // Réveillée, elle revient sous les yeux
    item.minimized = false;
    item.hibernated = true;
    item.key = QUuid::createUuid().toString(QUuid::Id128).left(12);
    item.slept = QDateTime::currentDateTime();
    // Le temps de répondre à une app qui demande d'enregistrer
    m_falling.insert(internalId, { item, item.slept.addSecs(120) });
    if (key)
        *key = item.key;
    m_sources.closeWindow(internalId);
    return Sleep::Falling;
}

void Activities::fallAsleep()
{
    if (m_falling.isEmpty())
        return;
    QSet<QString> open;
    for (const QVariant &entry : m_sources.windows())
        open.insert(entry.toMap().value(u"internalId"_s).toString());
    const QDateTime now = QDateTime::currentDateTime();
    QList<Item> fell;
    for (auto it = m_falling.begin(); it != m_falling.end();) {
        if (open.contains(it.key())) {
            // Toujours là bien après : l'app a refusé de se fermer
            it = now > it->until ? m_falling.erase(it) : std::next(it);
            continue;
        }
        if (now <= it->until)
            fell.append(it->item);
        it = m_falling.erase(it);
    }
    if (fell.isEmpty())
        return;
    setSleeping(snapshot(), fell + sleeping());
}

QList<Activities::Item> Activities::sleeping() const
{
    if (m_current.isEmpty())
        return m_loose;
    QList<Item> items;
    if (const Activity *activity = find(m_current)) {
        for (const Item &item : activity->items) {
            if (item.hibernated)
                items.append(item);
        }
    }
    return items;
}

void Activities::setSleeping(const QList<Item> &live, const QList<Item> &asleep)
{
    if (m_current.isEmpty()) {
        m_loose = asleep;
    } else if (Activity *activity = find(m_current)) {
        activity->items = live + asleep;
        activity->updated = QDateTime::currentDateTime();
    }
    save();
    emit changed();
}

QVariantList Activities::asleep() const
{
    QList<Item> items = sleeping();
    std::stable_sort(items.begin(), items.end(), [](const Item &a, const Item &b) { return a.slept > b.slept; });
    QVariantList list;
    for (const Item &item : std::as_const(items)) {
        list.append(QVariantMap { { u"key"_s, item.key }, { u"title"_s, item.title }, { u"app"_s, item.app },
                                  { u"slept"_s, item.slept } });
    }
    return list;
}

bool Activities::wake(const QString &key)
{
    QList<Item> asleep = sleeping();
    const qsizetype at = key.isEmpty() ? -1
        : std::distance(asleep.cbegin(), std::find_if(asleep.cbegin(), asleep.cend(),
                                                      [&key](const Item &item) { return item.key == key; }));
    if (at < 0 || at >= asleep.size())
        return false;
    Item item = asleep.takeAt(at);
    item.hibernated = false;
    item.key.clear();
    item.slept = {};
    // Ce qui est déjà là n'est pas ce qui revient
    for (const QVariant &entry : m_sources.windows())
        m_known.insert(entry.toMap().value(u"internalId"_s).toString());
    expect({ item });
    // Dans l'activité, elle compte de nouveau parmi ce qui est ouvert
    QList<Item> live;
    if (const Activity *activity = m_current.isEmpty() ? nullptr : find(m_current)) {
        for (const Item &kept : activity->items) {
            if (!kept.hibernated)
                live.append(kept);
        }
        live.append(item);
    }
    setSleeping(live, asleep);
    bringBack(item);
    return true;
}

ActionResult Activities::doStart(const QString &requested)
{
    QString name = requested.simplified();
    if (!name.isEmpty() && find(name))
        return doResume(name);
    QDate day;
    int number = 0;
    if (name.isEmpty()) {
        day = QDate::currentDate();
        number = 1;
        while (find(automaticName(day, number)))
            ++number;
        name = automaticName(day, number);
    }
    if (!m_current.isEmpty()) {
        keep();
        closeAll();
    }
    const QDateTime now = QDateTime::currentDateTime();
    // Les surfaces endormies hors activité en font partie, comme ce qui est ouvert
    m_activities.append({ name, day, number, now, now, m_current.isEmpty() ? m_loose : QList<Item>() });
    if (m_current.isEmpty())
        m_loose.clear();
    m_current = name;
    m_proposal.clear();
    m_quietUntil = {};
    save();
    emit changed();
    // Ce qui est déjà ouvert en fait partie
    windowsChanged();
    return { tr("Activité « %1 ». Ce que tu ouvres maintenant en fait partie.").arg(name) };
}

ActionResult Activities::doResume(const QString &requested)
{
    const QStringList names = matching(requested);
    if (names.isEmpty())
        return failure(tr("Je ne connais pas d’activité « %1 ».").arg(requested.simplified()));
    Activity *activity = find(names.first());
    if (activity->name == m_current)
        return { tr("Tu es déjà dans « %1 ».").arg(m_current) };
    if (!m_current.isEmpty()) {
        keep();
        closeAll();
    } else {
        // Hors activité, ce qui est ouvert la rejoint : ce qui dort aussi
        activity->items += m_loose;
        m_loose.clear();
    }
    m_current = activity->name;
    m_proposal.clear();
    m_quietUntil = QDateTime::currentDateTime().addSecs(QuietSeconds);
    save();
    restore(*activity);
    emit changed();
    if (activity->items.isEmpty())
        return { tr("Je reprends « %1 ». Elle est encore vide.").arg(activity->name) };
    ActionResult result { tr("Je reprends « %1 ».").arg(activity->name) };
    result.opened = true;
    return result;
}

ActionResult Activities::doLeave()
{
    if (m_current.isEmpty())
        return failure(tr("Tu n’es dans aucune activité. Dis « nouvelle activité » pour en commencer une."));
    m_quietUntil = {};
    keep();
    const QString name = m_current;
    m_current.clear();
    m_proposal = name;
    save();
    closeAll();
    emit changed();
    return { tr("« %1 » est rangée. Tu la reprendras telle quelle.").arg(name) };
}

ActionResult Activities::doRename(const QString &requested)
{
    const QString name = requested.simplified();
    if (m_current.isEmpty())
        return failure(tr("Tu n’es dans aucune activité."));
    if (name.isEmpty())
        return failure(tr("Quel nouveau nom ?"));
    if (const Activity *other = find(name); other && other->name != m_current)
        return failure(tr("Une activité s’appelle déjà « %1 ».").arg(other->name));
    Activity *activity = find(m_current);
    if (!activity)
        return failure(tr("Tu n’es dans aucune activité."));
    const QString old = activity->name;
    activity->name = name;
    // Son nom est désormais le tien : il ne change plus avec la langue
    activity->day = {};
    activity->number = 0;
    m_current = name;
    save();
    emit changed();
    return { tr("« %1 » s’appelle maintenant « %2 ».").arg(old, name) };
}

ActionResult Activities::doForget(const QString &requested)
{
    const QStringList names = matching(requested);
    if (names.size() != 1)
        return failure(names.isEmpty() ? tr("Je ne connais pas d’activité « %1 ».").arg(requested.simplified())
                                       : tr("Plusieurs activités commencent par « %1 ».").arg(requested.simplified()));
    const QString name = names.first();
    // Les surfaces endormies de l'activité en cours restent, hors activité
    if (m_current == name)
        m_loose = sleeping();
    m_activities.removeIf([&name](const Activity &activity) { return activity.name == name; });
    if (m_current == name)
        m_current.clear();
    if (m_proposal == name)
        m_proposal.clear();
    save();
    emit changed();
    return { tr("J’ai oublié « %1 ». Ses fenêtres restent ouvertes.").arg(name) };
}

ActionResult Activities::runRequest(const Intent &intent)
{
    if (intent.kind == "activity.new"_L1)
        return doStart(intent.value);
    if (intent.kind == "activity.open"_L1)
        return doResume(intent.value);
    if (intent.kind == "activity.leave"_L1)
        return doLeave();
    if (intent.kind == "activity.rename"_L1)
        return doRename(intent.value);
    if (intent.kind == "activity.forget"_L1)
        return doForget(intent.value);
    QStringList lines;
    for (const QVariant &entry : answer(intent))
        lines.append(entry.toMap().value(u"title"_s).toString());
    return { lines.join(u'\n') };
}

QVariantList Activities::answer(const Intent &intent) const
{
    const auto describe = [this](const QString &name) {
        const Activity *activity = find(name);
        if (name == m_current)
            return tr("En cours");
        const int count = activity ? activity->items.size() : 0;
        const QString what = count == 0 ? tr("vide") : tr("%n fenêtre(s)", nullptr, count);
        return tr("%1 · %2").arg(what, activity ? when(activity->updated) : QString());
    };

    QVariantList rows;
    if (intent.kind == "activity.list"_L1) {
        if (!m_current.isEmpty())
            rows.append(row(tr("Ranger « %1 »").arg(m_current), tr("Ses fenêtres se ferment ; tout reviendra"),
                            u"activity.leave"_s));
        for (const QVariant &entry : list()) {
            const QString name = entry.toMap().value(u"name"_s).toString();
            if (name != m_current)
                rows.append(row(name, describe(name), u"activity.open"_s, name));
        }
        if (rows.isEmpty())
            rows.append(row(tr("Aucune activité"), tr("Dis « nouvelle activité Lecture » pour en commencer une")));
        return rows;
    }
    if (intent.kind == "activity.new"_L1) {
        const QString name = intent.value.simplified();
        if (!name.isEmpty() && find(name))
            return { row(tr("Reprendre « %1 »").arg(find(name)->name), describe(find(name)->name), u"activity.open"_s, name) };
        return { row(name.isEmpty() ? tr("Commencer une activité") : tr("Commencer « %1 »").arg(name),
                     tr("Ce que tu ouvres en fera partie"), u"activity.new"_s, name) };
    }
    if (intent.kind == "activity.open"_L1) {
        for (const QString &name : matching(intent.value))
            rows.append(row(tr("Reprendre « %1 »").arg(name), describe(name), u"activity.open"_s, name));
        if (rows.isEmpty() && !intent.value.simplified().isEmpty())
            rows.append(row(tr("Commencer « %1 »").arg(intent.value.simplified()), tr("Cette activité n’existe pas encore"),
                            u"activity.new"_s, intent.value.simplified()));
        return rows;
    }
    if (intent.kind == "activity.leave"_L1) {
        if (m_current.isEmpty())
            return { row(tr("Aucune activité en cours"), tr("Dis « nouvelle activité » pour en commencer une")) };
        return { row(tr("Ranger « %1 »").arg(m_current), tr("Ses fenêtres se ferment ; tout reviendra"), u"activity.leave"_s) };
    }
    if (intent.kind == "activity.rename"_L1) {
        if (m_current.isEmpty())
            return { row(tr("Aucune activité en cours"), tr("Activités")) };
        return { row(tr("Renommer « %1 » en « %2 »").arg(m_current, intent.value.simplified()), tr("Activités"),
                     u"activity.rename"_s, intent.value.simplified()) };
    }
    if (intent.kind == "activity.forget"_L1) {
        for (const QString &name : matching(intent.value))
            rows.append(row(tr("Oublier « %1 »").arg(name), tr("Ses fenêtres restent ouvertes"), u"activity.forget"_s, name));
        return rows;
    }
    return rows;
}

QVariantList Activities::suggest(const QString &text) const
{
    // « lect » ou « reprends lect » proposent de reprendre « Lecture »
    static const QRegularExpression verb(u"^(?:reprends?|reprendre|resume|continue) +"_s,
        QRegularExpression::CaseInsensitiveOption);
    const QString wanted = text.simplified().remove(verb);
    if (IntentEngine::fold(wanted).size() < 3)
        return {};
    QVariantList rows;
    for (const QString &name : matching(wanted)) {
        if (name != m_current)
            rows.append(row(tr("Reprendre « %1 »").arg(name), tr("Activité"), u"activity.open"_s, name));
    }
    return rows;
}

void Activities::registerIn(NashiCore &core)
{
    Capability capability;
    capability.id = u"activities"_s;
    capability.title = tr("Activités");
    capability.kinds = { u"activity."_s };
    capability.sensitive = { u"activity.forget"_s };
    capability.question = [](const Intent &intent) {
        return tr("Oublier l’activité « %1 » ?").arg(intent.value);
    };
    capability.run = [this](const Intent &intent) { return runRequest(intent); };
    capability.answer = [this](const Intent &intent) { return answer(intent); };
    capability.suggest = [this](const QString &text) { return suggest(text); };
    core.add(capability);
    core.watch(this, &Activities::changed);
}

void Activities::load()
{
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    for (const QJsonValue &item : root.value(u"asleep"_s).toArray())
        m_loose.append(itemFrom(item.toObject()));
    const QString current = root.value(u"current"_s).toString();
    m_current = current;
    for (const QJsonValue &value : root.value(u"activities"_s).toArray()) {
        const QJsonObject object = value.toObject();
        Activity activity;
        activity.name = object.value(u"name"_s).toString().simplified();
        // Nommée par Nashi : le nom écrit était dans la langue d'alors
        activity.day = QDate::fromString(object.value(u"day"_s).toString(), Qt::ISODate);
        if (activity.day.isValid()) {
            activity.number = std::max(1, object.value(u"number"_s).toInt(1));
            const QString written = activity.name;
            activity.name = automaticName(activity.day, activity.number);
            if (!written.isEmpty() && written == current)
                m_current = activity.name;
        }
        if (activity.name.isEmpty() || find(activity.name))
            continue;
        activity.created = QDateTime::fromString(object.value(u"created"_s).toString(), Qt::ISODate);
        activity.updated = QDateTime::fromString(object.value(u"updated"_s).toString(), Qt::ISODate);
        for (const QJsonValue &item : object.value(u"items"_s).toArray())
            activity.items.append(itemFrom(item.toObject()));
        m_activities.append(activity);
    }
    if (!find(m_current))
        m_current.clear();
}

QString Activities::automaticName(const QDate &day, int number)
{
    const QString base = tr("Activité du %1").arg(QLocale().toString(day, tr("d MMMM")));
    return number > 1 ? u"%1 (%2)"_s.arg(base).arg(number) : base;
}

void Activities::retitle()
{
    bool renamed = false;
    for (Activity &activity : m_activities) {
        if (!activity.day.isValid())
            continue;
        const QString old = activity.name;
        activity.name = automaticName(activity.day, activity.number);
        if (activity.name == old)
            continue;
        renamed = true;
        if (m_current == old)
            m_current = activity.name;
        if (m_proposal == old)
            m_proposal = activity.name;
    }
    if (!renamed)
        return;
    save();
    emit changed();
}

void Activities::save() const
{
    QJsonArray activities;
    for (const Activity &activity : m_activities) {
        QJsonArray items;
        for (const Item &item : activity.items)
            items.append(toJson(item));
        QJsonObject object {
            { u"name"_s, activity.name },
            { u"created"_s, activity.created.toString(Qt::ISODate) },
            { u"updated"_s, activity.updated.toString(Qt::ISODate) },
            { u"items"_s, items },
        };
        // Le nom reste écrit, pour une version qui ne connaît pas « day »
        if (activity.day.isValid()) {
            object.insert(u"day"_s, activity.day.toString(Qt::ISODate));
            object.insert(u"number"_s, activity.number);
        }
        activities.append(object);
    }
    QJsonObject root { { u"current"_s, m_current }, { u"activities"_s, activities } };
    if (!m_loose.isEmpty()) {
        QJsonArray asleep;
        for (const Item &item : m_loose)
            asleep.append(toJson(item));
        root.insert(u"asleep"_s, asleep);
    }
    QDir().mkpath(QFileInfo(m_path).absolutePath());
    QSaveFile file(m_path);
    if (!file.open(QIODevice::WriteOnly))
        return;
    // Des chemins et des adresses : pour l'utilisateur seul
    file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    file.write(QJsonDocument(root).toJson());
    file.commit();
}

}
