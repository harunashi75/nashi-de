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
    Q_INVOKABLE static QVariantList entries(const QUrl &folder, const QString &filter);
    // Fichiers à ajouter à la playlist : un dossier donne ses médias
    // (sans ses sous-dossiers), le reste est écarté
    Q_INVOKABLE static QList<QUrl> expand(const QList<QUrl> &urls);
    Q_INVOKABLE static QString name(const QUrl &url);
    Q_INVOKABLE static QString path(const QUrl &folder);
    Q_INVOKABLE static QUrl parentFolder(const QUrl &folder);
};
