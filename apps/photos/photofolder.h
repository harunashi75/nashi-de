#pragma once

#include <QList>
#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// Dossiers et images pour Nashi Photos : sélecteur de fichiers et
// liste des images à parcourir
class PhotoFolder : public QObject
{
    Q_OBJECT
    QML_ELEMENT

public:
    using QObject::QObject;

    // Dossiers puis images, sans les fichiers cachés, filtrés par nom
    Q_INVOKABLE static QVariantList entries(const QUrl &folder, const QString &filter);
    // Images à parcourir : une seule image amène celles de son dossier,
    // plusieurs sont gardées telles quelles ; un dossier donne son contenu
    Q_INVOKABLE static QList<QUrl> album(const QList<QUrl> &urls);
    // Les images d'un dossier et de ses sous-dossiers, des plus récentes aux
    // plus anciennes (vue Orbite) : { url, name, folder, modified (ms) }
    Q_INVOKABLE static QVariantList timeline(const QUrl &folder);
    Q_INVOKABLE static bool isImage(const QUrl &url);
    Q_INVOKABLE static QString path(const QUrl &folder);
    Q_INVOKABLE static QUrl parentFolder(const QUrl &folder);
};
