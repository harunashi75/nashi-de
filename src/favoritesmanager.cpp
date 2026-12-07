#include "favoritesmanager.h"

#include <KService>
#include <QSettings>

FavoritesManager::FavoritesManager(QObject *parent)
    : QObject(parent)
{
    load();
}

QStringList FavoritesManager::favorites() const
{
    return m_favorites;
}

bool FavoritesManager::isFavorite(const QString &desktopId) const
{
    return m_favorites.contains(desktopId);
}

void FavoritesManager::addFavorite(const QString &desktopId)
{
    if (desktopId.isEmpty())
        return;

    if (m_favorites.contains(desktopId))
        return;

    m_favorites.append(desktopId);

    save();
    emit favoritesChanged();
}

void FavoritesManager::removeFavorite(const QString &desktopId)
{
    if (!m_favorites.removeOne(desktopId))
        return;

    save();
    emit favoritesChanged();
}

void FavoritesManager::toggleFavorite(const QString &desktopId)
{
    if (isFavorite(desktopId))
        removeFavorite(desktopId);
    else
        addFavorite(desktopId);
}

void FavoritesManager::moveFavorite(const QString &desktopId, const QString &targetId)
{
    const auto from = m_favorites.indexOf(desktopId);
    const auto to = m_favorites.indexOf(targetId);
    if (from < 0 || to < 0 || from == to)
        return;

    m_favorites.move(from, to);

    save();
    emit favoritesChanged();
}

void FavoritesManager::load()
{
    QSettings settings;

    const auto key = QStringLiteral("launcher/favorites");
    if (settings.contains(key)) {
        m_favorites = settings.value(key).toStringList();

        // Nashi Settings avait un bouton fixe dans le dock : il devient une
        // application épinglée comme les autres, une seule fois. L'utilisateur
        // qui le retire ensuite ne le revoit plus.
        const auto migrated = QStringLiteral("launcher/settingsPinned");
        if (!settings.value(migrated, false).toBool()) {
            const QString id = QStringLiteral("org.nashi.Settings");
            if (!m_favorites.contains(id) && KService::serviceByDesktopName(id)) {
                m_favorites.append(id);
                settings.setValue(key, m_favorites);
            }
            settings.setValue(migrated, true);
        }
        return;
    }

    // La première session épingle les applications disponibles pour la suite.
    // L'installateur n'existe que sur la clé live : il y passe en premier.
    const QList<QStringList> suggested = {
        { "org.nashi.Install" },
        { "org.nashi.Files", "org.kde.dolphin", "org.gnome.Nautilus" },
        { "org.nashi.Browser", "firefox", "org.kde.falkon", "chromium" },
        { "org.nashi.Terminal", "org.kde.konsole", "org.gnome.Console" },
        { "org.nashi.Media", "vlc", "org.kde.haruna" },
        { "org.nashi.Photos", "org.kde.gwenview", "org.gnome.Loupe" },
        { "org.nashi.PDF", "org.kde.okular", "org.gnome.Evince" },
        { "org.nashi.Notes", "org.kde.knotes" },
        { "org.nashi.Calculator", "org.kde.kcalc", "org.gnome.Calculator" },
        { "org.nashi.Editor", "org.kde.kate", "org.gnome.TextEditor" },
        { "org.nashi.Calendar", "org.kde.korganizer", "org.gnome.Calendar" },
        { "org.nashi.Store", "org.kde.discover", "org.gnome.Software" },
        { "org.nashi.Settings" },
    };

    for (const auto &alternatives : suggested) {
        for (const auto &id : alternatives) {
            const auto service = KService::serviceByDesktopName(id);
            if (service && !service->noDisplay()) {
                m_favorites.append(id);
                break;
            }
        }
    }

    settings.setValue(QStringLiteral("launcher/settingsPinned"), true);
}

void FavoritesManager::save()
{
    QSettings settings;

    settings.setValue(
        "launcher/favorites",
        m_favorites
    );
}