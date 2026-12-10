#include "reminders.h"

#include "intentengine.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QRegularExpression>
#include <QSaveFile>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

// Un an : au-delà, c'est l'affaire du calendrier
constexpr int MaxDays = 366;

// Retire la première expression trouvée dans le texte (les motifs sont
// cherchés sans accents, aux mêmes positions)
QRegularExpressionMatch take(QString &text, const QString &pattern)
{
    const QRegularExpression expression(pattern, QRegularExpression::UseUnicodePropertiesOption);
    const QRegularExpressionMatch found = expression.match(IntentEngine::fold(text));
    if (found.hasMatch())
        text.replace(found.capturedStart(), found.capturedLength(), u" "_s);
    return found;
}

}

Reminders::Reminders(const QString &directory)
    : m_path(directory + u"/reminders.json"_s)
{
}

Reminders::Reminder Reminders::parse(const QString &request, const QDateTime &now)
{
    Reminder result;
    QString text = request.simplified();

    const QRegularExpressionMatch delay = take(text,
        u"\\b(?:dans|in) +(?:(\\d{1,4}) *|(une?|an?|one) +)(minutes?|mins?|mn|heures?|hours?|h|jours?|days?)\\b"_s);
    if (delay.hasMatch()) {
        const int count = delay.captured(1).isEmpty() ? 1 : delay.captured(1).toInt();
        const QChar unit = delay.captured(3).at(0);
        result.when = unit == u'm' ? now.addSecs(count * 60)
            : unit == u'h' ? now.addSecs(count * 3600) : now.addDays(count);
    } else if (take(text, u"\\b(?:dans une demi[- ]heure|in half an hour)\\b"_s).hasMatch()) {
        result.when = now.addSecs(30 * 60);
    } else {
        const bool tomorrow = take(text, u"\\b(?:demain|tomorrow)\\b"_s).hasMatch();
        int hour = -1;
        int minute = 0;
        const QRegularExpressionMatch clock = take(text,
            u"(?:\\b(?:a|vers|at) +)?\\b(\\d{1,2}) *(?:(?:h|:|heures?\\b) *(\\d{2})? *(am|pm)?|(am|pm))(?![\\p{L}\\d])"_s);
        if (clock.hasMatch()) {
            hour = clock.captured(1).toInt();
            minute = clock.captured(2).toInt();
            const QString half = clock.captured(3) + clock.captured(4);
            if (!half.isEmpty())
                hour = hour % 12 + (half == "pm"_L1 ? 12 : 0);
        } else {
            const QRegularExpressionMatch word = take(text, u"\\b(?:a|at) +(midi|noon|minuit|midnight)\\b"_s);
            if (word.hasMatch())
                hour = word.captured(1) == "midi"_L1 || word.captured(1) == "noon"_L1 ? 12 : 0;
        }
        const QTime time(hour, minute);
        if (time.isValid()) {
            result.when = QDateTime(now.date().addDays(tomorrow ? 1 : 0), time);
            // L'heure est passée : c'est pour demain
            if (result.when <= now)
                result.when = result.when.addDays(1);
        }
    }
    if (result.when.isValid() && (result.when <= now || now.daysTo(result.when) > MaxDays))
        result.when = {};

    result.text = text.simplified();
    take(result.text, u"^(?:de |d'|d’|que |to |that |about )"_s);
    result.text = result.text.simplified();
    return result;
}

bool Reminders::read(QList<Reminder> *reminders)
{
    reminders->clear();
    m_error.clear();
    QFile file(m_path);
    if (!file.exists())
        return true;
    const QJsonDocument document = file.open(QIODevice::ReadOnly)
        ? QJsonDocument::fromJson(file.readAll()) : QJsonDocument();
    // Un fichier illisible n'est jamais écrasé
    if (!document.isObject()) {
        m_error = tr("Fichier illisible, conservé intact : %1").arg(m_path);
        return false;
    }
    for (const QJsonValue &value : document.object().value("reminders"_L1).toArray()) {
        const QJsonObject object = value.toObject();
        const Reminder reminder { QDateTime::fromString(object.value("when"_L1).toString(), Qt::ISODate),
            object.value("text"_L1).toString() };
        if (reminder.when.isValid() && !reminder.text.isEmpty())
            reminders->append(reminder);
    }
    std::stable_sort(reminders->begin(), reminders->end(),
        [](const Reminder &a, const Reminder &b) { return a.when < b.when; });
    return true;
}

bool Reminders::write(const QList<Reminder> &reminders)
{
    QJsonArray array;
    for (const Reminder &reminder : reminders) {
        array.append(QJsonObject { { u"when"_s, reminder.when.toUTC().toString(Qt::ISODate) },
            { u"text"_s, reminder.text } });
    }
    QSaveFile file(m_path);
    if (file.open(QIODevice::WriteOnly)) {
        file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
        file.write(QJsonDocument(QJsonObject { { u"reminders"_s, array } }).toJson());
        if (file.commit())
            return true;
    }
    m_error = tr("Sauvegarde impossible : %1").arg(m_path);
    return false;
}

bool Reminders::list(QList<Reminder> *reminders)
{
    return read(reminders);
}

bool Reminders::add(const Reminder &reminder)
{
    QDir().mkpath(QFileInfo(m_path).absolutePath());
    QLockFile lock(m_path + u".lock"_s);
    QList<Reminder> reminders;
    if (!lock.tryLock(2000)) {
        m_error = tr("Sauvegarde impossible : %1").arg(m_path);
        return false;
    }
    if (!read(&reminders))
        return false;
    if (reminders.size() >= MaxReminders) {
        m_error = tr("Trop de rappels en attente. Annule-en un d’abord.");
        return false;
    }
    reminders.append(reminder);
    return write(reminders);
}

bool Reminders::removeAt(int index, Reminder *removed)
{
    QLockFile lock(m_path + u".lock"_s);
    QList<Reminder> reminders;
    const bool ok = lock.tryLock(2000) && read(&reminders) && index >= 0 && index < reminders.size();
    if (!ok) {
        m_error = tr("Ce rappel n’existe pas.");
        return false;
    }
    *removed = reminders.takeAt(index);
    return write(reminders);
}

bool Reminders::remove(const Reminder &reminder)
{
    QLockFile lock(m_path + u".lock"_s);
    QList<Reminder> reminders;
    if (!lock.tryLock(2000) || !read(&reminders)) {
        if (m_error.isEmpty())
            m_error = tr("Sauvegarde impossible : %1").arg(m_path);
        return false;
    }
    for (qsizetype i = 0; i < reminders.size(); ++i) {
        if (reminders.at(i).text == reminder.text
            && reminders.at(i).when.toSecsSinceEpoch() == reminder.when.toSecsSinceEpoch()) {
            reminders.removeAt(i);
            return write(reminders);
        }
    }
    return true;
}

QList<Reminders::Reminder> Reminders::takeDue(const QDateTime &now)
{
    if (!QFile::exists(m_path))
        return {};
    QLockFile lock(m_path + u".lock"_s);
    QList<Reminder> reminders;
    if (!lock.tryLock(500) || !read(&reminders))
        return {};
    QList<Reminder> due;
    while (!reminders.isEmpty() && reminders.first().when <= now)
        due.append(reminders.takeFirst());
    // Non enregistré : on réessaiera, plutôt que de répéter sans fin
    if (!due.isEmpty() && !write(reminders))
        return {};
    return due;
}
