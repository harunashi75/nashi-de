#include "store.h"

// Ce que la surface montre : les listes, les ensembles et la fiche d'un logiciel

#include "flatpakbackend.h"
#include "pacmanbackend.h"
#include "storelogic.h"
#include "storesources.h"

#include <QCoreApplication>
#include <QDate>

#include <algorithm>

using namespace Qt::StringLiterals;
using namespace StoreSources;

namespace
{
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
        // Flathub dit si l'éditeur a prouvé que ce paquet est le sien
        {u"verified"_s, source == flathub && app.verified},
        {u"unverified"_s, source == flathub && !app.verified},
        // Plusieurs sources : la personne choisit dans la fiche
        {u"choice"_s, installedSource(app).isEmpty() && !app.flatpakRef.isEmpty() && flatpak()
                          && !app.archPackage.isEmpty() && m_pacman && m_pacman->available()},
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
                                   {u"version"_s, v}, {u"size"_s, StoreLogic::sizeText(size)},
                                   {u"about"_s, sourceAbout(flathub, {})},
                                   {u"verified"_s, app->verified}, {u"unverified"_s, !app->verified}});
        if (source == flathub)
            version = v;
    }
    if (!app->archPackage.isEmpty() && m_pacman && m_pacman->available()) {
        const PacmanInfo info = m_pacman->info().value(app->archPackage);
        sources.append(QVariantMap{{u"id"_s, arch}, {u"label"_s, sourceLabel(arch)},
                                   {u"version"_s, info.version}, {u"size"_s, StoreLogic::sizeText(info.installedSize)},
                                   {u"package"_s, app->archPackage}, {u"repo"_s, info.repo},
                                   {u"about"_s, sourceAbout(arch, info.repo.isEmpty() ? app->archRepo : info.repo)}});
        if (source == arch) {
            version = info.version;
            if (app->license.isEmpty())
                result.insert(u"license"_s, info.license);
        }
    }
    // Celle que le Store prendrait de lui-même d'abord
    std::stable_partition(sources.begin(), sources.end(),
        [&source](const QVariant &s) { return s.toMap().value(u"id"_s).toString() == source; });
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
