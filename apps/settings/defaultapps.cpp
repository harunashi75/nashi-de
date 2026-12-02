#include "defaultapps.h"

#include "settingscommand.h"

#include <KApplicationTrader>
#include <KConfig>
#include <KConfigGroup>
#include <KSycoca>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QVariantMap>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace
{
struct Category
{
    QString id;
    const char *title;
    QStringList types;
};

const Category categories[] = {
    {u"web"_s, QT_TRANSLATE_NOOP("DefaultApps", "Navigateur web"),
        {u"x-scheme-handler/http"_s, u"x-scheme-handler/https"_s}},
    {u"mail"_s, QT_TRANSLATE_NOOP("DefaultApps", "Courrier électronique"), {u"x-scheme-handler/mailto"_s}},
    {u"files"_s, QT_TRANSLATE_NOOP("DefaultApps", "Gestionnaire de fichiers"), {u"inode/directory"_s}},
    {u"text"_s, QT_TRANSLATE_NOOP("DefaultApps", "Fichiers texte"), {u"text/plain"_s}},
    {u"pdf"_s, QT_TRANSLATE_NOOP("DefaultApps", "Documents PDF"), {u"application/pdf"_s}},
    {u"images"_s, QT_TRANSLATE_NOOP("DefaultApps", "Images JPEG et PNG"), {u"image/jpeg"_s, u"image/png"_s}},
    {u"audio"_s, QT_TRANSLATE_NOOP("DefaultApps", "Fichiers MP3"), {u"audio/mpeg"_s}},
    {u"video"_s, QT_TRANSLATE_NOOP("DefaultApps", "Vidéos MP4"), {u"video/mp4"_s}},
};

QString preferenceFile()
{
    const auto desktop = qEnvironmentVariable("XDG_CURRENT_DESKTOP").section(u':', 0, 0).toLower();
    static const QRegularExpression valid(u"^[a-z0-9_-]+$"_s);
    const auto file = valid.match(desktop).hasMatch() ? desktop + u"-mimeapps.list"_s : u"mimeapps.list"_s;
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u'/' + file;
}

KService::List compatible(const QStringList &types)
{
    auto offers = KApplicationTrader::queryByMimeType(types.first());
    for (auto it = std::next(types.cbegin()); it != types.cend(); ++it) {
        QSet<QString> matching;
        const auto additional = KApplicationTrader::queryByMimeType(*it);
        for (const auto &service : additional)
            matching.insert(service->storageId());
        offers.removeIf([&matching](const KService::Ptr &service) { return !matching.contains(service->storageId()); });
    }
    return offers;
}

QVariantMap describe(const Category &category)
{
    QString first;
    bool mixed = false;
    for (const auto &type : category.types) {
        const auto service = KApplicationTrader::preferredService(type);
        const auto id = service ? service->storageId() : QString{};
        if (type == category.types.first())
            first = id;
        else if (first != id)
            mixed = true;
    }

    const auto offers = compatible(category.types);
    QVariantList choices;
    for (const auto &service : offers) {
        if (!service->noDisplay() || (!mixed && first == service->storageId()))
            choices.append(QVariantMap{{u"id"_s, service->storageId()}, {u"label"_s, service->name()}});
    }
    return {{u"id"_s, category.id}, {u"title"_s, QCoreApplication::translate("DefaultApps", category.title)},
            {u"choices"_s, choices}, {u"selected"_s, mixed ? QString{} : first}, {u"mixed"_s, mixed}};
}
}

DefaultApps::DefaultApps(QObject *parent)
    : QObject(parent)
{
    connect(KSycoca::self(), &KSycoca::databaseChanged, this, &DefaultApps::refresh, Qt::QueuedConnection);
    refresh();
}

void DefaultApps::refresh()
{
    if (m_busy)
        return;

    QVariantList data;
    for (const auto &category : ::categories)
        data.append(describe(category));
    if (data != m_categories) {
        m_categories = std::move(data);
        emit changed();
    }
}

void DefaultApps::select(const QString &id, const QString &desktopId)
{
    if (m_busy)
        return;

    const auto category = std::find_if(std::begin(::categories), std::end(::categories),
        [&id](const Category &category) { return category.id == id; });
    if (category == std::end(::categories))
        return;

    const auto apps = compatible(category->types);
    if (!std::any_of(apps.cbegin(), apps.cend(),
        [&desktopId](const KService::Ptr &app) { return app->storageId() == desktopId; }))
        return;

    KConfig config(preferenceFile(), KConfig::SimpleConfig);
    auto defaults = config.group(u"Default Applications"_s);
    for (const auto &type : category->types) {
        if (defaults.isEntryImmutable(type)) {
            emit failed(tr("Cette association est verrouillée."));
            return;
        }
    }
    for (const auto &type : category->types) {
        auto values = defaults.readXdgListEntry(type);
        values.removeAll(desktopId);
        values.prepend(desktopId);
        defaults.writeXdgListEntry(type, values);
    }
    if (!config.sync()) {
        config.markAsClean();
        emit failed(tr("Impossible d’enregistrer l’application par défaut."));
        return;
    }

    m_busy = true;
    emit changed();
    SettingsCommand::run(this, u"kbuildsycoca6"_s, {}, [this, desktopId, group = category->types](SettingsCommand::Result) {
        m_busy = false;
        refresh();
        emit changed();
        for (const auto &type : group) {
            const auto app = KApplicationTrader::preferredService(type);
            if (!app || app->storageId() != desktopId) {
                emit failed(tr("Le choix est enregistré. La session n’a pas encore actualisé cette association."));
                return;
            }
        }
    }, 15000);
}
