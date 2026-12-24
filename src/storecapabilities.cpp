#include "storecapabilities.h"
#include "foldtext.h"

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
    return Nashi::foldText(text).simplified();
}

// « Firefox · navigateur · Flathub »
QString label(const QVariantMap &app)
{
    QStringList parts { app.value(u"name"_s).toString() };
    const QString kind = app.value(u"kind"_s).toString();
    if (!kind.isEmpty() && kind.size() < 40)
        parts.append(kind);
    parts.append(app.value(u"sourceLabel"_s).toString());
    if (app.value(u"unverified"_s).toBool())
        parts.append(StoreCapabilities::tr("non vérifié"));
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

// « tout » : le système et les apps
bool meansAll(const QString &value)
{
    static const QSet<QString> words { u""_s, u"tout"_s, u"all"_s, u"everything"_s };
    return words.contains(folded(value));
}

// « mes logiciels » : toutes les apps
bool meansEverything(const QString &value)
{
    static const QSet<QString> words {
        u"tous"_s, u"toutes"_s, u"logiciels"_s, u"les logiciels"_s, u"mes logiciels"_s,
        u"mes apps"_s, u"les apps"_s, u"mes applications"_s, u"les applications"_s,
        u"apps"_s, u"my apps"_s, u"software"_s, u"my software"_s,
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
    store.runLater = [this](const Intent &intent, const Reply &done) { run(intent, done); };
    store.waiting = &StoreCapabilities::waiting;
    core.add(store);
}

QString StoreCapabilities::waiting(const Intent &intent)
{
    if (intent.kind == "store.install"_L1 || intent.kind == "store.remove"_L1)
        return tr("Je cherche « %1 » dans le Store…").arg(intent.value.trimmed());
    return tr("Je demande au Store…");
}

void StoreCapabilities::run(const Intent &intent, const Reply &done)
{
    const QString &kind = intent.kind;
    if (kind == "store.install"_L1)
        return install(intent.value, done);
    if (kind == "store.install.id"_L1)
        return installId(intent.value, false, done);
    if (kind == "store.aur"_L1)
        return aur(intent.value, done);
    if (kind == "store.remove"_L1)
        return remove(intent.value, done);
    if (kind == "store.remove.id"_L1)
        return removeId(intent.value, done);
    if (kind == "store.update"_L1)
        return update(intent.value, done);
    if (kind == "store.open"_L1 || kind == "store.show.id"_L1 || kind == "store.find"_L1) {
        const QString page = kind == "store.open"_L1 && !intent.value.isEmpty() ? intent.value : u"discover"_s;
        m_sources.show(page, kind == "store.show.id"_L1 ? intent.value : QString(),
                       kind == "store.find"_L1 ? intent.value : QString());
        ActionResult result { kind == "store.find"_L1 ? tr("Le Store cherche « %1 ».").arg(intent.value)
                                                      : tr("Le Store s’ouvre.") };
        result.opened = true;
        return done(result);
    }
    done(failure(tr("Je ne sais pas faire ça avec le Store.")));
}

void StoreCapabilities::install(const QString &query, const Reply &done)
{
    if (query.trimmed().isEmpty())
        return done(failure(tr("Que faut-il installer ?")));

    // « de quoi jouer », « installe l'ensemble créer » : un ensemble
    static const QStringList lead { u"de quoi "_s, u"l'ensemble "_s, u"l’ensemble "_s, u"ensemble "_s,
                                    u"something to "_s, u"the set "_s, u"set "_s };
    QString wanted = folded(query);
    for (const QString &prefix : lead) {
        if (wanted.startsWith(prefix))
            wanted = wanted.mid(prefix.size());
    }
    m_sources.sets([this, query, wanted, done](const std::optional<QVariantList> &sets) {
        // Pas la peine d'attendre une seconde fois un Store muet
        if (!sets)
            return done(failure(tr("Le Store ne répond pas.")));
        for (const QVariant &set : *sets) {
            if (folded(set.toMap().value(u"name"_s).toString()) == wanted)
                return installSet(set.toMap(), done);
        }
        installNamed(query, done);
    });
}

void StoreCapabilities::installSet(const QVariantMap &set, const Reply &done)
{
    const QString name = set.value(u"name"_s).toString();
    if (set.value(u"missing"_s).toInt() == 0)
        return done({ tr("Tout l’ensemble %1 est déjà là.").arg(name) });
    m_sources.installSet(set.value(u"id"_s).toString(), [name, done](int started) {
        if (started <= 0)
            return done(failure(tr("Le Store n’a pas pu installer l’ensemble %1.").arg(name)));
        done({ tr("J’installe l’ensemble %1 : %n logiciel(s). Je te dis quand c’est fini.", "", started).arg(name) });
    });
}

void StoreCapabilities::installNamed(const QString &query, const Reply &done)
{
    m_sources.find(query, 4, [this, query, done](const std::optional<QVariantList> &rows) {
        if (!rows)
            return done(failure(tr("Le Store ne répond pas.")));
        for (const QVariant &row : *rows) {
            if (row.toMap().value(u"exact"_s).toBool())
                return installId(row.toMap().value(u"id"_s).toString(), false, done);
        }
        installFound(query, *rows, done);
    });
}

void StoreCapabilities::installFound(const QString &query, const QVariantList &rows, const Reply &done)
{
    // Pas ce nom dans Flathub ni dans Arch : l'AUR l'a peut-être
    m_sources.findAur(query, 4, [this, query, rows, done](const std::optional<QVariantList> &found) {
        const QVariantList fromAur = found.value_or(QVariantList());
        for (const QVariant &row : fromAur) {
            if (row.toMap().value(u"exact"_s).toBool())
                return installId(row.toMap().value(u"id"_s).toString(), false, done);
        }
        const QVariantList all = rows + fromAur;
        if (all.isEmpty())
            return done(failure(tr("Je ne trouve pas « %1 » dans Flathub, Arch ni l’AUR.").arg(query.trimmed())));
        if (all.size() == 1)
            return installId(all.first().toMap().value(u"id"_s).toString(), false, done);

        // « un navigateur », « ventoy » et « ventoy-bin » : le choix revient à la personne
        ActionResult result { tr("Lequel ?") };
        for (const QVariant &row : all) {
            const QVariantMap app = row.toMap();
            const QString text = app.value(u"installed"_s).toBool()
                ? tr("%1 (déjà là)").arg(app.value(u"name"_s).toString()) : label(app);
            result.choices.append({ app.value(u"id"_s).toString(), text });
        }
        result.choiceKind = u"store.install.id"_s;
        done(result);
    });
}

void StoreCapabilities::installId(const QString &id, bool confirmed, const Reply &done)
{
    m_sources.details(id, [this, id, confirmed, done](const QVariantMap &app) {
        if (app.isEmpty())
            return done(failure(tr("Le Store ne connaît pas ce logiciel.")));
        const QString name = app.value(u"name"_s).toString();
        if (app.value(u"busy"_s).toBool())
            return done({ tr("%1 est déjà en cours.").arg(name) });
        if (app.value(u"installed"_s).toBool())
            return done({ tr("%1 est déjà là.").arg(name) });

        // L'AUR : personne ne l'a vérifié, la personne choisit en le sachant
        if (app.value(u"aur"_s).toBool() && !confirmed) {
            ActionResult result { tr("Attention : %1 vient de l’AUR. N’importe qui peut y publier, et Arch ne vérifie pas. Installe-le seulement si tu lui fais confiance.").arg(name) };
            result.choices = { { u"install:"_s + id, tr("installe quand même") },
                               { u"recipe:"_s + id, tr("lis la recette") } };
            result.choiceKind = u"store.aur"_s;
            return done(result);
        }
        m_sources.install(id, [id, app, name, done](bool ok) {
            if (!ok)
                return done(failure(tr("Le Store n’a pas pu installer %1.").arg(name)));
            const QString size = app.value(u"size"_s).toString();
            const QString from = app.value(u"sourceLabel"_s).toString();
            ActionResult result { app.value(u"aur"_s).toBool()
                    ? tr("Je construis %1 depuis l’AUR : ça peut prendre un moment. Je te dis quand c’est fini.").arg(name)
                : size.isEmpty() ? tr("J’installe %1 depuis %2. Je te dis quand c’est fini.").arg(name, from)
                                 : tr("J’installe %1 depuis %2 (%3). Je te dis quand c’est fini.").arg(name, from, size) };
            if (app.value(u"unverified"_s).toBool())
                result.message += u' ' + tr("Son éditeur n’est pas vérifié par Flathub.");
            result.undoKind = u"store.remove.id"_s;
            result.undoValue = id;
            done(result);
        });
    });
}

// La réponse à l'avertissement de l'AUR : « install:aur:ventoy-bin » ou
// « recipe:aur:ventoy-bin »
void StoreCapabilities::aur(const QString &value, const Reply &done)
{
    const QString verb = value.section(u':', 0, 0);
    const QString id = value.section(u':', 1);
    if (verb == "install"_L1)
        return installId(id, true, done);
    if (verb == "recipe"_L1 && !id.isEmpty()) {
        m_sources.show(u"recipe"_s, id, QString());
        ActionResult result { tr("La recette s’ouvre dans le Store.") };
        result.opened = true;
        return done(result);
    }
    done(failure(tr("Je ne sais pas faire ça avec le Store.")));
}

void StoreCapabilities::remove(const QString &query, const Reply &done)
{
    if (query.trimmed().isEmpty())
        return done(failure(tr("Que faut-il retirer ?")));
    m_sources.find(query, 8, [this, query, done](const std::optional<QVariantList> &rows) {
        if (!rows)
            return done(failure(tr("Le Store ne répond pas.")));
        QVariantList installed;
        for (const QVariant &row : *rows) {
            if (row.toMap().value(u"installed"_s).toBool())
                installed.append(row);
        }
        if (installed.isEmpty())
            return done(failure(tr("« %1 » n’est pas installé.").arg(query.trimmed())));
        if (const auto app = single(installed))
            return removeId(app->value(u"id"_s).toString(), done);

        ActionResult result { tr("Lequel ?") };
        for (const QVariant &row : std::as_const(installed))
            result.choices.append({ row.toMap().value(u"id"_s).toString(), label(row.toMap()) });
        result.choiceKind = u"store.remove.id"_s;
        done(result);
    });
}

void StoreCapabilities::removeId(const QString &id, const Reply &done)
{
    m_sources.details(id, [this, id, done](const QVariantMap &app) {
        if (app.isEmpty())
            return done(failure(tr("Le Store ne connaît pas ce logiciel.")));
        const QString name = app.value(u"name"_s).toString();
        // « annule » juste après « installe » : l'installation s'arrête
        if (app.value(u"busy"_s).toBool()) {
            m_sources.cancel(id);
            return done({ tr("J’arrête %1.").arg(name) });
        }
        if (!app.value(u"installed"_s).toBool())
            return done(failure(tr("%1 n’est pas installé.").arg(name)));
        m_sources.remove(id, [id, name, done](bool ok) {
            if (!ok)
                return done(failure(tr("Le Store n’a pas pu retirer %1.").arg(name)));
            ActionResult result { tr("Je retire %1. Tes fichiers restent.").arg(name) };
            result.undoKind = u"store.install.id"_s;
            result.undoValue = id;
            done(result);
        });
    });
}

void StoreCapabilities::update(const QString &query, const Reply &done)
{
    if (meansSystem(query)) {
        return updateSystem(false, done);
    }
    // « mets à jour », « mets tout à jour » : le système aussi
    if (meansAll(query))
        return updateSystem(true, done);
    if (meansEverything(query))
        return updateAll(done);

    m_sources.find(query, 4, [this, query, done](const std::optional<QVariantList> &rows) {
        if (!rows)
            return done(failure(tr("Le Store ne répond pas.")));
        const auto app = single(*rows);
        if (!app || !app->value(u"installed"_s).toBool())
            return done(failure(tr("« %1 » n’est pas installé.").arg(query.trimmed())));
        const QString name = app->value(u"name"_s).toString();
        if (!app->value(u"update"_s).toBool())
            return done({ tr("%1 est déjà à jour.").arg(name) });
        m_sources.update(app->value(u"id"_s).toString(), [name, done](bool ok) {
            done(ok ? ActionResult { tr("Je mets à jour %1.").arg(name) }
                    : failure(tr("Le Store n’a pas pu mettre à jour %1.").arg(name)));
        });
    });
}

void StoreCapabilities::updateSystem(bool everything, const Reply &done)
{
    m_sources.updateSystem(everything, [this, done](const QString &answer) {
        if (answer == "nothing"_L1)
            return done({ tr("Tout est à jour.") });
        if (answer == "busy"_L1)
            return done(failure(tr("Le Store est déjà occupé. Réessaie quand il aura fini.")));
        if (answer != "started"_L1)
            return done(failure(tr("Le Store ne répond pas.")));
        // La surface montre l'avancement et la fin
        m_sources.show(u"updates"_s, {}, {});
        ActionResult result { tr("Je mets tout à jour.") };
        result.opened = true;
        done(result);
    });
}

void StoreCapabilities::updateAll(const Reply &done)
{
    m_sources.updateAll([this, done](const std::optional<int> &count) {
        if (!count)
            return done(failure(tr("Le Store ne répond pas.")));
        if (*count > 0)
            return done({ tr("Je mets à jour %n logiciel(s).", "", *count) });
        m_sources.systemUpdates([done](int system) {
            done({ system > 0
                    ? tr("Tes logiciels sont à jour. Le système en a %n : dis « mets à jour le système ».", "", system)
                    : tr("Tout est à jour.") });
        });
    });
}
