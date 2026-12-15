#pragma once

#include <QList>
#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// Ce que Lieux calcule sans interface : les adresses, le lieu où l'on est
// et le fil qui y mène, la sélection, ce qu'un disque a de libre. Le QML
// (qml/Main.qml) n'y garde que l'affichage. Testé seul (tst_placelogic).
class PlaceLogic final : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    // Le dernier nom d'une adresse, décodé (« Mes photos »)
    Q_INVOKABLE static QString nameOf(const QUrl &url);
    // L'adresse qui la contient ; la racine reste la racine
    Q_INVOKABLE static QUrl parentOf(const QUrl &url);
    // Une adresse file:// sûre pour un chemin (espaces, accents, #…)
    Q_INVOKABLE static QUrl fileUrl(const QString &path);
    // Le chemin local d'une adresse file://
    Q_INVOKABLE static QString pathOf(const QUrl &url);

    // Le lieu le plus proche qui contient `folder`, parmi `places`
    // ({ name, url }) : { name, root, atRoot }, ou vide
    Q_INVOKABLE static QVariantMap placeFor(const QUrl &folder, const QVariantList &places);
    // Le fil jusqu'à un dossier local : le lieu qui le contient puis chaque
    // dossier, { name, url }
    Q_INVOKABLE static QVariantList trail(const QUrl &folder, const QVariantList &places);

    // Le nom contient le filtre, sans tenir compte des accents ni de la casse
    Q_INVOKABLE static bool matches(const QString &name, const QString &filter);

    // Ce qu'un disque ({ volumes }) a de libre : la somme de ses volumes
    // ouverts ; -1 si aucun ne l'est
    Q_INVOKABLE static double driveFree(const QVariantMap &drive);
    // Les volumes d'un disque où l'on peut entrer
    Q_INVOKABLE static QVariantList openableVolumes(const QVariantMap &drive);

    // Un clic sur la rangée `row`, avec Maj (`extend`) ou Ctrl (`toggle`) :
    // { rows (triées), anchor }
    Q_INVOKABLE static QVariantMap pick(const QList<int> &selected, int anchor, int row, bool extend, bool toggle);
};
