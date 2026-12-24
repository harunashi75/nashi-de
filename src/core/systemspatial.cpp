// Nashi Spatial : placer, endormir et réveiller les surfaces
#include "systemcapabilities.h"

#include "systemcommon.h"

using namespace Qt::StringLiterals;

namespace Core {

// « spatial.<action> » : <action> est suivi de « .id » après un choix
ActionResult SystemCapabilities::surface(QString action, const QString &value)
{
    const bool chosen = action.endsWith(".id"_L1);
    if (chosen)
        action.chop(3);
    // Une surface endormie, choisie dans la liste ou par « annule »
    if (chosen && action == "restore"_L1 && value.startsWith("asleep:"_L1))
        return wakeSurface(value.mid(7));
    // « ramène X » : X dort et n'a pas de fenêtre de côté à ramener
    if (!chosen && action == "restore"_L1 && !value.isEmpty()) {
        const QVariantList asleep = asleepMatching(value);
        bool aside = false;
        for (const KService::Ptr &service : matching(value)) {
            for (const QVariant &entry : m_controls.windows ? m_controls.windows() : QVariantList()) {
                const QVariantMap window = entry.toMap();
                aside = aside || (window.value(u"minimized"_s).toBool()
                                  && window.value(u"desktopFileName"_s).toString() == service->desktopEntryName());
            }
        }
        if (asleep.size() == 1 && !aside)
            return wakeSurface(asleep.first().toMap().value(u"key"_s).toString());
        if (asleep.size() > 1 && !aside) {
            ActionResult result { tr("Plusieurs surfaces en hibernation correspondent. Laquelle ?") };
            result.choiceKind = u"spatial.restore.id"_s;
            for (const QVariant &entry : asleep.mid(0, 6)) {
                const QVariantMap surface = entry.toMap();
                result.choices.append({ u"asleep:"_s + surface.value(u"key"_s).toString(),
                                        surface.value(u"title"_s).toString() });
            }
            return result;
        }
    }

    QString desktopId = chosen ? value : QString();
    if (!chosen && !value.isEmpty()) {
        KService::List running;
        for (const KService::Ptr &service : matching(value)) {
            if (m_controls.countWindows && m_controls.countWindows(service->desktopEntryName()) > 0)
                running.append(service);
        }
        // Une page Web ou une fenêtre sans application : par son titre
        if (running.isEmpty()) {
            const auto byTitle = windowsByTitle(value);
            if (byTitle.size() == 1) {
                desktopId = byTitle.first().first;
            } else if (byTitle.size() > 1) {
                ActionResult result { tr("Plusieurs applications correspondent. Laquelle ?") };
                result.choiceKind = u"spatial."_s + action + u".id"_s;
                for (const auto &[id, title] : byTitle.mid(0, 6))
                    result.choices.append({ id, title });
                return result;
            }
        }
        if (running.isEmpty() && desktopId.isEmpty())
            return failure(tr("Je ne vois pas « %1 » parmi les applications ouvertes.").arg(value));
        if (running.size() > 1) {
            ActionResult result { tr("Plusieurs applications correspondent. Laquelle ?") };
            result.choiceKind = u"spatial."_s + action + u".id"_s;
            for (const KService::Ptr &service : running.mid(0, 6))
                result.choices.append({ service->desktopEntryName(), service->name() });
            return result;
        }
        if (!running.isEmpty())
            desktopId = running.first()->desktopEntryName();
    }

    if (action == "hibernate"_L1)
        return hibernateSurface(desktopId);
    if (!m_controls.surfaceAction)
        return failure(tr("Le bureau Nashi ne répond pas : je ne vois pas les fenêtres."));
    switch (m_controls.surfaceAction(action, desktopId)) {
    case 1: {
        ActionResult result { tr("C’est fait.") };
        // Ce qui remet les choses comme avant, quand ça existe
        static const QHash<QString, QString> opposite {
            { u"dormant"_s, u"restore"_s }, { u"restore"_s, u"dormant"_s },
            { u"larger"_s, u"smaller"_s }, { u"smaller"_s, u"larger"_s },
            { u"lock"_s, u"unlock"_s }, { u"unlock"_s, u"lock"_s },
            { u"focus"_s, u"coexist"_s },
        };
        const bool global = action == "coexist"_L1 || action == "lock"_L1 || action == "unlock"_L1;
        const bool undoable = opposite.contains(action)
            && (action != "focus"_L1 || (m_controls.spatialEnabled && m_controls.spatialEnabled()));
        if (undoable) {
            const QString back = opposite.value(action);
            const bool backGlobal = back == "coexist"_L1 || back == "lock"_L1 || back == "unlock"_L1;
            result.undoKind = u"spatial."_s + back + (backGlobal ? QString() : u".id"_s);
            result.undoValue = backGlobal || global ? QString() : desktopId;
        }
        return result;
    }
    case 2:
        return failure(tr("Pour ça, active Nashi Spatial (Meta+Maj+E)."));
    case 3:
        return failure(tr("Je ne peux pas : disposition verrouillée, limite atteinte ou fenêtre non disposée."));
    default:
        return failure(tr("Je ne vois pas cette application parmi les applications ouvertes."));
    }
}

// « appelle cet espace travail »
ActionResult SystemCapabilities::space(const Intent &intent)
{
    if (!m_controls.nameSpace || !m_controls.spaceName)
        return failure(tr("Le bureau Nashi ne répond pas : je ne vois pas les espaces."));
    const QString name = intent.value.simplified();
    ActionResult result { name.isEmpty() ? tr("Cet espace n’a plus de nom.") : tr("Cet espace s’appelle « %1 ».").arg(name) };
    result.undoKind = u"space.name"_s;
    result.undoValue = m_controls.spaceName();
    m_controls.nameSpace(name);
    return result;
}

QVariantList SystemCapabilities::answerSpace(const Intent &intent) const
{
    return { row(u"action-run"_s, tr("Appeler cet espace « %1 »").arg(intent.value.simplified()),
                 m_controls.spaceName ? m_controls.spaceName() : QString(), intent.kind, intent.value) };
}

ActionResult SystemCapabilities::hibernateSurface(const QString &target)
{
    if (!m_controls.hibernate)
        return failure(tr("Je ne sais pas mettre une application en hibernation ici."));
    // Son nom : celui de l'application, ou le titre d'une page
    QString name;
    if (target.startsWith("window:"_L1)) {
        for (const QVariant &entry : m_controls.windows ? m_controls.windows() : QVariantList()) {
            if (entry.toMap().value(u"internalId"_s).toString() == target.mid(7))
                name = entry.toMap().value(u"title"_s).toString();
        }
    } else if (const KService::Ptr service = KService::serviceByDesktopName(target)) {
        name = service->name();
    }
    if (name.isEmpty())
        name = target;
    QString key;
    switch (m_controls.hibernate(target, &key)) {
    case Falling: {
        ActionResult result { tr("%1 se met en hibernation. Dis « ramène %1 » quand tu en as besoin : tout reviendra comme avant.").arg(name) };
        result.undoKind = u"spatial.restore.id"_s;
        result.undoValue = u"asleep:"_s + key;
        return result;
    }
    case Incompatible:
        return failure(tr("%1 ne sait pas revenir là où tu en étais. Dis plutôt « mets %1 de côté ».").arg(name));
    case Busy:
        return failure(tr("Un programme tourne encore dans %1 : je le laisse ouvert.").arg(name));
    default:
        return failure(tr("Je ne vois pas cette application parmi les applications ouvertes."));
    }
}

ActionResult SystemCapabilities::wakeSurface(const QString &key)
{
    QString title;
    for (const QVariant &entry : m_controls.asleep ? m_controls.asleep() : QVariantList()) {
        if (entry.toMap().value(u"key"_s).toString() == key)
            title = entry.toMap().value(u"title"_s).toString();
    }
    if (title.isEmpty() || !m_controls.wake || !m_controls.wake(key))
        return failure(tr("Cette surface n’est plus en hibernation."));
    ActionResult result { tr("Je ramène « %1 ».").arg(title) };
    result.opened = true;
    return result;
}

QVariantList SystemCapabilities::asleepMatching(const QString &name) const
{
    QVariantList found;
    const QString wanted = IntentEngine::fold(name.simplified());
    if (!m_controls.asleep || wanted.size() < 2)
        return found;
    QStringList apps;
    for (const KService::Ptr &service : matching(name))
        apps.append(service->desktopEntryName());
    for (const QVariant &entry : m_controls.asleep()) {
        const QVariantMap surface = entry.toMap();
        const QString app = surface.value(u"app"_s).toString();
        if (apps.contains(app, Qt::CaseInsensitive)
            || IntentEngine::fold(surface.value(u"title"_s).toString()).contains(wanted))
            found.append(surface);
    }
    return found;
}

ActionResult SystemCapabilities::spatial(const Intent &intent)
{
    if (!m_controls.spatialEnabled || !m_controls.setSpatialEnabled)
        return failure(tr("Je ne peux pas régler Nashi Spatial ici."));
    if (intent.kind == "spatial.list"_L1) {
        QStringList lines;
        for (const QVariant &row : answerSpatial(intent)) {
            const QVariantMap map = row.toMap();
            const QString detail = map.value(u"subtitle"_s).toString();
            lines.append(detail.isEmpty() ? map.value(u"title"_s).toString()
                                          : map.value(u"title"_s).toString() + u" : "_s + detail);
        }
        return { lines.join(u'\n') };
    }
    const bool on = intent.kind == "spatial.on"_L1;
    if (m_controls.spatialEnabled() == on)
        return { on ? tr("Nashi Spatial est déjà activé.") : tr("Nashi Spatial est déjà désactivé.") };
    m_controls.setSpatialEnabled(on);
    ActionResult result { on ? tr("Nashi Spatial est activé.") : tr("Nashi Spatial est désactivé.") };
    result.undoKind = on ? u"spatial.off"_s : u"spatial.on"_s;
    return result;
}

QVariantList SystemCapabilities::answerSpatial(const Intent &intent) const
{
    if (intent.kind != "spatial.list"_L1)
        return {};
    if (!m_controls.spatialEnabled || !m_controls.windows)
        return {};
    // Les surfaces en hibernation, à la fin ; un clic les réveille
    QVariantList asleep;
    for (const QVariant &entry : m_controls.asleep ? m_controls.asleep() : QVariantList()) {
        const QVariantMap surface = entry.toMap();
        asleep.append(row(u"action-run"_s, surface.value(u"title"_s).toString(), tr("En hibernation"),
                          u"spatial.restore.id"_s, u"asleep:"_s + surface.value(u"key"_s).toString()));
    }
    if (!m_controls.spatialEnabled())
        return QVariantList { row(u"action-run"_s, tr("Nashi Spatial est désactivé"), tr("Activer Spatial"), u"spatial.on"_s) }
            + asleep;
    // Au premier plan d'abord, puis en coexistence, puis de côté
    const QStringList order { u"focus"_s, u"coexist"_s, u"dormant"_s };
    QVariantList windows;
    for (const QVariant &entry : m_controls.windows()) {
        if (order.contains(entry.toMap().value(u"spatial"_s).toString()))
            windows.append(entry);
    }
    std::stable_sort(windows.begin(), windows.end(), [&order](const QVariant &a, const QVariant &b) {
        return order.indexOf(a.toMap().value(u"spatial"_s).toString())
            < order.indexOf(b.toMap().value(u"spatial"_s).toString());
    });
    if (windows.isEmpty() && asleep.isEmpty())
        return { row(u"action-run"_s, tr("Aucune surface affichée"), tr("Nashi Spatial")) };
    const QHash<QString, QString> states {
        { u"focus"_s, tr("Au premier plan") }, { u"coexist"_s, tr("En coexistence") }, { u"dormant"_s, tr("De côté") },
    };
    QVariantList rows;
    for (const QVariant &entry : std::as_const(windows)) {
        const QVariantMap window = entry.toMap();
        const QString state = window.value(u"spatial"_s).toString();
        const QString id = window.value(u"desktopFileName"_s).toString();
        const QString title = window.value(u"title"_s).toString();
        // Un clic : ramener cette surface au premier plan
        rows.append(row(u"action-run"_s, title.isEmpty() ? id : title, states.value(state),
                        id.isEmpty() ? QString() : u"spatial.focus.id"_s, id));
    }
    return rows + asleep;
}

}
