#include "icsimport.h"

#include <KCalendarCore/ICalFormat>
#include <KCalendarCore/MemoryCalendar>
#include <KCalendarCore/OccurrenceIterator>

#include <QCryptographicHash>
#include <QFile>
#include <QTimeZone>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

constexpr qint64 maximumSize = 10 * 1024 * 1024;
constexpr int maximumEvents = 20000;
// Un événement sur plusieurs journées entières en occupe une par jour
constexpr int maximumDays = 62;

// « ics:<série>: » commun à tous les événements d'un même identifiant
QString series(const QString &uid)
{
    const QByteArray hash = QCryptographicHash::hash(uid.toUtf8(), QCryptographicHash::Sha1);
    return u"ics:"_s + QString::fromLatin1(hash.toHex().left(16)) + u':';
}

// `key` distingue les occurrences d'une série ; vide pour un événement seul
void append(QVariantList &events, const KCalendarCore::Incidence::Ptr &event,
            const QDateTime &start, const QDateTime &end, const QString &key)
{
    if (event->status() == KCalendarCore::Incidence::StatusCanceled || !start.isValid())
        return;

    QString title = event->summary().simplified();
    if (title.isEmpty())
        title = IcsImport::tr("(sans titre)");
    // Le lieu puis la description, l'un ou l'autre pouvant manquer
    const QString note = (event->location().trimmed() + u'\n' + event->description().trimmed())
                             .trimmed()
                             .left(2000);

    // Une journée entière est une date : la convertir la décalerait
    const bool allDay = event->allDay();
    const QDateTime local = allDay ? start : start.toLocalTime();
    int days = 1;
    if (allDay && end.isValid())
        days = std::clamp(int(start.date().daysTo(end.date())) + 1, 1, maximumDays);

    for (int day = 0; day < days && events.size() < maximumEvents; ++day) {
        events.append(QVariantMap {
            { u"id"_s, series(event->uid()) + key + (day > 0 ? u"+%1"_s.arg(day) : QString()) },
            { u"title"_s, title },
            { u"date"_s, local.date().addDays(day).toString(Qt::ISODate) },
            { u"time"_s, allDay ? QString() : local.time().toString(u"HH:mm"_s) },
            { u"note"_s, note },
        });
    }
}

}

IcsImport::IcsImport(EventStore *store, QObject *parent)
    : QObject(parent)
    , m_store(store)
{
}

QVariantMap IcsImport::read(const QUrl &url, const QDate &today)
{
    m_events.clear();
    const auto failure = [](const QString &message) {
        return QVariantMap { { u"error"_s, message }, { u"count"_s, 0 } };
    };

    QFile file(url.toLocalFile());
    if (!url.isLocalFile() || !file.open(QIODevice::ReadOnly))
        return failure(tr("Impossible de lire ce fichier."));
    if (file.size() > maximumSize)
        return failure(tr("Ce fichier est trop gros pour être un agenda."));

    const KCalendarCore::MemoryCalendar::Ptr calendar(
        new KCalendarCore::MemoryCalendar(QTimeZone::systemTimeZone()));
    KCalendarCore::ICalFormat format;
    if (!format.fromRawString(calendar, file.readAll()))
        return failure(tr("Ce n’est pas un agenda au format .ics."));

    const QDateTime from = today.addYears(-1).startOfDay();
    const QDateTime to = today.addYears(2).endOfDay();
    const auto all = calendar->rawEvents();
    for (const KCalendarCore::Event::Ptr &event : all) {
        if (event->hasRecurrenceId()) {
            // Une exception est rendue avec sa série ; sans série, telle quelle
            if (!calendar->event(event->uid()))
                append(m_events, event, event->dtStart(), event->dtEnd(),
                       event->recurrenceId().toUTC().toString(u"yyyyMMddTHHmm"_s));
            continue;
        }
        if (!event->recurs()) {
            append(m_events, event, event->dtStart(), event->dtEnd(), QString());
            continue;
        }
        KCalendarCore::OccurrenceIterator it(*calendar, event, from, to);
        while (it.hasNext() && m_events.size() < maximumEvents) {
            it.next();
            const auto incidence = it.incidence();
            // Une occurrence déplacée garde la clé de sa place d'origine
            const QDateTime origin = incidence->hasRecurrenceId() ? incidence->recurrenceId()
                                                                  : it.occurrenceStartDate();
            append(m_events, incidence, it.occurrenceStartDate(), it.occurrenceEndDate(),
                   origin.toUTC().toString(u"yyyyMMddTHHmm"_s));
        }
    }

    if (m_events.isEmpty())
        return failure(tr("Aucun événement à importer dans ce fichier."));
    QString first;
    for (const QVariant &event : std::as_const(m_events)) {
        const QString date = event.toMap().value(u"date"_s).toString();
        if (first.isEmpty() || date < first)
            first = date;
    }
    return { { u"error"_s, QString() }, { u"count"_s, int(m_events.size()) }, { u"first"_s, first } };
}

bool IcsImport::apply()
{
    if (m_events.isEmpty())
        return false;
    const bool ok = m_store->importEvents(m_events, QDate::currentDate().addYears(-1));
    if (ok)
        m_events.clear();
    return ok;
}
