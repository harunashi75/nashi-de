#include "journal.h"

#include "language.h"
#include "memory.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace Core {

namespace {

constexpr int SaveDelayMs = 5 * 1000;
constexpr int MaxEntries = 2000;

}

Journal::Journal(const QString &path, std::function<QDateTime()> now, QObject *parent)
    : QObject(parent)
    , m_path(path)
    , m_now(std::move(now))
{
    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(SaveDelayMs);
    connect(&m_saveTimer, &QTimer::timeout, this, &Journal::save);
    // L'écran se retraduit avec la langue de Nashi ; le fichier ne change pas
    connect(Nashi::LanguageNotifier::instance(), &Nashi::LanguageNotifier::changed, this, [this] {
        ++m_revision;
        emit changed();
    });
    load();
}

Journal::~Journal()
{
    if (m_saveTimer.isActive())
        save();
}

QString Journal::defaultPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + u"/nashi/journal.json"_s;
}

const Journal::Entry *Journal::entry(qint64 id) const
{
    for (const Entry &entry : m_entries) {
        if (entry.id == id)
            return &entry;
    }
    return nullptr;
}

qint64 Journal::record(Entry entry)
{
    entry.id = m_next++;
    if (entry.language.isEmpty())
        entry.language = currentLanguage();
    if (!entry.time.isValid())
        entry.time = now();
    m_entries.append(entry);
    // Oublié après 30 jours, et jamais plus que de raison
    const QDateTime oldest = now().addDays(-KeepDays);
    while (!m_entries.isEmpty() && (m_entries.first().time < oldest || m_entries.size() > MaxEntries))
        m_entries.removeFirst();
    touch();
    return entry.id;
}

void Journal::setWhat(qint64 id, const QString &what)
{
    for (Entry &entry : m_entries) {
        if (entry.id == id && entry.what != what) {
            entry.what = what;
            touch();
        }
    }
}

void Journal::markUndone(qint64 id)
{
    for (Entry &entry : m_entries) {
        if (entry.id == id && !entry.undone) {
            entry.undone = true;
            touch();
        }
    }
}

QVariantList Journal::between(const QDateTime &from, const QDateTime &to) const
{
    const QDateTime start = from.isValid() ? from : now().date().startOfDay();
    const QDateTime end = to.isValid() ? to : start.date().addDays(1).startOfDay();
    QVariantList list;
    for (const Entry &entry : m_entries) {
        if (entry.time < start || entry.time >= end)
            continue;
        list.append(QVariantMap {
            { u"id"_s, entry.id },
            { u"time"_s, entry.time.toString(u"HH:mm"_s) },
            { u"who"_s, whoText(entry) },
            { u"what"_s, whatText(entry) },
            { u"why"_s, whyText(entry) },
            { u"undoable"_s, !entry.undoKind.isEmpty() && !entry.undone && !entry.refused },
            { u"undone"_s, entry.undone },
            { u"refused"_s, entry.refused },
        });
    }
    return list;
}

QString Journal::heading() const
{
    // Recalculé : dans la langue de l'écran, même après un changement
    QDateTime from, to;
    QString label;
    return span(m_headingRequest, &from, &to, &label) ? label : tr("aujourd’hui");
}

// « hier », « mardi », « ce matin » : comme la mémoire ; rien : aujourd'hui
bool Journal::span(const QString &text, QDateTime *from, QDateTime *to, QString *label) const
{
    if (text.trimmed().isEmpty()) {
        *from = now().date().startOfDay();
        *to = from->addDays(1);
        *label = tr("aujourd’hui");
        return true;
    }
    Memory::Span found;
    if (!Memory::parseSpan(text, now(), &found))
        return false;
    *from = found.from;
    *to = found.to;
    *label = found.label;
    return true;
}

void Journal::registerIn(NashiCore &core)
{
    Capability capability;
    capability.id = u"journal"_s;
    capability.title = tr("Journal de confiance");
    capability.kinds = { u"journal.show"_s };
    capability.answer = [this](const Intent &intent) {
        QDateTime from, to;
        QString label;
        if (!span(intent.value, &from, &to, &label)) {
            return QVariantList { QVariantMap {
                { u"glyph"_s, u"action-run"_s }, { u"title"_s, tr("Je ne situe pas « %1 »").arg(intent.value) },
                { u"subtitle"_s, tr("Journal") }, { u"kind"_s, QString() }, { u"value"_s, QString() },
                { u"ui"_s, QString() } } };
        }
        const QVariantList shown = between(from, to);
        const QString last = shown.isEmpty() ? QString()
            : shown.last().toMap().value(u"who"_s).toString() + u' ' + shown.last().toMap().value(u"what"_s).toString();
        return QVariantList { QVariantMap {
            { u"glyph"_s, u"action-run"_s },
            { u"title"_s, tr("Ce qui a été fait pour toi, %1").arg(label) },
            { u"subtitle"_s, shown.isEmpty() ? tr("rien") : tr("%n action(s) · %1", nullptr, int(shown.size())).arg(last) },
            { u"kind"_s, QString() },
            { u"value"_s, QString() },
            { u"ui"_s, u"journal:"_s + intent.value },
        } };
    };
    // Demandé à Airi : l'écran s'ouvre, et elle le résume
    capability.run = [this](const Intent &intent) {
        QDateTime from, to;
        QString label;
        if (!span(intent.value, &from, &to, &label)) {
            ActionResult result { tr("Je ne situe pas « %1 ». Dis par exemple « qu’as-tu fait hier ».").arg(intent.value) };
            result.failed = true;
            return result;
        }
        m_headingRequest = intent.value;
        emit shown(from, to);
        const QVariantList list = between(from, to);
        if (list.isEmpty())
            return ActionResult { tr("Rien n’a été fait pour toi %1.").arg(label) };
        QStringList lines;
        for (const QVariant &entry : list) {
            const QVariantMap map = entry.toMap();
            lines.append(u"%1 · %2 %3"_s.arg(map.value(u"time"_s).toString(), map.value(u"who"_s).toString(),
                                              map.value(u"what"_s).toString()));
        }
        return ActionResult { lines.join(u'\n') };
    };
    core.add(capability);
    core.watch(this, &Journal::changed);
}

void Journal::touch()
{
    ++m_revision;
    emit changed();
    saveSoon();
}

void Journal::load()
{
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonArray array = QJsonDocument::fromJson(file.readAll()).object().value(u"entries"_s).toArray();
    const QDateTime oldest = now().addDays(-KeepDays);
    for (const QJsonValue &value : array) {
        const QJsonObject object = value.toObject();
        Entry entry;
        entry.time = QDateTime::fromString(object.value(u"time"_s).toString(), Qt::ISODate);
        entry.who = object.value(u"who"_s).toString();
        entry.what = object.value(u"what"_s).toString();
        entry.why = object.value(u"why"_s).toString();
        entry.kind = object.value(u"kind"_s).toString();
        entry.value = object.value(u"value"_s).toString();
        entry.subject = object.value(u"subject"_s).toString();
        entry.language = object.value(u"language"_s).toString();
        entry.undoKind = object.value(u"undoKind"_s).toString();
        entry.undoValue = object.value(u"undoValue"_s).toString();
        entry.undone = object.value(u"undone"_s).toBool();
        entry.refused = object.value(u"refused"_s).toBool();
        if (!entry.time.isValid() || entry.time < oldest)
            continue;
        entry.id = m_next++;
        m_entries.append(entry);
    }
}

void Journal::saveSoon()
{
    if (!m_saveTimer.isActive())
        m_saveTimer.start();
}

void Journal::save()
{
    m_saveTimer.stop();
    QJsonArray array;
    for (const Entry &entry : std::as_const(m_entries)) {
        QJsonObject object {
            { u"time"_s, entry.time.toString(Qt::ISODate) },
            { u"who"_s, entry.who },
            { u"what"_s, entry.what },
            { u"kind"_s, entry.kind },
        };
        if (!entry.why.isEmpty())
            object.insert(u"why"_s, entry.why);
        if (!entry.value.isEmpty())
            object.insert(u"value"_s, entry.value);
        if (!entry.subject.isEmpty())
            object.insert(u"subject"_s, entry.subject);
        if (!entry.language.isEmpty())
            object.insert(u"language"_s, entry.language);
        if (!entry.undoKind.isEmpty()) {
            object.insert(u"undoKind"_s, entry.undoKind);
            object.insert(u"undoValue"_s, entry.undoValue);
        }
        if (entry.undone)
            object.insert(u"undone"_s, true);
        if (entry.refused)
            object.insert(u"refused"_s, true);
        array.append(object);
    }
    QDir().mkpath(QFileInfo(m_path).absolutePath());
    QSaveFile file(m_path);
    if (!file.open(QIODevice::WriteOnly))
        return;
    // Personne d'autre ne lit ce qui a été fait pour toi
    file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    file.write(QJsonDocument(QJsonObject { { u"entries"_s, array } }).toJson(QJsonDocument::Compact));
    file.commit();
}

}
