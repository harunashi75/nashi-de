#include "memory.h"

#include "intentengine.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUrl>
#include <QXmlStreamReader>

#include <algorithm>
#include <optional>

using namespace Qt::StringLiterals;

namespace Core {

namespace {

// Revue au-delà de ce délai, une chose compte comme une nouvelle fois
constexpr int MergeMinutes = 20;
// Ce qui reste ouvert est revu de temps en temps
constexpr int PeriodicMs = 5 * 60 * 1000;
constexpr int SampleDelayMs = 10 * 1000;
constexpr int SaveDelayMs = 30 * 1000;
constexpr int MaxRows = 14;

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

QString weekdays()
{
    return u"lundi|mardi|mercredi|jeudi|vendredi|samedi|dimanche|monday|tuesday|wednesday|thursday|friday|saturday|sunday"_s;
}

int weekday(const QString &word)
{
    static const QStringList names = weekdays().split(u'|');
    const int index = names.indexOf(word);
    return index < 0 ? 0 : index % 7 + 1;
}

// Une partie de la journée : [début, fin) en heures
bool dayPart(const QString &word, int *from, int *to)
{
    if (word.isEmpty())
        return false;
    if (word == "matin"_L1 || word == "morning"_L1) {
        *from = 5; *to = 12;
    } else if (word == "midi"_L1 || word == "noon"_L1) {
        *from = 11; *to = 14;
    } else if (word.startsWith("apres"_L1) || word == "afternoon"_L1) {
        *from = 12; *to = 18;
    } else if (word.startsWith("soir"_L1) || word == "evening"_L1 || word == "tonight"_L1) {
        *from = 18; *to = 24;
    } else if (word == "nuit"_L1 || word == "night"_L1) {
        *from = 0; *to = 6;
    } else {
        return false;
    }
    return true;
}

QDateTime at(const QDate &date, int hour)
{
    return hour >= 24 ? QDateTime(date.addDays(1), QTime(0, 0)) : QDateTime(date, QTime(hour, 0));
}

}

Memory::Memory(const QString &path, const Sources &sources, QObject *parent)
    : QObject(parent)
    , m_path(path)
    , m_sources(sources)
{
    if (!m_sources.items)
        m_sources.items = [] { return QList<Activities::Item>(); };
    if (!m_sources.activity)
        m_sources.activity = [] { return QString(); };
    if (!m_sources.appName) {
        m_sources.appName = [](const QString &id) {
            QString name = id.section(u'.', -1);
            return name.isEmpty() ? id : name.at(0).toUpper() + name.mid(1);
        };
    }
    if (!m_sources.now)
        m_sources.now = [] { return QDateTime::currentDateTime(); };

    m_sampleTimer.setSingleShot(true);
    m_sampleTimer.setInterval(SampleDelayMs);
    connect(&m_sampleTimer, &QTimer::timeout, this, &Memory::sample);
    m_periodic.setInterval(PeriodicMs);
    connect(&m_periodic, &QTimer::timeout, this, &Memory::sample);
    m_periodic.start();
    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(SaveDelayMs);
    connect(&m_saveTimer, &QTimer::timeout, this, &Memory::save);

    load();
    prune(now());
}

QString Memory::defaultRecentlyUsedPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + u"/recently-used.xbel"_s;
}

bool Memory::setKeepDays(int days)
{
    if (!isKeepDays(days))
        return false;
    if (days != m_keepDays) {
        m_keepDays = days;
        prune(now());
        save();
        emit changed();
    }
    return true;
}

void Memory::importRecentlyUsed()
{
    if (m_recentPath.isEmpty())
        return;
    const QFileInfo info(m_recentPath);
    if (!info.exists() || info.lastModified() == m_recentModified)
        return;
    m_recentModified = info.lastModified();
    const QDateTime when = now();
    // En pause : ce qui a été ouvert pendant ce temps ne sera jamais repris
    if (m_paused) {
        m_recentSeen = when;
        saveSoon();
        return;
    }
    QFile file(m_recentPath);
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QDateTime oldest = when.addDays(-m_keepDays);
    const QDateTime since = std::max(m_recentSeen, oldest);
    QDateTime newest = m_recentSeen;
    struct Seen {
        QString path;
        QDateTime at;
    };
    QList<Seen> found;
    QXmlStreamReader xml(&file);
    QString href;
    QDateTime at;
    while (!xml.atEnd()) {
        xml.readNext();
        const QString name = xml.name().toString();
        if (xml.isStartElement() && name == "bookmark"_L1) {
            href = xml.attributes().value(u"href"_s).toString();
            at = QDateTime::fromString(xml.attributes().value(u"visited"_s).toString(), Qt::ISODate);
            const QDateTime modified = QDateTime::fromString(xml.attributes().value(u"modified"_s).toString(), Qt::ISODate);
            if (!at.isValid() || modified > at)
                at = modified;
        } else if (xml.isStartElement() && name == "application"_L1) {
            // Chaque app y note quand elle a ouvert le fichier pour la dernière fois
            const QDateTime modified = QDateTime::fromString(xml.attributes().value(u"modified"_s).toString(), Qt::ISODate);
            if (modified > at)
                at = modified;
        } else if (xml.isEndElement() && name == "bookmark"_L1) {
            const QUrl url(href);
            if (url.isLocalFile() && at.isValid()) {
                at = at.toLocalTime();
                if (at > since && at <= when.addSecs(60))
                    found.append({ url.toLocalFile(), at });
            }
            href.clear();
            at = {};
        }
    }
    std::sort(found.begin(), found.end(), [](const Seen &a, const Seen &b) { return a.at < b.at; });
    for (const Seen &seen : std::as_const(found)) {
        const QFileInfo target(seen.path);
        newest = std::max(newest, seen.at);
        // Ce qui n'existe plus ne se retrouverait pas
        if (!target.exists())
            continue;
        see(target.isDir() ? u"folder"_s : u"file"_s, target.fileName(), target.absoluteFilePath(), seen.at,
            seen.at.secsTo(when) < 5 * 60);
    }
    if (newest != m_recentSeen || !found.isEmpty()) {
        m_recentSeen = newest;
        saveSoon();
        emit changed();
    }
}

Memory::~Memory()
{
    if (m_saveTimer.isActive())
        save();
}

QString Memory::defaultPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + u"/nashi/memory.json"_s;
}

QDateTime Memory::now() const
{
    return m_sources.now();
}

void Memory::setPaused(bool paused)
{
    if (m_paused == paused)
        return;
    m_paused = paused;
    save();
    emit changed();
}

void Memory::windowsChanged()
{
    if (!m_paused)
        m_sampleTimer.start();
}

void Memory::see(const QString &kind, const QString &title, const QString &target, const QDateTime &when,
                 bool now)
{
    if (target.isEmpty())
        return;
    const QDateTime recent = when.addSecs(-MergeMinutes * 60);
    for (qsizetype i = m_entries.size() - 1; i >= 0; --i) {
        Entry &entry = m_entries[i];
        if (entry.last < recent)
            continue;
        if (entry.kind == kind && entry.target == target) {
            entry.last = std::max(entry.last, when);
            if (!title.isEmpty())
                entry.title = title;
            return;
        }
    }
    // L'activité en cours ne vaut que pour ce qui se passe maintenant
    const QString activity = kind == "activity"_L1 || !now ? QString() : m_sources.activity();
    m_entries.append({ when, when, kind, title.isEmpty() ? target : title, target, activity });
}

void Memory::sample()
{
    importRecentlyUsed();
    if (m_paused)
        return;
    const QDateTime when = now();
    const QString activity = m_sources.activity();
    if (!activity.isEmpty())
        see(u"activity"_s, activity, activity, when);
    for (const Activities::Item &item : m_sources.items()) {
        if (item.kind == "web"_L1) {
            const QUrl url(item.url);
            if (url.scheme().startsWith("http"_L1))
                see(u"web"_s, item.title.isEmpty() ? url.host() : item.title, item.url, when);
            continue;
        }
        // Les fichiers et dossiers que l'app a reçus
        bool found = false;
        for (qsizetype i = 0; i < item.arguments.size(); ++i) {
            QString argument = item.arguments.at(i);
            if (argument == "--workdir"_L1 && i + 1 < item.arguments.size())
                argument = item.arguments.at(++i);
            if (argument.startsWith("file://"_L1))
                argument = QUrl(argument).toLocalFile();
            const QFileInfo info(argument);
            if (!info.isAbsolute() || !info.exists())
                continue;
            found = true;
            see(info.isDir() ? u"folder"_s : u"file"_s,
                info.fileName().isEmpty() ? info.absoluteFilePath() : info.fileName(),
                info.absoluteFilePath(), when);
        }
        if (!found)
            see(u"app"_s, m_sources.appName(item.app), item.app, when);
    }
    prune(when);
    saveSoon();
    emit changed();
}

void Memory::record(const QString &kind, const QString &title, const QString &target)
{
    if (m_paused)
        return;
    see(kind, title, target, now());
    saveSoon();
    emit changed();
}

QList<Memory::Entry> Memory::during(const QDateTime &from, const QDateTime &to) const
{
    QList<Entry> found;
    for (const Entry &entry : m_entries) {
        if ((!to.isValid() || entry.first < to) && (!from.isValid() || entry.last >= from))
            found.append(entry);
    }
    std::sort(found.begin(), found.end(), [](const Entry &a, const Entry &b) { return a.first < b.first; });
    return found;
}

QList<Memory::Entry> Memory::find(const QString &text, const QDateTime &from, const QDateTime &to) const
{
    const QStringList words = IntentEngine::fold(text).split(u' ', Qt::SkipEmptyParts);
    QList<Entry> found;
    for (const Entry &entry : during(from, to)) {
        const QString haystack = IntentEngine::fold(entry.title + u' ' + entry.target + u' ' + entry.activity);
        if (std::all_of(words.begin(), words.end(), [&haystack](const QString &word) { return haystack.contains(word); }))
            found.append(entry);
    }
    std::sort(found.begin(), found.end(), [](const Entry &a, const Entry &b) { return a.last > b.last; });
    return found;
}

int Memory::forget(const QDateTime &from, const QDateTime &to)
{
    const qsizetype before = m_entries.size();
    m_entries.removeIf([&](const Entry &entry) {
        return (!to.isValid() || entry.first < to) && (!from.isValid() || entry.last >= from);
    });
    const int removed = int(before - m_entries.size());
    save();
    emit changed();
    return removed;
}

void Memory::prune(const QDateTime &when)
{
    const QDateTime oldest = when.addDays(-m_keepDays);
    m_entries.removeIf([&oldest](const Entry &entry) { return entry.last < oldest; });
}

bool Memory::parseSpan(const QString &text, const QDateTime &now, Span *span, QString *rest)
{
    // IntentEngine::fold garde un caractère pour un : les positions
    // valent aussi dans le texte d'origine
    const QString folded = IntentEngine::fold(text);
    const QDate today = now.date();
    const QString lead = uR"((?:^|\s)(?:(?:de|du|le|depuis|pendant|durant|on|of|from|during|in)\s+|d')?)"_s;

    struct Found {
        QDateTime from;
        QDateTime to;
    };
    QRegularExpressionMatch match;
    std::optional<Found> found;

    static const QRegularExpression lastHours(
        uR"((?:la|les)\s+(?:(\d+)\s+)?dernieres?\s+(heures?|minutes?)|(?:the\s+)?(?:last|past)\s+(?:(\d+)\s+)?(hours?|minutes?))"_s);
    static const QRegularExpression ago(
        uR"(il\s+y\s+a\s+(\d+)\s+(heures?|jours?|minutes?)|(\d+)\s+(hours?|days?|minutes?)\s+ago)"_s);
    static const QRegularExpression weeks(
        uR"(la\s+semaine\s+derniere|last\s+week|cette\s+semaine|this\s+week)"_s);
    static const QRegularExpression thisPart(
        uR"(ce\s+matin|cet\s+apres[- ]midi|ce\s+soir|cette\s+nuit|this\s+(morning|afternoon|evening)|tonight)"_s);
    static const QRegularExpression day(
        u"(aujourd'hui|today|avant[- ]hier|the\\s+day\\s+before\\s+yesterday|hier|yesterday|"_s + weekdays()
        + uR"()(?:\s+(?:au\s+|a\s+|in\s+the\s+)?(matin|midi|apres[- ]midi|soir|soiree|nuit|morning|noon|afternoon|evening|night))?)"_s);

    auto search = [&](const QRegularExpression &pattern) {
        const QRegularExpression withLead(lead + u'(' + pattern.pattern() + uR"()(?=$|[\s,.;:!?]))"_s);
        match = withLead.match(folded);
        return match.hasMatch();
    };

    if (search(lastHours)) {
        const QString count = match.captured(2).isEmpty() ? match.captured(4) : match.captured(2);
        const QString unit = match.captured(3).isEmpty() ? match.captured(5) : match.captured(3);
        const int n = count.isEmpty() ? 1 : count.toInt();
        const qint64 seconds = unit.startsWith(u'm') ? n * 60LL : n * 3600LL;
        found = Found { now.addSecs(-seconds), now.addSecs(1) };
    } else if (search(ago)) {
        const int n = (match.captured(2).isEmpty() ? match.captured(4) : match.captured(2)).toInt();
        const QString unit = match.captured(3).isEmpty() ? match.captured(5) : match.captured(3);
        if (unit.startsWith(u'j') || unit.startsWith(u'd')) {
            const QDate date = today.addDays(-n);
            found = Found { QDateTime(date, QTime(0, 0)), QDateTime(date.addDays(1), QTime(0, 0)) };
        } else {
            const QDateTime centre = now.addSecs(unit.startsWith(u'm') ? -n * 60LL : -n * 3600LL);
            const qint64 margin = unit.startsWith(u'm') ? 15 * 60 : 3600;
            found = Found { centre.addSecs(-margin), centre.addSecs(margin) };
        }
    } else if (search(weeks)) {
        const QDate monday = today.addDays(1 - today.dayOfWeek());
        if (match.captured(1).contains("derniere"_L1) || match.captured(1).startsWith("last"_L1))
            found = Found { QDateTime(monday.addDays(-7), QTime(0, 0)), QDateTime(monday, QTime(0, 0)) };
        else
            found = Found { QDateTime(monday, QTime(0, 0)), now.addSecs(1) };
    } else if (search(thisPart)) {
        const QString words = match.captured(1);
        int from = 0;
        int to = 24;
        const QString part = words.contains("matin"_L1) || words.contains("morning"_L1) ? u"matin"_s
                           : words.contains("apres"_L1) || words.contains("afternoon"_L1) ? u"apres-midi"_s
                           : words.contains("nuit"_L1) ? u"nuit"_s : u"soir"_s;
        dayPart(part, &from, &to);
        found = Found { at(today, from), at(today, to) };
    } else if (search(day)) {
        const QString word = match.captured(2);
        QDate date = today;
        if (word == "hier"_L1 || word == "yesterday"_L1)
            date = today.addDays(-1);
        else if (word.startsWith("avant"_L1) || word.startsWith("the"_L1))
            date = today.addDays(-2);
        else if (const int wanted = weekday(word))
            date = today.addDays(-((today.dayOfWeek() - wanted + 7) % 7));
        int from = 0;
        int to = 24;
        if (dayPart(match.captured(3), &from, &to))
            found = Found { at(date, from), at(date, to) };
        else
            found = Found { QDateTime(date, QTime(0, 0)), QDateTime(date.addDays(1), QTime(0, 0)) };
    }

    if (!found)
        return false;
    if (span) {
        span->from = found->from;
        span->to = found->to;
        span->label = text.mid(match.capturedStart(1), match.capturedLength(1)).simplified();
    }
    if (rest) {
        QString left = text;
        left.remove(match.capturedStart(0), match.capturedLength(0));
        *rest = left.simplified();
    }
    return true;
}

QVariantMap Memory::rowFor(const Entry &entry, bool withDay) const
{
    const QLocale locale;
    const QString time = locale.toString(entry.first.time(), u"HH:mm"_s);
    const QString end = locale.toString(entry.last.time(), u"HH:mm"_s);
    QString when = entry.last.secsTo(entry.first) == 0 || time == end ? time : tr("%1–%2").arg(time, end);
    if (withDay)
        when = locale.toString(entry.first.date(), tr("dddd d MMMM")) + u' ' + when;

    QString what;
    QString kind;
    if (entry.kind == "file"_L1) {
        what = tr("Fichier");
        kind = u"file.path"_s;
    } else if (entry.kind == "download"_L1) {
        what = tr("Téléchargé");
        kind = u"file.path"_s;
    } else if (entry.kind == "folder"_L1) {
        what = tr("Dossier");
        kind = u"file.path"_s;
    } else if (entry.kind == "web"_L1) {
        what = tr("Page web");
        kind = u"web.open"_s;
    } else if (entry.kind == "activity"_L1) {
        what = tr("Activité");
        kind = u"activity.open"_s;
    } else {
        what = tr("App");
        kind = u"app.id"_s;
    }
    QString subtitle = tr("%1 · %2").arg(when, what);
    if (!entry.activity.isEmpty())
        subtitle = tr("%1 · %2").arg(subtitle, entry.activity);
    return row(entry.title, subtitle, kind, entry.target);
}

QVariantList Memory::answer(const Intent &intent) const
{
    const QDateTime current = now();
    QVariantList rows;
    if (intent.kind == "memory.when"_L1) {
        Span span;
        const QString asked = intent.value.simplified();
        if (asked.isEmpty()) {
            span = { QDateTime(current.date(), QTime(0, 0)), current.addSecs(1), tr("aujourd’hui") };
        } else if (!parseSpan(asked, current, &span)) {
            return { row(tr("Je ne situe pas « %1 »").arg(asked), tr("Essaie « hier », « mardi après-midi » ou « il y a 2 heures »")) };
        }
        const QList<Entry> entries = during(span.from, span.to);
        const bool withDay = span.from.daysTo(span.to) > 1;
        // Les plus longues d'abord quand il y en a trop, puis dans l'ordre du temps
        QList<Entry> shown = entries;
        if (shown.size() > MaxRows) {
            std::sort(shown.begin(), shown.end(), [](const Entry &a, const Entry &b) {
                return a.first.secsTo(a.last) > b.first.secsTo(b.last);
            });
            shown = shown.mid(0, MaxRows);
            std::sort(shown.begin(), shown.end(), [](const Entry &a, const Entry &b) { return a.first < b.first; });
        }
        for (const Entry &entry : shown)
            rows.append(rowFor(entry, withDay));
        if (rows.isEmpty()) {
            rows.append(row(tr("Rien en mémoire pour %1").arg(span.label),
                            m_paused ? tr("La mémoire est en pause. Dis « reprends la mémoire ».")
                                     : tr("Nashi ne retient que ce qui est ouvert pendant que tu travailles")));
        }
        return rows;
    }
    if (intent.kind == "memory.find"_L1) {
        Span span;
        QString wanted = intent.value.simplified();
        const bool timed = parseSpan(wanted, current, &span, &wanted);
        static const QRegularExpression filler(
            uR"(^(?:(?:le|la|les|l'|l’|mon|ma|mes|un|une|the|my|a|an)\s+)+|\s+(?:de|du|d'|d’|que|of|from|that)$)"_s,
            QRegularExpression::CaseInsensitiveOption);
        for (int i = 0; i < 3; ++i)
            wanted = wanted.remove(filler).simplified();
        // « fichier », « page », « dossier » : un genre plutôt qu'un mot à chercher
        QString kind;
        static const QList<std::pair<QString, QString>> kinds {
            { u"fichier"_s, u"file"_s }, { u"file"_s, u"file"_s }, { u"document"_s, u"file"_s },
            { u"dossier"_s, u"folder"_s }, { u"folder"_s, u"folder"_s },
            { u"page"_s, u"web"_s }, { u"site"_s, u"web"_s }, { u"activite"_s, u"activity"_s },
            { u"activity"_s, u"activity"_s }, { u"telechargement"_s, u"download"_s }, { u"download"_s, u"download"_s },
        };
        QStringList words = wanted.split(u' ', Qt::SkipEmptyParts);
        for (qsizetype i = words.size() - 1; i >= 0; --i) {
            const QString word = IntentEngine::fold(words.at(i));
            for (const auto &[name, value] : kinds) {
                if (word == name || word == name + u's') {
                    kind = value;
                    words.removeAt(i);
                    break;
                }
            }
        }
        const QList<Entry> found = find(words.join(u' '), timed ? span.from : QDateTime(), timed ? span.to : QDateTime());
        for (const Entry &entry : found) {
            if (!kind.isEmpty() && entry.kind != kind)
                continue;
            rows.append(rowFor(entry, true));
            if (rows.size() >= MaxRows)
                break;
        }
        if (rows.isEmpty())
            rows.append(row(tr("Je ne retrouve rien pour « %1 »").arg(intent.value.simplified()), tr("Mémoire")));
        return rows;
    }
    if (intent.kind == "memory.forget"_L1)
        return { row(tr("Oublier %1").arg(intent.value.simplified()), tr("Mémoire"), intent.kind, intent.value) };
    if (intent.kind == "memory.pause"_L1)
        return { row(tr("Ne plus rien retenir"), tr("Jusqu’à « reprends la mémoire »"), intent.kind) };
    if (intent.kind == "memory.resume"_L1)
        return { row(tr("Retenir de nouveau"), tr("Mémoire"), intent.kind) };
    return rows;
}

ActionResult Memory::runRequest(const Intent &intent)
{
    if (intent.kind == "memory.pause"_L1) {
        setPaused(true);
        return { tr("Je ne retiens plus rien. Dis « reprends la mémoire » quand tu veux.") };
    }
    if (intent.kind == "memory.resume"_L1) {
        setPaused(false);
        sample();
        return { tr("Je retiens de nouveau ce sur quoi tu travailles.") };
    }
    if (intent.kind == "memory.keep"_L1) {
        const int days = intent.value.toInt();
        if (!setKeepDays(days))
            return failure(tr("Je garde 7, 30, 90 ou 365 jours, pas « %1 ».").arg(intent.value));
        return { tr("Je garde ce que tu fais pendant %1 jours.").arg(days) };
    }
    if (intent.kind == "memory.forget"_L1) {
        const QString asked = intent.value.simplified();
        static const QRegularExpression everything(uR"(^(?:tout|everything|all|tout l'historique|mon historique|my history|toute la memoire|the whole memory)$)"_s);
        if (everything.match(IntentEngine::fold(asked)).hasMatch()) {
            forget();
            return { tr("J’ai tout oublié.") };
        }
        Span span;
        if (!parseSpan(asked, now(), &span))
            return failure(tr("Je ne situe pas « %1 ». Dis par exemple « oublie la dernière heure ».").arg(asked));
        const int count = forget(span.from, span.to);
        return { count == 0 ? tr("Je n’avais rien retenu pour %1.").arg(span.label)
                            : tr("J’ai oublié %1.").arg(span.label) };
    }
    QStringList lines;
    for (const QVariant &entry : answer(intent))
        lines.append(entry.toMap().value(u"title"_s).toString());
    return { lines.join(u'\n') };
}

void Memory::registerIn(NashiCore &core)
{
    Capability capability;
    capability.id = u"memory"_s;
    capability.title = tr("Mémoire");
    capability.kinds = { u"memory."_s };
    capability.sensitive = { u"memory.forget"_s };
    capability.question = [](const Intent &intent) {
        return tr("Oublier ce que j’ai retenu pour « %1 » ?").arg(intent.value.simplified());
    };
    capability.run = [this](const Intent &intent) { return runRequest(intent); };
    capability.answer = [this](const Intent &intent) { return answer(intent); };
    core.add(capability);
    core.watch(this, &Memory::changed);
}

void Memory::load()
{
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    m_paused = root.value(u"paused"_s).toBool();
    const int keep = root.value(u"keepDays"_s).toInt();
    if (isKeepDays(keep))
        m_keepDays = keep;
    m_recentSeen = QDateTime::fromString(root.value(u"recentSeen"_s).toString(), Qt::ISODate);
    for (const QJsonValue &value : root.value(u"entries"_s).toArray()) {
        const QJsonObject object = value.toObject();
        Entry entry {
            QDateTime::fromString(object.value(u"first"_s).toString(), Qt::ISODate),
            QDateTime::fromString(object.value(u"last"_s).toString(), Qt::ISODate),
            object.value(u"kind"_s).toString(),
            object.value(u"title"_s).toString(),
            object.value(u"target"_s).toString(),
            object.value(u"activity"_s).toString(),
        };
        if (entry.first.isValid() && entry.last.isValid() && !entry.target.isEmpty())
            m_entries.append(entry);
    }
}

void Memory::saveSoon()
{
    if (!m_saveTimer.isActive())
        m_saveTimer.start();
}

void Memory::save()
{
    m_saveTimer.stop();
    QJsonArray entries;
    for (const Entry &entry : std::as_const(m_entries)) {
        QJsonObject object {
            { u"first"_s, entry.first.toString(Qt::ISODate) },
            { u"last"_s, entry.last.toString(Qt::ISODate) },
            { u"kind"_s, entry.kind },
            { u"title"_s, entry.title },
            { u"target"_s, entry.target },
        };
        if (!entry.activity.isEmpty())
            object.insert(u"activity"_s, entry.activity);
        entries.append(object);
    }
    QJsonObject root { { u"paused"_s, m_paused }, { u"keepDays"_s, m_keepDays }, { u"entries"_s, entries } };
    if (m_recentSeen.isValid())
        root.insert(u"recentSeen"_s, m_recentSeen.toString(Qt::ISODate));
    QDir().mkpath(QFileInfo(m_path).absolutePath());
    QSaveFile file(m_path);
    // Personne d'autre ne lit ce qu'on a fait
    if (!file.open(QIODevice::WriteOnly))
        return;
    file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    file.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    file.commit();
}

}
