#include "eventstore.h"

#include <QColor>
#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QSaveFile>
#include <QSet>
#include <QTime>
#include <QUuid>

#include <algorithm>

EventStore::EventStore(const QString &path, QObject *parent)
    : QObject(parent)
    , m_path(path)
{
    load();
}

// Un fichier illisible n'est jamais écrasé : load() échoue et les
// écritures sont refusées tant qu'il n'est pas réparé.
bool EventStore::load()
{
    m_error.clear();
    QFile file(m_path);
    if (!file.exists()) {
        m_events = {};
        return true;
    }
    if (file.open(QIODevice::ReadOnly)) {
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
        if (document.isArray()) {
            m_events = document.array();
            return true;
        }
    }
    m_events = {};
    m_error = tr("Impossible de lire les événements (%1).").arg(m_path);
    return false;
}

bool EventStore::write(const QJsonArray &events)
{
    QSaveFile file(m_path);
    const QByteArray data = QJsonDocument(events).toJson();
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit()) {
        m_error = tr("Impossible d’enregistrer : %1").arg(file.errorString());
        return false;
    }
    m_events = events;
    return true;
}

void EventStore::notify()
{
    ++m_revision;
    emit changed();
}

void EventStore::reload()
{
    load();
    notify();
}

QVariantList EventStore::eventsOn(const QString &date) const
{
    QVariantList result;
    for (const QJsonValue &value : m_events) {
        const QJsonObject event = value.toObject();
        if (event.value(QLatin1String("date")).toString() == date)
            result.append(event.toVariantMap());
    }
    std::stable_sort(result.begin(), result.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(QStringLiteral("time")).toString()
            < b.toMap().value(QStringLiteral("time")).toString();
    });
    return result;
}

QStringList EventStore::datesInMonth(const QString &month) const
{
    QStringList dates;
    for (const QJsonValue &value : m_events) {
        const QString date = value.toObject().value(QLatin1String("date")).toString();
        if (date.startsWith(month + QLatin1Char('-')) && !dates.contains(date))
            dates.append(date);
    }
    dates.sort();
    return dates;
}

bool EventStore::save(const QVariantMap &event)
{
    const QString title = event.value(QStringLiteral("title")).toString().trimmed();
    const QString date = event.value(QStringLiteral("date")).toString();
    const QString time = event.value(QStringLiteral("time")).toString();
    const QColor color(event.value(QStringLiteral("color")).toString());
    if (title.isEmpty() || !QDate::fromString(date, Qt::ISODate).isValid()
        || (!time.isEmpty() && !QTime::fromString(time, QStringLiteral("HH:mm")).isValid())) {
        m_error = tr("Titre, date ou heure invalide.");
        notify();
        return false;
    }

    QString id = event.value(QStringLiteral("id")).toString();
    if (id.isEmpty())
        id = QUuid::createUuid().toString(QUuid::WithoutBraces);

    const QJsonObject object{
        { QStringLiteral("id"), id },
        { QStringLiteral("title"), title },
        { QStringLiteral("date"), date },
        { QStringLiteral("time"), time },
        { QStringLiteral("color"), color.isValid() ? color.name() : QStringLiteral("#b7a8ff") },
        { QStringLiteral("note"), event.value(QStringLiteral("note")).toString().trimmed() },
    };

    // Relire avant d'écrire : une autre fenêtre a pu modifier le fichier
    QDir().mkpath(QFileInfo(m_path).absolutePath());
    QLockFile lock(m_path + QStringLiteral(".lock"));
    bool ok = lock.tryLock(2000);
    if (!ok)
        m_error = tr("Impossible d’enregistrer : fichier occupé.");
    if (ok && (ok = load())) {
        QJsonArray events = m_events;
        qsizetype index = 0;
        while (index < events.size() && events.at(index).toObject().value(QLatin1String("id")).toString() != id)
            ++index;
        if (index < events.size())
            events.replace(index, object);
        else
            events.append(object);
        ok = write(events);
    }
    notify();
    return ok;
}

bool EventStore::remove(const QString &id)
{
    QLockFile lock(m_path + QStringLiteral(".lock"));
    bool ok = lock.tryLock(2000);
    if (!ok)
        m_error = tr("Impossible de supprimer : fichier occupé.");
    if (ok && (ok = load())) {
        QJsonArray events;
        for (const QJsonValue &value : std::as_const(m_events)) {
            if (value.toObject().value(QLatin1String("id")).toString() != id)
                events.append(value);
        }
        ok = write(events);
    }
    notify();
    return ok;
}

bool EventStore::importEvents(const QVariantList &events, const QDate &from)
{
    const auto seriesOf = [](const QString &id) { return id.left(id.lastIndexOf(QLatin1Char(':')) + 1); };
    QSet<QString> imported;
    QSet<QString> series;
    for (const QVariant &value : events) {
        const QString id = value.toMap().value(QStringLiteral("id")).toString();
        imported.insert(id);
        series.insert(seriesOf(id));
    }

    QLockFile lock(m_path + QStringLiteral(".lock"));
    bool ok = QDir().mkpath(QFileInfo(m_path).path()) && lock.tryLock(2000);
    if (!ok)
        m_error = tr("Impossible d’enregistrer : fichier occupé.");
    if (ok && (ok = load())) {
        QJsonArray result;
        QHash<QString, QString> colors;
        const QString limit = from.toString(Qt::ISODate);
        for (const QJsonValue &value : std::as_const(m_events)) {
            const QJsonObject event = value.toObject();
            const QString id = event.value(QLatin1String("id")).toString();
            const bool known = id.startsWith(QLatin1String("ics:")) && series.contains(seriesOf(id));
            if (imported.contains(id))
                colors.insert(id, event.value(QLatin1String("color")).toString());
            else if (!known || event.value(QLatin1String("date")).toString() < limit)
                result.append(event);
        }
        for (const QVariant &value : events) {
            QJsonObject event = QJsonObject::fromVariantMap(value.toMap());
            event.insert(QLatin1String("color"), colors.value(event.value(QLatin1String("id")).toString(),
                                                              QStringLiteral("#b7a8ff")));
            result.append(event);
        }
        ok = write(result);
    }
    notify();
    return ok;
}
