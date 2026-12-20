#include "catalog.h"

#include "storelogic.h"

#include <AppStreamQt/bundle.h>
#include <AppStreamQt/component.h>
#include <AppStreamQt/component-box.h>
#include <AppStreamQt/developer.h>
#include <AppStreamQt/launchable.h>
#include <AppStreamQt/pool.h>
#include <AppStreamQt/release-list.h>
#include <AppStreamQt/release.h>

#include <QLocale>
#include <QSet>

#include <algorithm>

using namespace Qt::StringLiterals;

QString StoreApp::words() const
{
    return summary + u' ' + keywords.join(u' ') + u' ' + categories.join(u' ') + u' '
        + StoreLogic::kindWord(categories) + u' ' + StoreLogic::categoryLabel(category);
}

StoreCatalog::StoreCatalog(QObject *parent)
    : QObject(parent)
{
}

StoreCatalog::~StoreCatalog() = default;

void StoreCatalog::load()
{
    if (m_loading)
        return;
    m_loading = true;
    m_pool = std::make_unique<AppStream::Pool>();
    // La langue de Nashi, pas forcément celle du système
    m_pool->setLocale(QLocale().name());
    connect(m_pool.get(), &AppStream::Pool::loadFinished, this, [this](bool) {
        build();
        m_loading = false;
        m_ready = true;
        // Tout est copié : le catalogue d'AppStream peut partir
        m_pool.release()->deleteLater();
        emit loaded();
    });
    m_pool->loadAsync();
}

void StoreCatalog::build()
{
    QList<StoreApp> apps;
    QHash<QString, qsizetype> byId;
    const AppStream::ComponentBox box = m_pool->componentsByKind(AppStream::Component::KindDesktopApp);
    for (const AppStream::Component &component : box) {
        const QString id = StoreLogic::normalizedId(component.id());
        // Les apps de Nashi sont déjà là
        if (id.isEmpty() || id.startsWith("org.nashi."_L1))
            continue;
        const QString origin = component.origin();
        QString flatpakRef;
        QString archPackage;
        QString archRepo;
        if (origin == "flathub"_L1) {
            flatpakRef = component.bundle(AppStream::Bundle::KindFlatpak).id();
            if (!flatpakRef.startsWith("app/"_L1))
                continue;
        } else if (origin.startsWith("archlinux-arch-"_L1)) {
            const QStringList packages = component.packageNames();
            if (packages.isEmpty())
                continue;
            archPackage = packages.first();
            archRepo = origin.mid(15);
        } else {
            continue;
        }

        qsizetype at = byId.value(id, -1);
        if (at < 0) {
            StoreApp app;
            app.id = id;
            at = apps.size();
            byId.insert(id, at);
            apps.append(app);
        }
        StoreApp &app = apps[at];
        // Flathub d'abord pour les textes : ils sont souvent plus récents
        const bool lead = app.name.isEmpty() || !flatpakRef.isEmpty();
        if (lead) {
            app.name = component.name();
            app.summary = component.summary();
            if (!component.description().isEmpty())
                app.description = component.description();
            if (!component.developer().name().isEmpty())
                app.developer = component.developer().name();
            if (!component.projectLicense().isEmpty())
                app.license = component.projectLicense();
            app.categories = component.categories();
            app.keywords = component.keywords();
            if (const auto release = component.releasesPlain().indexSafe(0))
                app.version = release->version();
        }
        if (!flatpakRef.isEmpty()) {
            app.flatpakRef = flatpakRef;
            app.verified = component.customValue(u"flathub::verification::verified"_s) == "true"_L1;
        }
        if (!archPackage.isEmpty() && app.archPackage.isEmpty()) {
            app.archPackage = archPackage;
            app.archRepo = archRepo;
            const QStringList entries = component.launchable(AppStream::Launchable::KindDesktopId).entries();
            if (!entries.isEmpty())
                app.desktopId = entries.first();
        }
    }

    // Le même logiciel sous deux identifiants (« librewolf.desktop » dans Arch,
    // « io.gitlab.librewolf-community » sur Flathub) : un seul, s'ils portent
    // le même nom et que chacun n'a que l'autre source
    QHash<QString, qsizetype> byName;
    QList<StoreApp> merged;
    merged.reserve(apps.size());
    for (StoreApp &app : apps) {
        if (app.name.isEmpty())
            continue;
        const QString key = StoreLogic::folded(app.name);
        const qsizetype other = byName.value(key, -1);
        if (other >= 0) {
            StoreApp &first = merged[other];
            const bool complement = (first.flatpakRef.isEmpty() != app.flatpakRef.isEmpty())
                && (first.archPackage.isEmpty() != app.archPackage.isEmpty())
                && StoreLogic::categoryOf(first.categories) == StoreLogic::categoryOf(app.categories);
            if (complement) {
                first.aliases.append(app.id);
                if (first.flatpakRef.isEmpty()) {
                    first.flatpakRef = app.flatpakRef;
                    first.verified = app.verified;
                } else {
                    first.archPackage = app.archPackage;
                    first.archRepo = app.archRepo;
                    first.desktopId = app.desktopId;
                }
                continue;
            }
        }
        app.category = StoreLogic::categoryOf(app.categories);
        if (other < 0)
            byName.insert(key, merged.size());
        merged.append(std::move(app));
    }
    for (StoreApp &app : merged) {
        if (app.desktopId.isEmpty() && !app.flatpakRef.isEmpty())
            app.desktopId = app.flatpakName() + u".desktop"_s;
    }

    std::sort(merged.begin(), merged.end(), [](const StoreApp &a, const StoreApp &b) {
        return QString::localeAwareCompare(a.name, b.name) < 0;
    });
    m_apps = std::move(merged);
    index();
}

void StoreCatalog::index()
{
    m_byId.clear();
    m_byArch.clear();
    m_byFlatpak.clear();
    for (qsizetype i = 0; i < m_apps.size(); ++i) {
        const StoreApp &app = m_apps.at(i);
        m_byId.insert(app.id.toLower(), i);
        for (const QString &alias : app.aliases)
            m_byId.insert(alias.toLower(), i);
        if (!app.archPackage.isEmpty())
            m_byArch.insert(app.archPackage, i);
        if (!app.flatpakRef.isEmpty())
            m_byFlatpak.insert(app.flatpakName(), i);
    }
}

const StoreApp *StoreCatalog::app(const QString &id) const
{
    const qsizetype at = m_byId.value(id.toLower(), -1);
    return at < 0 ? nullptr : &m_apps.at(at);
}

const StoreApp *StoreCatalog::byArchPackage(const QString &package) const
{
    const qsizetype at = m_byArch.value(package, -1);
    return at < 0 ? nullptr : &m_apps.at(at);
}

const StoreApp *StoreCatalog::byFlatpakName(const QString &name) const
{
    const qsizetype at = m_byFlatpak.value(name, -1);
    return at < 0 ? nullptr : &m_apps.at(at);
}

void StoreCatalog::setApps(const QList<StoreApp> &apps)
{
    m_apps = apps;
    for (StoreApp &app : m_apps) {
        if (app.category.isEmpty())
            app.category = StoreLogic::categoryOf(app.categories);
    }
    index();
    m_ready = true;
    emit loaded();
}

void StoreCatalog::keepArchPackages(const QSet<QString> &available)
{
    QList<StoreApp> kept;
    kept.reserve(m_apps.size());
    for (StoreApp &app : m_apps) {
        if (!app.archPackage.isEmpty() && !available.contains(app.archPackage)) {
            app.archPackage.clear();
            app.archRepo.clear();
        }
        if (!app.archPackage.isEmpty() || !app.flatpakRef.isEmpty())
            kept.append(std::move(app));
    }
    m_apps = std::move(kept);
    index();
}
