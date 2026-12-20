#include "storecapabilities.h"

#include <QSet>

using namespace Qt::StringLiterals;
using namespace Core;

namespace {

ActionResult failure(const QString &message)
{
    ActionResult result { message };
    result.failed = true;
    return result;
}

QString folded(const QString &text)
{
    QString result;
    for (const QChar c : text.toLower().normalized(QString::NormalizationForm_D)) {
        if (c.category() != QChar::Mark_NonSpacing)
            result.append(c);
    }
    return result.simplified();
}

// « Firefox · navigateur · Flathub »
QString label(const QVariantMap &app)
{
    QStringList parts { app.value(u"name"_s).toString() };
    const QString kind = app.value(u"kind"_s).toString();
    if (!kind.isEmpty() && kind.size() < 40)
        parts.append(kind);
    parts.append(app.value(u"sourceLabel"_s).toString());
    return parts.join(u" · "_s);
}

// La rangée qui répond sans doute possible : le nom exact, ou la seule
std::optional<QVariantMap> single(const QVariantList &rows)
{
    for (const QVariant &row : rows) {
        if (row.toMap().value(u"exact"_s).toBool())
            return row.toMap();
    }
    if (rows.size() == 1)
        return rows.first().toMap();
    return std::nullopt;
}

QVariantMap answerRow(const QString &title, const QString &subtitle, const QString &kind, const QString &value)
{
    return { { u"glyph"_s, u"app-store"_s }, { u"title"_s, title }, { u"subtitle"_s, subtitle },
             { u"kind"_s, kind }, { u"value"_s, value }, { u"ui"_s, QString() } };
}

// « tout », « mes logiciels » : toutes les apps
bool meansEverything(const QString &value)
{
    static const QSet<QString> words {
        u""_s, u"tout"_s, u"tous"_s, u"toutes"_s, u"logiciels"_s, u"les logiciels"_s, u"mes logiciels"_s,
        u"mes apps"_s, u"les apps"_s, u"mes applications"_s, u"les applications"_s,
        u"all"_s, u"everything"_s, u"apps"_s, u"my apps"_s, u"software"_s, u"my software"_s,
    };
    return words.contains(folded(value));
}

bool meansSystem(const QString &value)
{
    static const QSet<QString> words {
        u"systeme"_s, u"le systeme"_s, u"mon systeme"_s, u"nashi"_s, u"nashi os"_s, u"l'ordinateur"_s,
        u"l’ordinateur"_s, u"system"_s, u"the system"_s, u"my system"_s, u"the computer"_s,
    };
    return words.contains(folded(value));
}

}

StoreCapabilities::StoreCapabilities(const Sources &sources)
    : m_sources(sources)
{
}

void StoreCapabilities::registerIn(NashiCore &core)
{
    Capability store;
    store.id = u"desktop.store"_s;
    store.title = tr("Logiciels (Store)");
    store.kinds = { u"store."_s };
    // Une demande mal tapée n'installe ni ne retire rien sans un oui
    store.sensitiveWhenCorrected = { u"store.install"_s, u"store.remove"_s };
    store.run = [this](const Intent &intent) { return run(intent); };
    store.answer = [this](const Intent &intent) { return answer(intent); };
    store.prepare = [this](const Intent &intent) {
        if (intent.kind.startsWith("store."_L1) && m_sources.wake)
            m_sources.wake();
    };
    core.add(store);
}

ActionResult StoreCapabilities::run(const Intent &intent)
{
    const QString &kind = intent.kind;
    if (kind == "store.install"_L1)
        return install(intent.value);
    if (kind == "store.install.id"_L1)
        return installId(intent.value);
    if (kind == "store.aur"_L1)
        return aur(intent.value);
    if (kind == "store.remove"_L1)
        return remove(intent.value);
    if (kind == "store.remove.id"_L1)
        return removeId(intent.value);
    if (kind == "store.update"_L1)
        return update(intent.value);
    if (kind == "store.open"_L1 || kind == "store.show.id"_L1 || kind == "store.find"_L1) {
        const QString page = kind == "store.open"_L1 && !intent.value.isEmpty() ? intent.value : u"discover"_s;
        m_sources.show(page, kind == "store.show.id"_L1 ? intent.value : QString(),
                       kind == "store.find"_L1 ? intent.value : QString());
        ActionResult result { kind == "store.find"_L1 ? tr("Le Store cherche « %1 ».").arg(intent.value)
                                                      : tr("Le Store s’ouvre.") };
        result.opened = true;
        return result;
    }
    return failure(tr("Je ne sais pas faire ça avec le Store."));
}

ActionResult StoreCapabilities::install(const QString &query)
{
    if (query.trimmed().isEmpty())
        return failure(tr("Que faut-il installer ?"));

    // « de quoi jouer », « installe l'ensemble créer » : un ensemble
    static const QStringList lead { u"de quoi "_s, u"l'ensemble "_s, u"l’ensemble "_s, u"ensemble "_s,
                                    u"something to "_s, u"the set "_s, u"set "_s };
    QString wanted = folded(query);
    for (const QString &prefix : lead) {
        if (wanted.startsWith(prefix))
            wanted = wanted.mid(prefix.size());
    }
    if (m_sources.sets) {
        for (const QVariant &item : m_sources.sets()) {
            const QVariantMap set = item.toMap();
            if (folded(set.value(u"name"_s).toString()) != wanted)
                continue;
            const QString name = set.value(u"name"_s).toString();
            if (set.value(u"missing"_s).toInt() == 0)
                return { tr("Tout l’ensemble %1 est déjà là.").arg(name) };
            const int started = m_sources.installSet(set.value(u"id"_s).toString());
            if (started <= 0)
                return failure(tr("Le Store n’a pas pu installer l’ensemble %1.").arg(name));
            return { tr("J’installe l’ensemble %1 : %n logiciel(s). Je te dis quand c’est fini.", "", started).arg(name) };
        }
    }

    std::optional<QVariantList> rows = m_sources.find(query, 4, true);
    if (!rows)
        return failure(tr("Le Store ne répond pas."));
    for (const QVariant &row : *rows) {
        if (row.toMap().value(u"exact"_s).toBool())
            return installId(row.toMap().value(u"id"_s).toString());
    }

    // Pas ce nom dans Flathub ni dans Arch : l'AUR l'a peut-être
    QVariantList fromAur;
    if (m_sources.findAur) {
        if (const auto found = m_sources.findAur(query, 4))
            fromAur = *found;
    }
    for (const QVariant &row : std::as_const(fromAur)) {
        if (row.toMap().value(u"exact"_s).toBool())
            return installId(row.toMap().value(u"id"_s).toString());
    }
    if (rows->isEmpty() && fromAur.isEmpty())
        return failure(tr("Je ne trouve pas « %1 » dans Flathub, Arch ni l’AUR.").arg(query.trimmed()));
    if (rows->isEmpty())
        rows = fromAur;
    else
        *rows += fromAur;
    if (rows->size() == 1)
        return installId(rows->first().toMap().value(u"id"_s).toString());

    // « un navigateur », « ventoy » et « ventoy-bin » : le choix revient à la personne
    ActionResult result { tr("Lequel ?") };
    for (const QVariant &row : *rows) {
        const QVariantMap app = row.toMap();
        const QString text = app.value(u"installed"_s).toBool()
            ? tr("%1 (déjà là)").arg(app.value(u"name"_s).toString()) : label(app);
        result.choices.append({ app.value(u"id"_s).toString(), text });
    }
    result.choiceKind = u"store.install.id"_s;
    return result;
}

ActionResult StoreCapabilities::installId(const QString &id, bool confirmed)
{
    const QVariantMap app = m_sources.details(id);
    if (app.isEmpty())
        return failure(tr("Le Store ne connaît pas ce logiciel."));
    const QString name = app.value(u"name"_s).toString();
    if (app.value(u"busy"_s).toBool())
        return { tr("%1 est déjà en cours.").arg(name) };
    if (app.value(u"installed"_s).toBool())
        return { tr("%1 est déjà là.").arg(name) };

    // L'AUR : personne ne l'a vérifié, la personne choisit en le sachant
    const bool aur = app.value(u"aur"_s).toBool();
    if (aur && !confirmed) {
        ActionResult result { tr("%1 vient de l’AUR, pas vérifié par Arch.").arg(name) };
        result.choices = { { u"install:"_s + id, tr("installe quand même") },
                           { u"recipe:"_s + id, tr("lis la recette") } };
        result.choiceKind = u"store.aur"_s;
        return result;
    }
    if (!m_sources.install(id, {}))
        return failure(tr("Le Store n’a pas pu installer %1.").arg(name));

    const QString size = app.value(u"size"_s).toString();
    const QString from = app.value(u"sourceLabel"_s).toString();
    if (aur) {
        ActionResult result { tr("Je construis %1 depuis l’AUR : ça peut prendre un moment. Je te dis quand c’est fini.").arg(name) };
        result.undoKind = u"store.remove.id"_s;
        result.undoValue = id;
        return result;
    }
    ActionResult result { size.isEmpty() ? tr("J’installe %1 depuis %2. Je te dis quand c’est fini.").arg(name, from)
                                         : tr("J’installe %1 depuis %2 (%3). Je te dis quand c’est fini.").arg(name, from, size) };
    result.undoKind = u"store.remove.id"_s;
    result.undoValue = id;
    return result;
}

// La réponse à l'avertissement de l'AUR : « install:aur:ventoy-bin » ou
// « recipe:aur:ventoy-bin »
ActionResult StoreCapabilities::aur(const QString &value)
{
    const QString verb = value.section(u':', 0, 0);
    const QString id = value.section(u':', 1);
    if (verb == "install"_L1)
        return installId(id, true);
    if (verb == "recipe"_L1 && !id.isEmpty()) {
        m_sources.show(u"recipe"_s, id, QString());
        ActionResult result { tr("La recette s’ouvre dans le Store.") };
        result.opened = true;
        return result;
    }
    return failure(tr("Je ne sais pas faire ça avec le Store."));
}

ActionResult StoreCapabilities::remove(const QString &query)
{
    if (query.trimmed().isEmpty())
        return failure(tr("Que faut-il retirer ?"));
    const std::optional<QVariantList> rows = m_sources.find(query, 8, true);
    if (!rows)
        return failure(tr("Le Store ne répond pas."));
    QVariantList installed;
    for (const QVariant &row : *rows) {
        if (row.toMap().value(u"installed"_s).toBool())
            installed.append(row);
    }
    if (installed.isEmpty())
        return failure(tr("« %1 » n’est pas installé.").arg(query.trimmed()));
    if (const auto app = single(installed))
        return removeId(app->value(u"id"_s).toString());

    ActionResult result { tr("Lequel ?") };
    for (const QVariant &row : std::as_const(installed))
        result.choices.append({ row.toMap().value(u"id"_s).toString(), label(row.toMap()) });
    result.choiceKind = u"store.remove.id"_s;
    return result;
}

ActionResult StoreCapabilities::removeId(const QString &id)
{
    const QVariantMap app = m_sources.details(id);
    if (app.isEmpty())
        return failure(tr("Le Store ne connaît pas ce logiciel."));
    const QString name = app.value(u"name"_s).toString();
    // « annule » juste après « installe » : l'installation s'arrête
    if (app.value(u"busy"_s).toBool()) {
        m_sources.cancel(id);
        return { tr("J’arrête %1.").arg(name) };
    }
    if (!app.value(u"installed"_s).toBool())
        return failure(tr("%1 n’est pas installé.").arg(name));
    if (!m_sources.remove(id))
        return failure(tr("Le Store n’a pas pu retirer %1.").arg(name));
    ActionResult result { tr("Je retire %1. Tes fichiers restent.").arg(name) };
    result.undoKind = u"store.install.id"_s;
    result.undoValue = id;
    return result;
}

ActionResult StoreCapabilities::update(const QString &query)
{
    if (meansSystem(query)) {
        if (!m_sources.updateSystem())
            return failure(tr("Impossible d’ouvrir la mise à jour du système."));
        ActionResult result { tr("La mise à jour du système s’ouvre dans un terminal.") };
        result.opened = true;
        return result;
    }
    if (meansEverything(query)) {
        const std::optional<int> count = m_sources.updateAll();
        if (!count)
            return failure(tr("Le Store ne répond pas."));
        if (*count > 0)
            return { tr("Je mets à jour %n logiciel(s).", "", *count) };
        const int system = m_sources.systemUpdates();
        if (system > 0)
            return { tr("Tes logiciels sont à jour. Le système en a %n : dis « mets à jour le système ».", "", system) };
        return { tr("Tout est à jour.") };
    }

    const std::optional<QVariantList> rows = m_sources.find(query, 4, true);
    if (!rows)
        return failure(tr("Le Store ne répond pas."));
    const auto app = single(*rows);
    if (!app || !app->value(u"installed"_s).toBool())
        return failure(tr("« %1 » n’est pas installé.").arg(query.trimmed()));
    const QString name = app->value(u"name"_s).toString();
    if (!app->value(u"update"_s).toBool())
        return { tr("%1 est déjà à jour.").arg(name) };
    if (!m_sources.update(app->value(u"id"_s).toString()))
        return failure(tr("Le Store n’a pas pu mettre à jour %1.").arg(name));
    return { tr("Je mets à jour %1.").arg(name) };
}

// Pendant qu'on tape « installe fire » : les logiciels qui répondent déjà
QVariantList StoreCapabilities::answer(const Intent &intent) const
{
    const bool installing = intent.kind == "store.install"_L1;
    const bool removing = intent.kind == "store.remove"_L1;
    if ((!installing && !removing) || intent.value.trimmed().size() < 2)
        return {};
    const std::optional<QVariantList> rows = m_sources.find(intent.value, 4, false);
    if (!rows)
        return { answerRow(installing ? tr("Installer « %1 »").arg(intent.value.trimmed())
                                      : tr("Retirer « %1 »").arg(intent.value.trimmed()),
                           tr("Store"), intent.kind, intent.value) };
    QVariantList result;
    for (const QVariant &row : *rows) {
        const QVariantMap app = row.toMap();
        const bool here = app.value(u"installed"_s).toBool();
        const QString id = app.value(u"id"_s).toString();
        if (removing && !here)
            continue;
        QStringList subtitle;
        const QString kind = app.value(u"kind"_s).toString();
        if (!kind.isEmpty() && kind.size() < 40)
            subtitle.append(kind);
        if (here) {
            subtitle.append(tr("déjà là"));
        } else {
            subtitle.append(app.value(u"sourceLabel"_s).toString());
            subtitle.append(app.value(u"size"_s).toString());
        }
        subtitle.removeAll(QString());
        // Déjà là, pour « installe » : sa fiche
        const QString next = removing ? u"store.remove.id"_s : here ? u"store.show.id"_s : u"store.install.id"_s;
        result.append(answerRow(app.value(u"name"_s).toString(), subtitle.join(u" · "_s), next, id));
    }
    return result;
}
