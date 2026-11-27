#include "favoritesmanager.h"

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

void FavoritesManager::load()
{
    QSettings settings;

    m_favorites =
        settings.value("launcher/favorites").toStringList();
}

void FavoritesManager::save()
{
    QSettings settings;

    settings.setValue(
        "launcher/favorites",
        m_favorites
    );
}