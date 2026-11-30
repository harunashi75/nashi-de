#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// Images proposées dans Réglages > Fond d'écran : paquets de fonds
// d'écran KDE (/usr/share/wallpapers, ~/.local/share/wallpapers) et
// images posées dans ~/Pictures et ~/Pictures/Wallpapers.
//
// Chaque entrée : { path, name }
class WallpaperLibrary : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QVariantList images READ images NOTIFY imagesChanged)

public:
    explicit WallpaperLibrary(QObject *parent = nullptr);

    QVariantList images() const;

    Q_INVOKABLE void reload();

signals:
    void imagesChanged();

private:
    QVariantList m_images;
};
