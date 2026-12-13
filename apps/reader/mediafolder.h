#pragma once

#include <QList>
#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// Dossiers et fichiers audio ou vidéo pour Nashi Media
class MediaFolder : public QObject
{
    Q_OBJECT
    QML_ELEMENT

public:
    using QObject::QObject;

    // Dossiers puis médias, sans les fichiers cachés, filtrés par nom
    Q_INVOKABLE static QVariantList entries(const QUrl &folder, const QString &filter, bool subtitles = false);
    // Fichiers à ajouter à la playlist : un dossier donne ses médias
    // (sans ses sous-dossiers), une liste M3U/PLS ses entrées, une
    // adresse réseau est gardée telle quelle, le reste est écarté
    Q_INVOKABLE static QList<QUrl> expand(const QList<QUrl> &urls);
    Q_INVOKABLE static QString name(const QUrl &url);
    // Nom sans extension, pour l'affichage
    Q_INVOKABLE static QString baseName(const QUrl &url);
    Q_INVOKABLE static bool isSubtitle(const QUrl &url);
    // Sous-titres du même dossier dont le nom commence comme celui du média
    Q_INVOKABLE static QVariantList subtitlesFor(const QUrl &media);
    // Nom d'une langue (QLocale::Language) dans sa propre langue
    Q_INVOKABLE static QString languageName(int language);
    Q_INVOKABLE static QString path(const QUrl &folder);
    Q_INVOKABLE static QUrl parentFolder(const QUrl &folder);
};
