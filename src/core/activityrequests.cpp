#include "activities.h"

// Ce qu'on demande aux activités, depuis la ligne ou par Airi : en commencer une,
// la reprendre, la renommer, l'oublier ; et ce que la ligne répond

#include "openstate.h"
#include "intentengine.h"
#include "language.h"

#include <QLocale>
#include <QRegularExpression>

using namespace Qt::StringLiterals;

namespace Core {

namespace {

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

}
