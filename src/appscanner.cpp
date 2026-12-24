#include "appscanner.h"
#include "collation.h"

#include <KApplicationTrader>
#include <KDirWatch>
#include <KService>
#include <QSettings>
#include <QStandardPaths>

#include <algorithm>

namespace
{
// Catégorie principale affichée sous le nom dans la Library,
// déduite des Categories= du fichier .desktop (ordre de priorité).
QString displayCategory(const QStringList &categories)
{
    struct Rule { const char *key; const char *label; };

    static const Rule rules[] = {
        { "Game", QT_TRANSLATE_NOOP("AppListModel", "Jeux") },
        { "Development", QT_TRANSLATE_NOOP("AppListModel", "Développement") },
        { "Graphics", QT_TRANSLATE_NOOP("AppListModel", "Création") },
        { "AudioVideo", QT_TRANSLATE_NOOP("AppListModel", "Multimédia") },
        { "Audio", QT_TRANSLATE_NOOP("AppListModel", "Multimédia") },
        { "Video", QT_TRANSLATE_NOOP("AppListModel", "Multimédia") },
        { "Network", QT_TRANSLATE_NOOP("AppListModel", "Internet") },
        { "Office", QT_TRANSLATE_NOOP("AppListModel", "Bureautique") },
        { "Education", QT_TRANSLATE_NOOP("AppListModel", "Éducation") },
        { "Science", QT_TRANSLATE_NOOP("AppListModel", "Science") },
        { "Settings", QT_TRANSLATE_NOOP("AppListModel", "Système") },
        { "System", QT_TRANSLATE_NOOP("AppListModel", "Système") },
        { "Utility", QT_TRANSLATE_NOOP("AppListModel", "Utilitaires") },
    };

    for (const Rule &rule : rules) {
        if (categories.contains(QLatin1String(rule.key)))
            return QString::fromUtf8(rule.label);
    }

    return QStringLiteral(QT_TRANSLATE_NOOP("AppListModel", "Autres"));
}
}

AppListModel::AppListModel(QObject *parent)
    : QAbstractListModel(parent)
{
    loadApplications();

    // Rien d'autre ne le dit : la session n'a pas kded. Une installation
    // écrit plusieurs fichiers : on relit une fois, quand ça se calme. Plus
    // de 1,5 s, car KSycoca ne revérifie pas ses dossiers plus souvent
    m_reload.setSingleShot(true);
    m_reload.setInterval(2000);
    connect(&m_reload, &QTimer::timeout, this, &AppListModel::loadApplications);
    auto *watch = new KDirWatch(this);
    const auto changed = [this] { m_reload.start(); };
    connect(watch, &KDirWatch::dirty, this, changed);
    connect(watch, &KDirWatch::created, this, changed);
    connect(watch, &KDirWatch::deleted, this, changed);
    const QStringList folders = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    for (const QString &folder : folders)
        watch->addDir(folder);
}

int AppListModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;

    return m_apps.count();
}

QVariant AppListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_apps.count())
        return {};

    const AppItem &item = m_apps.at(index.row());

    switch (role)
    {
    case NameRole:
        return item.name;

    case ExecRole:
        return item.exec;

    case IconRole:
        return item.icon;

    case DesktopIdRole:
        return item.desktopId;

    // Clé interne en français, traduite à l'affichage
    case CategoryRole:
        return tr(item.category.toUtf8().constData());

    case LaunchCountRole:
        return item.launchCount;

    case LastUsedRole:
        return item.lastUsed;

    default:
        return {};
    }
}

QHash<int, QByteArray> AppListModel::roleNames() const
{
    return {
        { NameRole, "appName" },
        { ExecRole, "appExec" },
        { IconRole, "appIcon" },
        { DesktopIdRole, "desktopId" },
        { CategoryRole, "appCategory" },
        { LaunchCountRole, "launchCount" },
        { LastUsedRole, "lastUsed" }
    };
}

void AppListModel::loadApplications()
{
    beginResetModel();

    m_apps.clear();

    const KService::List services =
        KApplicationTrader::query(
            [](const KService::Ptr &service)
            {
                if (!service)
                    return false;

                if (!service->isApplication())
                    return false;

                if (service->noDisplay())
                    return false;

                if (!service->showInCurrentDesktop())
                    return false;

                if (!service->showOnCurrentPlatform())
                    return false;

                return true;
            }
        );
    
    QSettings settings;

    for (const KService::Ptr &service : services)
    {
        if (!service)
            continue;

        AppItem app;

        app.name = service->name();
        app.exec = service->exec();
        app.icon = service->icon();
        app.desktopId = service->desktopEntryName();
        app.category = displayCategory(service->categories());

        const QString usageKey = QStringLiteral("launcher/usage/%1/").arg(app.desktopId);

        app.launchCount = settings.value(usageKey + "launchCount", 0).toInt();

        app.lastUsed = settings.value(usageKey + "lastUsed").toDateTime();

        if (app.name.isEmpty())
            continue;

        if (app.exec.isEmpty())
            continue;

        m_apps.append(app);
    }

    std::sort(
        m_apps.begin(),
        m_apps.end(),
        [](const AppItem &a, const AppItem &b)
        {
            return Nashi::compareNames(a.name, b.name) < 0;
        }
    );

    endResetModel();
}

void AppListModel::refreshUsage()
{
    if (m_apps.isEmpty())
        return;

    QSettings settings;

    for (int i = 0; i < m_apps.size(); ++i)
    {
        AppItem &app = m_apps[i];

        const QString usageKey = QStringLiteral("launcher/usage/%1/").arg(app.desktopId);

        const int newCount = settings.value(usageKey + "launchCount", 0).toInt();

        const QDateTime newLastUsed = settings.value(usageKey + "lastUsed").toDateTime();

        if (app.launchCount == newCount &&
            app.lastUsed == newLastUsed)
        {
            continue;
        }

        app.launchCount = newCount;
        app.lastUsed = newLastUsed;

        const QModelIndex modelIndex = index(i);

        emit dataChanged(
            modelIndex,
            modelIndex,
            {
                LaunchCountRole,
                LastUsedRole
            }
        );
    }
}

QVariantList AppListModel::recentApplications() const
{
    QVector<const AppItem *> recent;
    for (const AppItem &app : m_apps) {
        if (app.lastUsed.isValid())
            recent.append(&app);
    }

    const auto end = recent.begin() + qMin<qsizetype>(4, recent.size());
    std::partial_sort(recent.begin(), end, recent.end(),
        [](const AppItem *left, const AppItem *right) {
            return left->lastUsed > right->lastUsed;
        });

    QVariantList result;
    for (auto app = recent.begin(); app != end; ++app) {
        result.append(QVariantMap {
            { "name", (*app)->name },
            { "desktopId", (*app)->desktopId },
        });
    }

    return result;
}

QVariantList AppListModel::sections() const
{
    static const char *const order[] = {
        QT_TRANSLATE_NOOP("AppListModel", "Internet"), QT_TRANSLATE_NOOP("AppListModel", "Bureautique"),
        QT_TRANSLATE_NOOP("AppListModel", "Création"), QT_TRANSLATE_NOOP("AppListModel", "Multimédia"),
        QT_TRANSLATE_NOOP("AppListModel", "Développement"), QT_TRANSLATE_NOOP("AppListModel", "Jeux"),
        QT_TRANSLATE_NOOP("AppListModel", "Éducation"), QT_TRANSLATE_NOOP("AppListModel", "Science"),
        QT_TRANSLATE_NOOP("AppListModel", "Utilitaires"), QT_TRANSLATE_NOOP("AppListModel", "Système"),
        QT_TRANSLATE_NOOP("AppListModel", "Autres"),
    };

    QVariantList result;
    for (const char *label : order) {
        const QString name = QString::fromUtf8(label);
        QVariantList apps;
        // m_apps est trié par nom : les sections le sont aussi
        for (const AppItem &app : m_apps) {
            if (app.category == name) {
                apps.append(QVariantMap {
                    { "desktopId", app.desktopId },
                    { "name", app.name },
                    { "icon", app.icon },
                });
            }
        }
        if (!apps.isEmpty())
            result.append(QVariantMap { { "name", tr(label) }, { "apps", apps } });
    }

    return result;
}

QVariantMap AppListModel::appByDesktopId(const QString &desktopId) const
{
    for (const AppItem &app : m_apps)
    {
        if (app.desktopId != desktopId)
            continue;

        return {
            { "name", app.name },
            { "icon", app.icon },
            { "desktopId", app.desktopId }
        };
    }

    return {};
}