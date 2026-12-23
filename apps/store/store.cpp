#include "store.h"

#include "aurbackend.h"
#include "flatpakbackend.h"
#include "pacmanbackend.h"
#include "services/systemupdate.h"
#include "storelogic.h"

#include <KIO/ApplicationLauncherJob>
#include <KService>

#include <QCoreApplication>
#include <QDate>
#include <QProcess>
#include <QStandardPaths>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace
{
const QString flathub = u"flathub"_s;
const QString arch = u"arch"_s;
const QString aurSource = u"aur"_s;
const QString aurPrefix = u"aur:"_s;
// Ce que la surface montre de l'AUR pour une recherche
constexpr int aurShown = 20;

// Les choix de Nashi : en tête de « à découvrir », et pour « à essayer »
const QStringList picks = {
    u"org.mozilla.firefox"_s, u"org.libreoffice.LibreOffice"_s, u"org.kde.krita"_s,
    u"org.gimp.GIMP"_s, u"org.inkscape.Inkscape"_s, u"org.blender.Blender"_s,
    u"org.videolan.VLC"_s, u"com.obsproject.Studio"_s, u"org.audacityteam.Audacity"_s,
    u"com.valvesoftware.Steam"_s, u"net.lutris.Lutris"_s, u"org.mozilla.thunderbird"_s,
    u"org.signal.Signal"_s, u"com.visualstudio.code"_s, u"org.godotengine.Godot"_s,
    u"com.usebottles.bottles"_s, u"org.zotero.Zotero"_s, u"org.libretro.RetroArch"_s,
    u"org.kde.kdenlive"_s, u"com.brave.Browser"_s,
};

// Mieux servis par Arch que par Flatpak (ils touchent au système)
const QStringList preferArch = {u"com.valvesoftware.Steam"_s};

// Les ensembles : les « extras » qui ne sont pas dans l'ISO
struct Set {
    const char *id;
    const char *name;
    QStringList apps;
};
const Set setList[] = {
    {"play", QT_TRANSLATE_NOOP("Store", "Jouer"),
     {u"com.valvesoftware.Steam"_s, u"net.lutris.Lutris"_s, u"org.libretro.RetroArch"_s}},
    {"work", QT_TRANSLATE_NOOP("Store", "Travailler"),
     {u"org.libreoffice.LibreOffice"_s, u"org.mozilla.thunderbird"_s, u"org.zotero.Zotero"_s}},
    {"create", QT_TRANSLATE_NOOP("Store", "Créer"),
     {u"org.kde.krita"_s, u"org.gimp.GIMP"_s, u"org.inkscape.Inkscape"_s, u"org.blender.Blender"_s}},
    {"code", QT_TRANSLATE_NOOP("Store", "Programmer"),
     {u"com.visualstudio.code"_s, u"org.godotengine.Godot"_s}},
};

QString sourceLabel(const QString &source)
{
    if (source == flathub)
        return u"Flathub"_s;
    if (source == arch)
        return u"Arch"_s;
    if (source == aurSource)
        return u"AUR"_s;
    return source;
}

bool isAur(const StoreApp &app)
{
    return app.id.startsWith(aurPrefix);
}

// La clé d'une recherche dans l'AUR : « un logiciel ventoy » cherche « ventoy »
QString aurKey(const QString &query)
{
    const QString bare = StoreLogic::bareQuery(query);
    return StoreLogic::folded(bare.isEmpty() ? query : bare);
}

QString nashiTerminal()
{
    const QString here = QCoreApplication::applicationDirPath();
    const QString found = QStandardPaths::findExecutable(u"nashi-terminal"_s, {here, here + u"/../terminal"_s});
    return found.isEmpty() ? QStandardPaths::findExecutable(u"nashi-terminal"_s) : found;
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

int pickRank(const StoreApp &app)
{
    for (qsizetype i = 0; i < picks.size(); ++i) {
        if (app.id.compare(picks.at(i), Qt::CaseInsensitive) == 0
            || app.aliases.contains(picks.at(i), Qt::CaseInsensitive))
            return int(i);
    }
    return int(picks.size());
}
}

Store::Store(StoreCatalog *catalog, FlatpakBackend *flatpak, PacmanBackend *pacman, QObject *parent)
    : QObject(parent)
    , m_catalog(catalog)
    , m_flatpak(flatpak)
    , m_pacman(pacman)
{
    if (m_catalog) {
        connect(m_catalog, &StoreCatalog::loaded, this, [this] {
            // Seulement les paquets d'Arch encore dans les dépôts
            QStringList packages;
            for (const StoreApp &app : m_catalog->apps()) {
                if (!app.archPackage.isEmpty())
                    packages.append(app.archPackage);
            }
            if (m_pacman && m_pacman->available() && !packages.isEmpty())
                m_pacman->describe(packages);
            else {
                m_described = true;
                bump();
            }
        });
    }
    if (m_pacman) {
        connect(m_pacman, &PacmanBackend::described, this, [this] {
            QSet<QString> available;
            for (auto it = m_pacman->info().cbegin(); it != m_pacman->info().cend(); ++it)
                available.insert(it.key());
            m_catalog->keepArchPackages(available);
            m_described = true;
            bump();
        });
        connect(m_pacman, &PacmanBackend::refreshed, this, [this] {
            m_pacmanSeen = true;
            bump();
        });
        connect(m_pacman, &PacmanBackend::updatesChecked, this, [this] {
            --m_checking;
            bump();
        });
        connect(m_pacman, &PacmanBackend::progress, this, [this](int op, double f) { backendProgress(arch, op, f); });
        connect(m_pacman, &PacmanBackend::finished, this,
            [this](int op, bool ok, const QString &error) { backendFinished(arch, op, ok, error); });
    }
    if (m_flatpak) {
        connect(m_flatpak, &FlatpakBackend::refreshed, this, [this] {
            m_flatpakSeen = true;
            bump();
        });
        // Un catalogue de Flathub neuf : la liste se refait
        connect(m_flatpak, &FlatpakBackend::catalogUpdated, this, [this](bool changed) {
            if (changed && m_catalog) {
                m_flatpak->refresh();
                m_catalog->load();
            }
        });
        connect(m_flatpak, &FlatpakBackend::updatesChecked, this, [this] {
            --m_checking;
            bump();
        });
        connect(m_flatpak, &FlatpakBackend::progress, this, [this](int op, double f) { backendProgress(flathub, op, f); });
        connect(m_flatpak, &FlatpakBackend::finished, this,
            [this](int op, bool ok, const QString &error) { backendFinished(flathub, op, ok, error); });
    }
}

Store::Store(QObject *parent)
    : Store(nullptr, nullptr, nullptr, parent)
{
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
        if (!id.isEmpty())
            m_reviews.insert(id, changes);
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

void Store::start()
{
    if (m_flatpak)
        m_flatpak->refresh();
    if (m_pacman)
        m_pacman->refresh();
    if (m_catalog)
        m_catalog->load();
    if (m_flatpak)
        m_flatpak->updateCatalog();
    checkUpdates();
}

void Store::bump()
{
    ++m_revision;
    emit changed();
}

bool Store::ready() const
{
    // Sans attendre les tailles des paquets d'Arch (pacman -Si) : la ligne
    // a besoin de savoir vite ce qui existe et ce qui est installé
    return m_catalog && m_catalog->ready() && (!m_pacman || m_pacmanSeen) && (!m_flatpak || m_flatpakSeen);
}

bool Store::flatpak() const
{
    return m_flatpak && m_flatpak->available();
}

QStringList Store::categories() const
{
    return StoreLogic::categories();
}

QString Store::categoryLabel(const QString &category) const
{
    return StoreLogic::categoryLabel(category);
}

QString Store::installedSource(const StoreApp &app) const
{
    if (isAur(app))
        return aurInstalled(app) ? aurSource : QString();
    if (m_flatpak && !app.flatpakRef.isEmpty() && m_flatpak->installed().contains(app.flatpakName()))
        return flathub;
    if (m_pacman && !app.archPackage.isEmpty() && m_pacman->installed().contains(app.archPackage))
        return arch;
    return {};
}

QString Store::defaultSource(const StoreApp &app) const
{
    if (isAur(app))
        return aurSource;
    const QString installed = installedSource(app);
    if (!installed.isEmpty())
        return installed;
    const bool canFlatpak = !app.flatpakRef.isEmpty() && flatpak();
    const bool canArch = !app.archPackage.isEmpty() && m_pacman && m_pacman->available();
    if (canArch && (!canFlatpak || preferArch.contains(app.id)))
        return arch;
    if (canFlatpak)
        return flathub;
    return canArch ? arch : QString();
}

bool Store::hasUpdate(const StoreApp &app) const
{
    if (isAur(app)) {
        const auto known = m_aurPackages.constFind(app.archPackage);
        return aurInstalled(app) && known != m_aurPackages.cend()
            && StoreLogic::vercmp(known->version, m_pacman->foreign().value(app.archPackage)) > 0;
    }
    if (!m_flatpak || installedSource(app) != flathub)
        return false;
    return m_flatpak->updates().contains(app.flatpakName());
}

bool Store::shown(const StoreApp &app) const
{
    return !defaultSource(app).isEmpty();
}

QVariantMap Store::row(const StoreApp &app) const
{
    const QString source = defaultSource(app);
    qint64 size = 0;
    if (source == flathub && m_flatpak) {
        const QString installed = installedSource(app);
        size = installed == flathub ? m_flatpak->installed().value(app.flatpakName()).size
                                    : m_flatpak->remote().value(app.flatpakRef).installedSize;
    } else if (source == arch && m_pacman) {
        size = m_pacman->info().value(app.archPackage).installedSize;
    }
    QString kind = StoreLogic::kindWord(app.categories);
    if (kind.isEmpty())
        kind = app.summary;
    const auto op = m_operations.constFind(app.id);
    const bool busy = op != m_operations.cend();
    return {
        {u"id"_s, app.id},
        {u"name"_s, app.name},
        {u"kind"_s, kind},
        {u"summary"_s, app.summary},
        {u"category"_s, app.category},
        {u"source"_s, source},
        {u"sourceLabel"_s, sourceLabel(source)},
        {u"size"_s, StoreLogic::sizeText(size)},
        {u"installed"_s, !installedSource(app).isEmpty()},
        {u"update"_s, hasUpdate(app)},
        {u"busy"_s, busy},
        {u"verb"_s, busy ? op->verb : QString()},
        {u"progress"_s, busy ? op->progress : -1.0},
        {u"aur"_s, isAur(app)},
        {u"review"_s, m_reviews.contains(app.id)},
    };
}

QVariantList Store::discover(const QString &category, const QString &query, int limit) const
{
    QVariantList result;
    if (!m_catalog)
        return result;
    struct Ranked {
        const StoreApp *app;
        int score;
    };
    QList<Ranked> ranked;
    const QStringList wish = StoreLogic::wishCategories(query);
    // « de quoi jouer » se cherche comme « jouer »
    const QString bare = StoreLogic::bareQuery(query);
    const QString wanted = bare.isEmpty() ? query : bare;
    for (const StoreApp &app : m_catalog->apps()) {
        if (!shown(app))
            continue;
        if (query.trimmed().isEmpty() && category != "all"_L1 && !category.isEmpty() && app.category != category)
            continue;
        int score = StoreLogic::searchScore(wanted, app.name, app.words());
        // « navigateur » : les navigateurs, même sans le mot dans leur texte
        if (!wish.isEmpty() && std::any_of(wish.cbegin(), wish.cend(),
                [&app](const QString &c) { return app.categories.contains(c); }))
            score = std::max(score, 95);
        if (score > 0)
            ranked.append({&app, score});
    }
    std::stable_sort(ranked.begin(), ranked.end(), [](const Ranked &a, const Ranked &b) {
        if (a.score != b.score)
            return a.score > b.score;
        const int ra = pickRank(*a.app);
        const int rb = pickRank(*b.app);
        if (ra != rb)
            return ra < rb;
        return a.app->verified && !b.app->verified;
    });
    for (const Ranked &item : std::as_const(ranked)) {
        if (limit > 0 && result.size() >= limit)
            break;
        result.append(row(*item.app));
    }
    // L'AUR à la suite, signalé
    if (!query.trimmed().isEmpty()) {
        for (const QVariant &item : aurRows(query, true)) {
            if (limit > 0 && result.size() >= limit)
                break;
            result.append(item);
        }
    }
    return result;
}

QVariantList Store::installedApps(const QString &query) const
{
    QVariantList result;
    if (!m_catalog)
        return result;
    for (const StoreApp &app : m_catalog->apps()) {
        if ((!installedSource(app).isEmpty() || m_operations.contains(app.id))
            && StoreLogic::searchScore(query, app.name, app.words()) > 0)
            result.append(row(app));
    }
    for (const StoreApp &app : sortedAur()) {
        if ((aurInstalled(app) || m_operations.contains(app.id))
            && StoreLogic::searchScore(query, app.name, app.words()) > 0)
            result.append(row(app));
    }
    return result;
}

QVariantList Store::updatableApps(const QString &query) const
{
    QVariantList result;
    if (!m_catalog)
        return result;
    for (const StoreApp &app : m_catalog->apps()) {
        if ((hasUpdate(app) || m_operations.value(app.id).verb == "update"_L1)
            && StoreLogic::searchScore(query, app.name, app.words()) > 0)
            result.append(row(app));
    }
    for (const StoreApp &app : sortedAur()) {
        if ((hasUpdate(app) || m_operations.value(app.id).verb == "update"_L1)
            && StoreLogic::searchScore(query, app.name, app.words()) > 0)
            result.append(row(app));
    }
    return result;
}

int Store::installedCount() const
{
    int count = 0;
    if (m_catalog) {
        for (const StoreApp &app : m_catalog->apps())
            count += installedSource(app).isEmpty() ? 0 : 1;
    }
    for (const StoreApp &app : m_aurApps)
        count += aurInstalled(app) ? 1 : 0;
    return count;
}

int Store::updateCount() const
{
    int count = 0;
    if (m_catalog) {
        for (const StoreApp &app : m_catalog->apps())
            count += hasUpdate(app) ? 1 : 0;
    }
    for (const StoreApp &app : m_aurApps)
        count += hasUpdate(app) ? 1 : 0;
    return count;
}

int Store::systemUpdates() const
{
    return m_pacman ? m_pacman->updateCount() : -1;
}

QVariantMap Store::pick() const
{
    if (!m_catalog)
        return {};
    // Une par jour, parmi celles qui ne sont pas encore là
    QList<const StoreApp *> candidates;
    for (const QString &id : picks) {
        const StoreApp *app = m_catalog->app(id);
        if (app && shown(*app) && installedSource(*app).isEmpty())
            candidates.append(app);
    }
    if (candidates.isEmpty())
        return {};
    return row(*candidates.at(QDate::currentDate().dayOfYear() % candidates.size()));
}

QVariantList Store::sets() const
{
    QVariantList result;
    for (const Set &set : setList) {
        QStringList names;
        QStringList ids;
        int missing = 0;
        for (const QString &id : set.apps) {
            const StoreApp *app = appById(id);
            if (!app || !shown(*app))
                continue;
            names.append(app->name);
            ids.append(id);
            missing += installedSource(*app).isEmpty() ? 1 : 0;
        }
        if (ids.isEmpty())
            continue;
        result.append(QVariantMap{
            {u"id"_s, QString::fromLatin1(set.id)},
            {u"name"_s, QCoreApplication::translate("Store", set.name)},
            {u"apps"_s, names.join(", "_L1)},
            {u"ids"_s, ids},
            {u"missing"_s, missing},
        });
    }
    return result;
}

QVariantList Store::setApps(const QString &set) const
{
    QVariantList result;
    for (const Set &item : setList) {
        if (set != QLatin1StringView(item.id))
            continue;
        for (const QString &id : item.apps) {
            const StoreApp *app = appById(id);
            if (app && shown(*app))
                result.append(row(*app));
        }
    }
    return result;
}

QVariantMap Store::details(const QString &id) const
{
    const StoreApp *app = appById(id);
    if (!app)
        return {};
    QVariantMap result = row(*app);
    if (isAur(*app))
        return aurDetails(*app, result);
    result.insert(u"paragraphs"_s, StoreLogic::paragraphs(app->description));
    result.insert(u"developer"_s, app->developer);
    result.insert(u"license"_s, app->license);
    result.insert(u"verified"_s, app->verified);
    result.insert(u"categoryLabel"_s, StoreLogic::categoryLabel(app->category));

    QVariantList sources;
    QString version;
    const QString source = defaultSource(*app);
    if (!app->flatpakRef.isEmpty() && flatpak()) {
        const auto installed = m_flatpak->installed().constFind(app->flatpakName());
        const bool here = installed != m_flatpak->installed().cend();
        const qint64 size = here ? installed->size : m_flatpak->remote().value(app->flatpakRef).installedSize;
        const QString v = here && !installed->version.isEmpty() ? installed->version : app->version;
        sources.append(QVariantMap{{u"id"_s, flathub}, {u"label"_s, sourceLabel(flathub)},
                                   {u"version"_s, v}, {u"size"_s, StoreLogic::sizeText(size)}});
        if (source == flathub)
            version = v;
    }
    if (!app->archPackage.isEmpty() && m_pacman && m_pacman->available()) {
        const PacmanInfo info = m_pacman->info().value(app->archPackage);
        sources.append(QVariantMap{{u"id"_s, arch}, {u"label"_s, sourceLabel(arch)},
                                   {u"version"_s, info.version}, {u"size"_s, StoreLogic::sizeText(info.installedSize)},
                                   {u"package"_s, app->archPackage}, {u"repo"_s, info.repo}});
        if (source == arch) {
            version = info.version;
            if (app->license.isEmpty())
                result.insert(u"license"_s, info.license);
        }
    }
    result.insert(u"sources"_s, sources);
    result.insert(u"version"_s, version);

    QVariantList permissions;
    if (source == flathub && m_flatpak) {
        const auto list = StoreLogic::flatpakPermissions(m_flatpak->remote().value(app->flatpakRef).metadata);
        for (const auto &p : list)
            permissions.append(QVariantMap{{u"what"_s, p.what}, {u"reach"_s, p.reach},
                                           {u"none"_s, p.none}, {u"wide"_s, p.wide}});
    } else if (source == arch) {
        // Un paquet d'Arch n'a pas de bac à sable : le dire
        permissions.append(QVariantMap{{u"what"_s, tr("tout le système")},
                                       {u"reach"_s, tr("paquet d’Arch, pas de bac à sable")},
                                       {u"none"_s, false}, {u"wide"_s, false}});
    }
    result.insert(u"permissions"_s, permissions);
    return result;
}

QVariantMap Store::aurDetails(const StoreApp &app, QVariantMap result) const
{
    const StoreLogic::AurPackage package = m_aurPackages.value(app.archPackage);
    const QString installed = m_pacman ? m_pacman->foreign().value(app.archPackage) : QString();
    result.insert(u"paragraphs"_s, app.description.isEmpty() ? QStringList() : QStringList{app.description});
    result.insert(u"developer"_s, app.developer);
    result.insert(u"license"_s, app.license);
    result.insert(u"verified"_s, false);
    result.insert(u"categoryLabel"_s, QString());
    result.insert(u"version"_s, installed.isEmpty() ? package.version : installed);
    result.insert(u"sources"_s, QVariantList{QVariantMap{{u"id"_s, aurSource}, {u"label"_s, sourceLabel(aurSource)},
                                                         {u"version"_s, package.version}, {u"size"_s, QString()}}});
    // Pas de bac à sable, et une recette écrite par n'importe qui
    result.insert(u"permissions"_s, QVariantList{QVariantMap{{u"what"_s, tr("tout le système")},
                                                             {u"reach"_s, tr("paquet de l’AUR, pas de bac à sable")},
                                                             {u"none"_s, false}, {u"wide"_s, true}}});
    result.insert(u"warning"_s, tr("Vient de l’AUR : écrit par la communauté, pas vérifié par Arch."));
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
    // Aucune des recettes n'a encore été construite ici
    result.insert(u"recipeKnown"_s, std::any_of(changes.cbegin(), changes.cend(),
                                                [](const RecipeChange &change) { return change.known; }));
    return result;
}

QVariantList Store::find(const QString &query, int limit) const
{
    // Le catalogue, et de l'AUR ce qui est installé ou déjà cherché
    QVariantList result = discover(u"all"_s, query, limit);
    const QString wanted = StoreLogic::folded(query);
    for (QVariant &item : result) {
        QVariantMap map = item.toMap();
        map.insert(u"exact"_s, StoreLogic::folded(map.value(u"name"_s).toString()) == wanted);
        item = map;
    }
    return result;
}

bool Store::run(const StoreApp &app, const QString &verb, const QString &source)
{
    if (m_operations.contains(app.id) || source.isEmpty())
        return false;
    Operation op;
    op.verb = verb;
    op.source = source;
    if (source == flathub) {
        if (!flatpak() || app.flatpakRef.isEmpty())
            return false;
        QString ref = app.flatpakRef;
        if (verb != "install"_L1) {
            const QString installed = m_flatpak->installed().value(app.flatpakName()).ref;
            if (!installed.isEmpty())
                ref = installed;
        }
        op.backendOperation = m_flatpak->run(verb, {ref});
    } else if (source == arch) {
        if (!m_pacman || app.archPackage.isEmpty() || verb == "update"_L1)
            return false;
        op.backendOperation = m_pacman->run(verb, {app.archPackage});
    } else if (source == aurSource) {
        if (!m_pacman || !isAur(app))
            return false;
        // Retirer, c'est pacman ; installer et mettre à jour, construire
        if (verb == "remove"_L1) {
            op.source = arch;
            op.backendOperation = m_pacman->run(verb, {app.archPackage});
        } else {
            if (!m_aur)
                return false;
            op.backendOperation = m_aur->run(verb, app.archPackage);
        }
    } else {
        return false;
    }
    m_operations.insert(app.id, op);
    // Une nouvelle tentative relit la recette
    m_reviews.remove(app.id);
    emit started(app.id, verb);
    bump();
    return true;
}

bool Store::install(const QString &id, const QString &source)
{
    const StoreApp *app = appById(id);
    if (!app || !installedSource(*app).isEmpty())
        return false;
    return run(*app, u"install"_s, source.isEmpty() ? defaultSource(*app) : source);
}

bool Store::remove(const QString &id)
{
    const StoreApp *app = appById(id);
    if (!app)
        return false;
    const QString source = installedSource(*app);
    return !source.isEmpty() && run(*app, u"remove"_s, source);
}

bool Store::update(const QString &id)
{
    const StoreApp *app = appById(id);
    return app && hasUpdate(*app) && run(*app, u"update"_s, installedSource(*app));
}

bool Store::acceptRecipe(const QString &id)
{
    if (!m_aur || !m_reviews.contains(id))
        return false;
    for (const RecipeChange &change : m_reviews.value(id))
        m_aur->approve(change.base, change.fingerprint);
    return update(id);
}

int Store::updateAll()
{
    int count = 0;
    if (!m_catalog)
        return 0;
    for (const StoreApp &app : m_catalog->apps()) {
        if (hasUpdate(app) && run(app, u"update"_s, flathub))
            ++count;
    }
    for (const StoreApp &app : sortedAur()) {
        if (hasUpdate(app) && run(app, u"update"_s, aurSource))
            ++count;
    }
    return count;
}

int Store::installSet(const QString &set)
{
    int count = 0;
    for (const QVariant &item : setApps(set)) {
        const QVariantMap app = item.toMap();
        if (!app.value(u"installed"_s).toBool() && install(app.value(u"id"_s).toString()))
            ++count;
    }
    return count;
}

void Store::cancel(const QString &id)
{
    const auto op = m_operations.constFind(id);
    if (op == m_operations.cend())
        return;
    // Une installation déjà commencée en root (pacman) ne s'arrête pas :
    // elle finit, et « annule » la retirera ensuite
    if (op->source == flathub && m_flatpak)
        m_flatpak->cancel(op->backendOperation);
    else if (op->source == arch && m_pacman)
        m_pacman->cancel(op->backendOperation);
    else if (op->source == aurSource && m_aur)
        m_aur->cancel(op->backendOperation);
}

QString Store::appFor(const QString &source, int operation) const
{
    for (auto it = m_operations.cbegin(); it != m_operations.cend(); ++it) {
        if (it->source == source && it->backendOperation == operation)
            return it.key();
    }
    return {};
}

void Store::backendProgress(const QString &source, int operation, double fraction)
{
    const QString id = appFor(source, operation);
    if (id.isEmpty())
        return;
    m_operations[id].progress = fraction;
    bump();
}

void Store::backendFinished(const QString &source, int operation, bool ok, const QString &error)
{
    const QString id = appFor(source, operation);
    if (id.isEmpty())
        return;
    const QString verb = m_operations.take(id).verb;
    // L'état réel, relu avant d'annoncer la fin
    if (source == flathub && m_flatpak) {
        auto *connection = new QMetaObject::Connection;
        *connection = connect(m_flatpak, &FlatpakBackend::refreshed, this, [this, connection, id, verb, ok, error] {
            disconnect(*connection);
            delete connection;
            if (ok && verb == "update"_L1)
                m_flatpak->checkUpdates();
            emit done(id, verb, ok, error);
        });
        m_flatpak->refresh();
    } else if (m_pacman) {
        auto *connection = new QMetaObject::Connection;
        *connection = connect(m_pacman, &PacmanBackend::refreshed, this, [this, connection, id, verb, ok, error] {
            disconnect(*connection);
            delete connection;
            emit done(id, verb, ok, error);
        });
        m_pacman->refresh();
    }
    bump();
}

bool Store::launch(const QString &id)
{
    const StoreApp *app = appById(id);
    if (!app)
        return false;
    const QString source = installedSource(*app);
    QString desktop = source == flathub ? app->flatpakName() : app->desktopId;
    if (desktop.endsWith(".desktop"_L1))
        desktop.chop(8);
    if (const KService::Ptr service = KService::serviceByDesktopName(desktop)) {
        auto *job = new KIO::ApplicationLauncherJob(service);
        job->start();
        return true;
    }
    if (source == flathub)
        return QProcess::startDetached(u"flatpak"_s, {u"run"_s, app->flatpakName()});
    // Arch et l'AUR : le fichier .desktop que le paquet installe
    if (m_pacman && m_pacman->available() && !app->archPackage.isEmpty()) {
        QProcess files;
        files.start(QStandardPaths::findExecutable(u"pacman"_s), {u"-Qlq"_s, u"--"_s, app->archPackage});
        files.waitForFinished(3000);
        for (const QByteArray &line : files.readAllStandardOutput().split('\n')) {
            const QString path = QString::fromUtf8(line.trimmed());
            if (!path.startsWith("/usr/share/applications/"_L1) || !path.endsWith(".desktop"_L1))
                continue;
            if (const KService::Ptr service = KService::serviceByDesktopPath(path)) {
                auto *job = new KIO::ApplicationLauncherJob(service);
                job->start();
                return true;
            }
        }
    }
    return false;
}

void Store::checkUpdates()
{
    if (m_flatpak) {
        ++m_checking;
        m_flatpak->checkUpdates();
    }
    if (m_pacman) {
        ++m_checking;
        m_pacman->checkUpdates();
    }
    // Les versions de l'AUR, pour ce qui en vient
    if (m_aur && m_pacman && !m_pacman->foreign().isEmpty())
        describeAur(m_pacman->foreign().keys());
    bump();
}

bool Store::updateSystem()
{
    return SystemUpdate::start(nashiTerminal());
}
