#include "store.h"

#include "aurbackend.h"
#include "flatpakbackend.h"
#include "pacmanbackend.h"
#include "services/systemupdate.h"
#include "storelogic.h"
#include "storesources.h"

#include <KIO/ApplicationLauncherJob>
#include <KService>

#include <QCoreApplication>
#include <QProcess>
#include <QStandardPaths>

using namespace Qt::StringLiterals;
using namespace StoreSources;

namespace
{

QString nashiTerminal()
{
    const QString here = QCoreApplication::applicationDirPath();
    const QString found = QStandardPaths::findExecutable(u"nashi-terminal"_s, {here, here + u"/../terminal"_s});
    return found.isEmpty() ? QStandardPaths::findExecutable(u"nashi-terminal"_s) : found;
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
    if (m_reviewVerbs.value(id) == "install"_L1)
        return install(id, aurSource);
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
