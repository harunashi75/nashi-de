#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

class FavoritesManager : public QObject
{
    Q_OBJECT

    Q_PROPERTY(
        QStringList favorites
        READ favorites
        NOTIFY favoritesChanged
    )

public:
    explicit FavoritesManager(QObject *parent = nullptr);

    QStringList favorites() const;

    Q_INVOKABLE bool isFavorite(const QString &desktopId) const;
    Q_INVOKABLE void addFavorite(const QString &desktopId);
    Q_INVOKABLE void removeFavorite(const QString &desktopId);
    Q_INVOKABLE void toggleFavorite(const QString &desktopId);
    // Place un favori à la position qu'occupe targetId
    Q_INVOKABLE void moveFavorite(const QString &desktopId, const QString &targetId);

signals:
    void favoritesChanged();

private:
    void load();
    void save();

    QStringList m_favorites;
};