#pragma once

#include <QObject>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// Le Lecteur ouvre une chose et sa surface s'adapte : une page (PDF), une
// image ou un film (audio et vidéo). ReaderFiles dit ce qu'est un fichier,
// et fait passer une demande d'ouverture d'une surface à une autre : une
// image déposée sur une page s'ouvre dans sa propre surface.
class ReaderFiles : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit ReaderFiles(QObject *parent = nullptr);

    // « page », « image », « film », « workshop » (une page .odt ou un tableau
    // .ods, que l'Atelier ouvre), ou "" pour ce que le Lecteur ne sait pas lire. Un dossier prend la nature de ce qu'il contient le plus.
    Q_INVOKABLE static QString kind(const QUrl &url);

    // Ce qui n'est pas de cette nature, dans l'ordre
    Q_INVOKABLE static QList<QUrl> others(const QList<QUrl> &urls, const QString &kind);

    // Les motifs de tout ce que le Lecteur sait ouvrir (sélecteur de fichiers)
    Q_INVOKABLE static QStringList patterns();

    // L'aperçu d'un film que Lieux (ou un autre logiciel) a déjà gardé, dans
    // ~/.cache/thumbnails ; vide s'il n'y en a pas, ou s'il a vieilli
    Q_INVOKABLE static QUrl savedPreview(const QUrl &url);

    // Combien de choses dans un dossier, sans les fichiers cachés
    Q_INVOKABLE static int count(const QUrl &folder);

    // Demande d'ouvrir ces fichiers, chacun dans la bonne surface
    Q_INVOKABLE void route(const QList<QUrl> &urls);

    // Les pages .odt et tableaux .ods vont à l'Atelier : on les crée et on
    // les modifie là-bas
    Q_INVOKABLE static bool toWorkshop(const QList<QUrl> &urls);

signals:
    void openRequested(const QList<QUrl> &urls);
};
