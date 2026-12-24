#include "store.h"

// L'AUR : ce qu'on y trouve, ce qui en est installé, et la recette à lire

#include "aurbackend.h"
#include "pacmanbackend.h"
#include "storelogic.h"
#include "storesources.h"

#include <QCoreApplication>

#include <algorithm>

using namespace Qt::StringLiterals;
using namespace StoreSources;

namespace
{
// Ce que la surface montre de l'AUR pour une recherche
constexpr int aurShown = 20;

// La clé d'une recherche dans l'AUR : « un logiciel ventoy » cherche « ventoy »
QString aurKey(const QString &query)
{
    const QString bare = StoreLogic::bareQuery(query);
    return StoreLogic::folded(bare.isEmpty() ? query : bare);
}

// Ce qui change dans une recette, pour la fiche : { name, note, blocks
// [{ kind, text }] }, les lignes voisines de même sorte réunies
QVariantList recipeRows(const QList<RecipeChange> &changes)
{
    QVariantList files;
    for (const RecipeChange &change : changes) {
        for (const RecipeChange::File &file : change.files) {
            QVariantList blocks;
            QString kind;
            QStringList text;
            const auto flush = [&] {
                if (!text.isEmpty())
                    blocks.append(QVariantMap{{u"kind"_s, kind}, {u"text"_s, text.join(u'\n')}});
                text.clear();
            };
            for (const StoreLogic::DiffLine &line : file.lines) {
                using Line = StoreLogic::DiffLine;
                // Une recette jamais vue se lit, elle ne se compare pas
                const QString next = !change.known ? u"new"_s : line.kind == Line::Added ? u"added"_s
                    : line.kind == Line::Removed ? u"removed"_s : u"same"_s;
                if (next != kind)
                    flush();
                kind = next;
                const QString mark = !change.known ? QString() : line.kind == Line::Added ? u"+ "_s
                    : line.kind == Line::Removed ? u"- "_s : u"  "_s;
                text.append(line.kind == Line::Gap ? u"  …"_s : mark + line.text);
            }
            flush();
            const QString note = !file.readable ? QCoreApplication::translate("Store", "binaire, impossible à montrer")
                : !change.known ? QString()
                : file.status == RecipeChange::File::Added ? QCoreApplication::translate("Store", "nouveau fichier")
                : file.status == RecipeChange::File::Removed ? QCoreApplication::translate("Store", "fichier retiré")
                : QString();
            files.append(QVariantMap{{u"name"_s, StoreLogic::visibleText(change.base + u'/' + file.name)},
                                     {u"note"_s, note}, {u"blocks"_s, blocks}});
        }
    }
    return files;
}
}

void Store::setAur(AurBackend *aur)
{
    m_aur = aur;
    if (!m_aur)
        return;
    connect(m_aur, &AurBackend::searched, this,
        [this](const QString &text, const QList<StoreLogic::AurPackage> &packages, const QString &error) {
            learnAur(packages);
            // Les plus populaires d'abord
            QList<StoreLogic::AurPackage> sorted = packages;
            std::stable_sort(sorted.begin(), sorted.end(), [](const auto &a, const auto &b) {
                return a.popularity > b.popularity;
            });
            QStringList names;
            for (const auto &package : std::as_const(sorted))
                names.append(package.name);
            m_aurQuery = text;
            m_aurResults = names;
            // Un échec répond (vide) mais se retente à la prochaine demande
            m_aurQueryFailed = !error.isEmpty();
            m_aurSearching.clear();
            emit aurSearchDone(text);
            bump();
            // Ce qui a été tapé entre-temps
            const QString wanted = std::exchange(m_aurWanted, {});
            if (!wanted.isEmpty() && wanted != m_aurQuery) {
                m_aurSearching = wanted;
                m_aur->search(wanted);
            }
        });
    connect(m_aur, &AurBackend::described, this, [this](const QList<StoreLogic::AurPackage> &packages) {
        learnAur(packages);
        m_aurDescribing = std::max(0, m_aurDescribing - 1);
        bump();
    });
    // Redemandés au prochain passage (une relecture, une vérification)
    connect(m_aur, &AurBackend::describeFailed, this, [this](const QStringList &names) {
        for (const QString &name : names)
            m_aurAsked.remove(name);
        m_aurDescribing = std::max(0, m_aurDescribing - 1);
        bump();
    });
    connect(m_aur, &AurBackend::recipeRead, this, [this](const QString &base, const QString &text, bool ok) {
        m_recipes.insert(base, ok ? StoreLogic::visibleText(text) : QString());
        if (!ok)
            m_recipesAsked.remove(base);
        bump();
    });
    connect(m_aur, &AurBackend::recipeChanged, this, [this](int operation, const QList<RecipeChange> &changes) {
        const QString id = appFor(aurSource, operation);
        if (id.isEmpty())
            return;
        m_reviews.insert(id, changes);
        m_reviewVerbs.insert(id, m_operations.value(id).verb);
    });
    connect(m_aur, &AurBackend::progress, this, [this](int op, double f) { backendProgress(aurSource, op, f); });
    connect(m_aur, &AurBackend::finished, this,
        [this](int op, bool ok, const QString &error) { backendFinished(aurSource, op, ok, error); });
    if (m_pacman) {
        // Les paquets étrangers : ceux que l'AUR connaît sont ses logiciels
        connect(m_pacman, &PacmanBackend::refreshed, this, [this] {
            QStringList unknown;
            for (auto it = m_pacman->foreign().cbegin(); it != m_pacman->foreign().cend(); ++it) {
                if (!m_aurAsked.contains(it.key()))
                    unknown.append(it.key());
            }
            for (const QString &name : std::as_const(unknown))
                m_aurAsked.insert(name);
            if (!unknown.isEmpty())
                describeAur(unknown);
        });
    }
}

void Store::describeAur(const QStringList &names)
{
    // Une réponse par lot de l'API : autant d'attentes
    m_aurDescribing += int((names.size() + AurBackend::infoBatch - 1) / AurBackend::infoBatch);
    m_aur->describe(names);
}

void Store::learnAur(const QList<StoreLogic::AurPackage> &packages)
{
    for (const StoreLogic::AurPackage &package : packages) {
        // Une recherche ne dit pas tout : ce qu'« info » a dit reste
        StoreLogic::AurPackage merged = package;
        const auto known = m_aurPackages.constFind(package.name);
        if (known != m_aurPackages.cend()) {
            if (merged.depends.isEmpty())
                merged.depends = known->depends;
            if (merged.makeDepends.isEmpty())
                merged.makeDepends = known->makeDepends;
            if (merged.provides.isEmpty())
                merged.provides = known->provides;
            if (merged.licenses.isEmpty())
                merged.licenses = known->licenses;
            if (merged.keywords.isEmpty())
                merged.keywords = known->keywords;
        }
        m_aurPackages.insert(package.name, merged);

        StoreApp app;
        app.id = aurPrefix + package.name;
        app.name = package.name;
        app.summary = package.description;
        app.description = package.description;
        app.developer = package.maintainer;
        app.license = merged.licenses.join(", "_L1);
        app.version = merged.version;
        app.category = u"tools"_s;
        app.keywords = merged.keywords;
        app.archPackage = package.name;
        app.archRepo = aurSource;
        app.desktopId = package.name;
        m_aurApps.insert(app.id, app);
    }
}

const StoreApp *Store::appById(const QString &id) const
{
    if (id.startsWith(aurPrefix)) {
        const auto it = m_aurApps.constFind(id);
        return it == m_aurApps.cend() ? nullptr : &*it;
    }
    return m_catalog ? m_catalog->app(id) : nullptr;
}

QList<StoreApp> Store::sortedAur() const
{
    QList<StoreApp> apps = m_aurApps.values();
    std::sort(apps.begin(), apps.end(), [](const StoreApp &a, const StoreApp &b) { return a.name < b.name; });
    return apps;
}

bool Store::aurInstalled(const StoreApp &app) const
{
    return m_pacman && m_pacman->foreign().contains(app.archPackage);
}

void Store::searchAur(const QString &query)
{
    const QString key = aurKey(query);
    if (!m_aur || key.size() < 2 || (key == m_aurQuery && !m_aurQueryFailed) || key == m_aurSearching)
        return;
    // Une à la fois : la dernière tapée attend la précédente
    if (!m_aurSearching.isEmpty()) {
        m_aurWanted = key;
        return;
    }
    m_aurSearching = key;
    m_aur->search(key);
}

bool Store::aurSearched(const QString &query) const
{
    const QString key = aurKey(query);
    return !m_aur || key.size() < 2 || key == m_aurQuery;
}

QVariantList Store::aurRows(const QString &query, bool searched) const
{
    QVariantList result;
    const QString key = aurKey(query);
    if (key.isEmpty())
        return result;
    QSet<QString> listed;
    // Ce qui est déjà installé depuis l'AUR, même sans réseau
    for (const StoreApp &app : m_aurApps) {
        if (aurInstalled(app) && StoreLogic::searchScore(query, app.name, app.words()) > 0) {
            result.append(row(app));
            listed.insert(app.archPackage);
        }
    }
    if (!searched || key != m_aurQuery)
        return result;
    // Les variantes du nom d'abord, puis par popularité
    QStringList family;
    QStringList others;
    for (const QString &name : m_aurResults)
        (StoreLogic::sameFamily(key, name) ? family : others).append(name);
    for (const QString &name : family + others) {
        if (result.size() >= aurShown)
            break;
        const StoreApp *app = appById(aurPrefix + name);
        if (app && !listed.contains(name)) {
            listed.insert(name);
            result.append(row(*app));
        }
    }
    return result;
}

QVariantList Store::findAur(const QString &query, int limit) const
{
    const QString key = aurKey(query);
    QVariantList result;
    int family = 0;
    for (const QVariant &item : aurRows(query, true)) {
        const QVariantMap row = item.toMap();
        if (StoreLogic::sameFamily(key, row.value(u"name"_s).toString()))
            ++family;
    }
    for (const QVariant &item : aurRows(query, true)) {
        if (limit > 0 && result.size() >= limit)
            break;
        QVariantMap row = item.toMap();
        const QString name = row.value(u"name"_s).toString();
        // La ligne n'installe que ce qui a été nommé : une variante du nom
        if (!StoreLogic::sameFamily(key, name) && family > 0)
            continue;
        row.insert(u"exact"_s, name == key && family == 1);
        result.append(row);
    }
    return result;
}

void Store::readRecipe(const QString &id)
{
    const StoreApp *app = appById(id);
    if (!m_aur || !app || !isAur(*app))
        return;
    const QString base = m_aurPackages.value(app->archPackage).base;
    if (base.isEmpty() || m_recipesAsked.contains(base))
        return;
    m_recipesAsked.insert(base);
    m_aur->readRecipe(base);
}

QVariantMap Store::aurDetails(const StoreApp &app, QVariantMap result) const
{
    const StoreLogic::AurPackage package = m_aurPackages.value(app.archPackage);
    const QString installed = m_pacman ? m_pacman->foreign().value(app.archPackage) : QString();
    result.insert(u"paragraphs"_s, app.description.isEmpty() ? QStringList() : QStringList{app.description});
    result.insert(u"developer"_s, app.developer);
    result.insert(u"license"_s, app.license);
    result.insert(u"categoryLabel"_s, QString());
    result.insert(u"version"_s, installed.isEmpty() ? package.version : installed);
    result.insert(u"sources"_s, QVariantList{QVariantMap{{u"id"_s, aurSource}, {u"label"_s, sourceLabel(aurSource)},
                                                         {u"version"_s, package.version}, {u"size"_s, QString()}}});
    // Pas de bac à sable, et une recette écrite par n'importe qui
    result.insert(u"permissions"_s, QVariantList{QVariantMap{{u"what"_s, tr("tout le système")},
                                                             {u"reach"_s, tr("paquet de l’AUR, pas de bac à sable")},
                                                             {u"none"_s, false}, {u"wide"_s, true}}});
    result.insert(u"warning"_s, tr("Ce logiciel vient de l’AUR. N’importe qui peut y publier une recette, et Arch ne la vérifie pas. "
        "Elle s’exécute sur ton ordinateur : une recette malveillante peut abîmer le système ou voler tes données. "
        "Installe-le seulement si tu lui fais confiance, après avoir lu la recette."));
    QStringList notes;
    if (package.maintainer.isEmpty() && !package.name.isEmpty())
        notes.append(tr("plus personne ne s’en occupe"));
    if (package.outOfDate)
        notes.append(tr("signalé périmé"));
    if (package.votes > 0)
        notes.append(tr("%n vote(s)", "", package.votes));
    result.insert(u"notes"_s, notes.join(" · "_L1));
    result.insert(u"url"_s, package.url);
    const auto recipe = m_recipes.constFind(package.base);
    result.insert(u"recipeRead"_s, recipe != m_recipes.cend());
    result.insert(u"recipe"_s, recipe != m_recipes.cend()
                                   ? (recipe->isEmpty() ? tr("La recette n’a pas pu être lue.") : *recipe)
                                   : QString());
    const QList<RecipeChange> changes = m_reviews.value(app.id);
    result.insert(u"recipeChanges"_s, recipeRows(changes));
    result.insert(u"recipeInstalls"_s, !changes.isEmpty() && m_reviewVerbs.value(app.id) == "install"_L1);
    // Aucune des recettes n'a encore été construite ici
    result.insert(u"recipeKnown"_s, std::any_of(changes.cbegin(), changes.cend(),
                                                [](const RecipeChange &change) { return change.known; }));
    return result;
}
